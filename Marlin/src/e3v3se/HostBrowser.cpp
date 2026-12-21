// GPLv3. Native OctoPrint browser. File paths and directory snapshots stay on the host.
#include "../inc/MarlinConfig.h"

#if ENABLED(OCTOPRINT_FILE_BROWSER)

#include "HostBrowser.h"
#include "LcdDraw.h"
#include "OctoHost.h"
#include "../core/serial.h"
#include <stdio.h>
#include <string.h>

#ifndef OCTOPRINT_BROWSER_BATCH_SIZE
  #define OCTOPRINT_BROWSER_BATCH_SIZE 5
#endif

namespace HostBrowser {
  constexpr uint8_t BATCH = OCTOPRINT_BROWSER_BATCH_SIZE, CACHE = 15, ROWS = 6;
  static_assert(BATCH >= 1 && BATCH <= 5, "OctoPrint browser batch size must be 1..5");

  enum Screen : uint8_t { CLOSED, CONNECTING, LIST, PREVIEW, LEVELING, STARTING, ERROR };
  enum Request : uint8_t { NONE, CAPS, DIRECTORY, PAGE, METADATA, THUMBNAIL, START, PING };
  struct Entry {
    char name[23];
    bool folder;
  };
  struct Page {
    Entry rows[BATCH];
    uint32_t first;
    uint8_t count; // Zero until the entire page is validated.
  };
  static Page cache[CACHE / BATCH];
  static_assert(sizeof(cache) <= 480, "OctoPrint browser cache exceeds C13 RAM budget");

  static Screen screen;
  static Request pending;
  static uint32_t serial_id, session, waiting, selected, top, count, first, preview_id, start_id;
  static uint32_t seconds, filament;
  static millis_t deadline, next_ping, next_name, next_row;
  static uint8_t slot, received, dirty, name_length, name_offset;
  static bool parent, forward, moved, metadata, thumb_done, level_before_print;
  using UI::PreviewChoice;
  static PreviewChoice choice;
  static char name[255];

  static void send(const char kind, const uint32_t id, const uint32_t a=0, const uint32_t b=0) {
    char line[61];
    const unsigned long req = id, token = session, arg1 = a, arg2 = b;
    if (kind == 'Q')
      snprintf(line, sizeof(line), "M9000 browser Q %08lX 00000001", req);
    else if (kind == 'L')
      snprintf(line, sizeof(line), "M9000 browser L %08lX %08lX %08lX %08lX", req, token, arg1, arg2);
    else if (kind == 'K')
      snprintf(line, sizeof(line), "M9000 browser K %08lX %08lX", req, token);
    else
      snprintf(line, sizeof(line), "M9000 browser %c %08lX %08lX %08lX", kind, req, token, arg1);
    SERIAL_ECHOLN(line);
  }

  static void request(const Request type, const char kind, const uint32_t a=0, const uint32_t b=0) {
    waiting = ++serial_id;
    pending = type;
    const millis_t now = millis();
    deadline = now + (type == THUMBNAIL ? 10000UL : type == START ? 15000UL : 6000UL);
    next_ping = now + 3000;
    send(kind, waiting, a, b);
  }

  static void dismiss(const bool close) {
    if (pending == THUMBNAIL) LcdDraw::cancel();
    if (session) send('X', ++serial_id, !close);
    if (close) session = 0;
    pending = NONE;
  }

  static void fail(const char *message) {
    dismiss(true);
    screen = ERROR;
    UI::list();
    UI::row(0, UI::BACK_ICON, nullptr, true);
    UI::status(message);
  }

  bool owns_screen() { return screen != CLOSED && UI::visible(); }

  bool blocks_legacy_start() { return owns_screen() && session; }

  bool preview_drawing(const uint32_t sid) {
    return owns_screen() && screen == PREVIEW && pending == THUMBNAIL && sid == waiting;
  }

  void preview_activity(const uint32_t sid) {
    if (preview_drawing(sid)) deadline = millis() + 8000;
  }

  void connection_changed() {
    session = start_id = 0;
    if (owns_screen()) fail("OctoPrint link changed");
    else pending = NONE;
  }

  void open() {
    dismiss(true);
    start_id = 0;
    screen = CONNECTING;
    UI::list();
    UI::connecting();
    UI::status("Connecting...");
    // Probe even without M9000 A1, so a connected older host can time out cleanly.
    request(CAPS, 'Q');
  }

  static const Entry* entry(const uint32_t index) {
    for (const Page &p : cache)
      if (p.count && index >= p.first && index - p.first < p.count)
        return &p.rows[index - p.first];
    return nullptr;
  }

  static void repaint_page(const uint32_t begin, const uint8_t length) {
    for (uint8_t row = 0; row < ROWS; ++row) {
      const uint32_t item = top + row;
      if (item > begin && item - begin <= length) SBI(dirty, row);
    }
  }

  static void fetch(const uint32_t index, const bool prefetch=false) {
    first = index - index % BATCH;
    const uint32_t focus = selected ? selected - 1 : 0;
    uint32_t farthest = 0;
    slot = COUNT(cache);
    for (uint8_t i = 0; i < COUNT(cache); ++i) {
      const Page &p = cache[i];
      if (!p.count) { slot = i; break; }
      const bool visible = p.first < top + ROWS - 1 && p.first + p.count > (top ? top - 1 : 0);
      if (prefetch && visible) continue;
      const uint32_t distance = focus < p.first ? p.first - focus
        : focus >= p.first + p.count ? focus - (p.first + p.count - 1) : 0;
      if (distance >= farthest) { farthest = distance; slot = i; }
    }
    if (slot == COUNT(cache)) return;
    repaint_page(cache[slot].first, cache[slot].count);
    cache[slot].count = received = 0;
    cache[slot].first = first;
    request(PAGE, 'L', first, BATCH);
  }

  static void show_list() {
    screen = LIST;
    dirty = 0x3F;
    UI::list();
    if (!count) UI::status("No G-code files");
  }

  static void show_directory(const uint32_t total, const bool has_parent) {
    for (Page &p : cache) p.count = 0;
    selected = top = 0;
    count = total;
    parent = has_parent;
    moved = forward = false;
    // Keep the connection hint visible until the initial root page is complete.
    if (screen != CONNECTING || !count) show_list();
    if (count) fetch(0);
  }

  static void list_tick(const int8_t input) {
    const uint32_t old_top = top, old_selected = selected;
    if (input == -1 && selected) --selected;
    if (input == 1 && selected < count) ++selected;
    if (selected < top) top = selected;
    if (selected - top >= ROWS) top = selected - (ROWS - 1);
    if (top != old_top) dirty = 0x3F;
    if (selected != old_selected) {
      moved = true;
      forward = input > 0;
      if (top == old_top) UI::cursor(old_selected - top, selected - top);
    }

    if (input == 2 && !TEST(dirty, selected - top) && pending != DIRECTORY) {
      if (!selected) {
        if (!parent) {
          dismiss(true);
          screen = CLOSED;
          UI::back();
          return;
        }
        request(DIRECTORY, 'D', 0);
        UI::status("Opening folder...");
      }
      else if (const Entry *item = entry(selected - 1)) {
        if (item->folder) {
          request(DIRECTORY, 'D', selected);
          UI::status("Opening folder...");
        }
        else {
          metadata = thumb_done = level_before_print = false;
          choice = PreviewChoice::CANCEL;
          name_length = name_offset = 0;
          name[0] = '\0';
          screen = PREVIEW;
          UI::preview();
          UI::preview_controls(choice, false, level_before_print);
          UI::status("Reading file...");
          request(METADATA, 'P', selected);
          preview_id = waiting;
        }
      }
    }

    if (screen != LIST || pending == DIRECTORY) return;
    if (dirty && ELAPSED(millis(), next_row)) {
      uint8_t row = 0;
      while (!TEST(dirty, row)) ++row;
      CBI(dirty, row);
      const uint32_t item = top + row;
      const Entry *p = item && item <= count ? entry(item - 1) : nullptr;
      if (!item) UI::row(row, parent ? UI::FOLDER_ICON : UI::BACK_ICON, parent ? ".." : nullptr, !selected);
      else UI::row(row, p ? (p->folder ? UI::FOLDER_ICON : UI::FILE_ICON) : UI::NO_ICON,
                   p ? p->name : item <= count ? "..." : "", selected == item);
      next_row = millis() + 8;
    }

    if (pending != NONE || !moved) return;
    for (uint8_t row = 0; row < ROWS && row <= count - top; ++row) {
      const uint32_t item = top + row;
      if (item && !entry(item - 1)) { fetch(item - 1); return; }
    }
    const uint32_t end = top + _MIN(uint32_t(ROWS - 1), count - top);
    if (forward && end < count) {
      const uint32_t ahead = end + (end + 1 < count && entry(end));
      if (!entry(ahead)) fetch(ahead, true);
    }
    else if (!forward && top > 1) {
      const uint32_t ahead = top - 2 - (top > 2 && entry(top - 2));
      if (!entry(ahead)) fetch(ahead, true);
    }
  }

  static void filename_page() {
    for (uint8_t row = 0; row < 3; ++row) {
      char line[28];
      uint8_t used = 0;
      while (name_offset < name_length) {
        const uint8_t width = uint8_t(name[name_offset]) >= 0x81 ? 2 : 1;
        if (used + width >= sizeof(line)) break;
        for (uint8_t i = 0; i < width; ++i) line[used++] = name[name_offset++];
      }
      line[used] = '\0';
      UI::filename(row, line);
    }
    next_name = millis() + 2400;
  }

  static void preview_tick(const int8_t input) {
    if (metadata && !LcdDraw::active() && name_length > 0 && ELAPSED(millis(), next_name)) {
      if (name_offset >= name_length) name_offset = 0;
      // Only repaint a long name when it has another screenful to cycle through.
      if (name_length > 78) filename_page();
    }
    if ((input == -1 || input == 1) && thumb_done) {
      const PreviewChoice next = input > 0
        ? (choice == PreviewChoice::LEVEL_BED ? PreviewChoice::CANCEL : PreviewChoice::PRINT)
        : (choice == PreviewChoice::PRINT || !UI::supports_leveling() ? PreviewChoice::CANCEL : PreviewChoice::LEVEL_BED);
      if (next != choice) {
        choice = next;
        UI::preview_controls(choice, true, level_before_print);
      }
    }
    if (input != 2) return;
    if (choice == PreviewChoice::CANCEL) {
      dismiss(false);
      screen = LIST;
      dirty = 0x3F;
      UI::list();
      UI::status("");
    }
    else if (choice == PreviewChoice::LEVEL_BED) {
      level_before_print = !level_before_print;
      UI::preview_controls(choice, true, level_before_print);
    }
    else if (metadata && thumb_done && UI::ready_to_start()) {
      if (level_before_print) {
        // The native probe routine calls idle(). Keep it from re-entering the preview.
        pending = NONE;
        screen = LEVELING;
        const bool leveled = UI::level_bed();
        if (!owns_screen() || screen != LEVELING) return;
        if (!leveled || !UI::ready_to_start()) {
          fail("Bed leveling failed");
          return;
        }
      }
      screen = STARTING;
      UI::status("Starting on OctoPrint...");
      request(START, 'S', preview_id);
      start_id = waiting;
    }
    else
      UI::status("Printer busy");
  }

  void leave_if_hidden() {
    if (screen != CLOSED && !UI::visible()) {
      dismiss(true);
      screen = CLOSED;
    }
  }

  void tick(const int8_t input) {
    if (!owns_screen()) return;
    if (pending != NONE && ELAPSED(millis(), deadline)) {
      if (pending == THUMBNAIL) {
        LcdDraw::cancel();
        pending = NONE;
        thumb_done = true;
        UI::thumbnail_placeholder();
        UI::preview_controls(choice, true, level_before_print);
        UI::status("");
      }
      else
        fail(pending == CAPS ? (HOST_LINK_UP() ? "Browser plugin required" : "Connect OctoPrint")
             : pending == START ? "Start unconfirmed"
             : pending == PING ? "OctoPrint disconnected" : "OctoPrint timed out");
      return;
    }
    if (screen == LIST) list_tick(input);
    else if (screen == PREVIEW) preview_tick(input);
    else if (input == 2 && (screen == ERROR || screen == CONNECTING)) {
      dismiss(true);
      screen = CLOSED;
      UI::back();
    }
    if ((screen == LIST || screen == PREVIEW) && pending == NONE && ELAPSED(millis(), next_ping))
      request(PING, 'K');
  }

  static int8_t hex(const char c) {
    if (c >= '0' && c <= '9') return c - '0';
    return c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
  }

  static bool word(const char *&p, uint32_t &value) {
    value = 0;
    for (uint8_t n = 0; n < 8; ++n) {
      const int8_t digit = hex(*p);
      if (digit < 0) return false;
      value = (value << 4) | digit;
      ++p;
    }
    return !*p || *p == ' ';
  }

  static bool field(const char *&p, uint32_t &value) { return *p == ' ' && (++p, word(p, value)); }

  static bool text(const char *p, char *out, const uint8_t capacity, uint8_t &length) {
    if (*p++ != ' ') return false;
    length = 0;
    while (*p && length < capacity) {
      const int8_t hi = hex(*p++), lo = hex(*p);
      if (hi < 0 || lo < 0) return false;
      out[length++] = char(hi << 4 | lo);
      ++p;
    }
    for (uint8_t i = 0; i < length; ++i) {
      const uint8_t c = out[i];
      if (WITHIN(c, 0x20, 0x7E)) continue;
      if (!WITHIN(c, 0x81, 0xFE) || ++i == length
          || !WITHIN(uint8_t(out[i]), 0x40, 0xFE) || uint8_t(out[i]) == 0x7F) return false;
    }
    out[length] = '\0';
    return length && !*p;
  }

  bool receive(const char *p) {
    while (*p == ' ') ++p;
    if (*p != 'B' || p[1] != ' ') return false;
    p += 2;
    if (!*p || !owns_screen()) return true;
    const char kind = *p++;
    uint32_t id, a, b;
    if (!word(p, id)) return true;

    // The plugin can revoke a browser session without claiming a print started.
    if (kind == 'X' && !id && session && field(p, a) && !*p && a == session) {
      dismiss(true);
      screen = CLOSED;
      UI::back();
      return true;
    }

    if (kind == 'J' && session && (!id || (start_id && id == start_id))
        && field(p, a) && !*p && a == session) {
      if (pending == THUMBNAIL) LcdDraw::cancel();
      pending = NONE;
      screen = CLOSED;
      session = start_id = 0;
      UI::started();
      return true;
    }
    if (id != waiting || pending == NONE) return true;

    char chunk[27];
    uint8_t length;
    switch (kind) {
      case 'C':
        if (pending == CAPS && field(p, a) && a && field(p, b) && !*p && b <= 0xFFFFFF00UL) {
          session = a;
          pending = NONE;
          show_directory(b, false);
        }
        break;
      case 'D':
        if (pending == DIRECTORY && field(p, a) && a <= 0xFFFFFF00UL && field(p, b) && !*p && b <= 1) {
          pending = NONE;
          show_directory(a, b);
        }
        break;
      case 'I':
        if (pending == PAGE && field(p, a) && a == first + received && received < BATCH && a < count
            && text(p, chunk, 23, length) && length > 1 && (chunk[0] == '0' || chunk[0] == '1')) {
          Entry &item = cache[slot].rows[received++];
          item.folder = chunk[0] == '1';
          memcpy(item.name, chunk + 1, length);
        }
        break;
      case 'L':
        if (pending == PAGE && !*p && received == _MIN(uint32_t(BATCH), count - first)) {
          cache[slot].count = received;
          pending = NONE;
          if (screen == CONNECTING) show_list();
          else repaint_page(first, received);
        }
        break;
      case 'M':
        if (pending == METADATA && field(p, a) && field(p, b) && !*p) {
          seconds = a;
          filament = b;
          metadata = true;
        }
        break;
      case 'N':
        if (pending == METADATA && field(p, a) && a == name_length
            && text(p, chunk, 26, length) && a + length < sizeof(name)) {
          memcpy(name + a, chunk, length + 1);
          name_length += length;
        }
        break;
      case 'P':
        if (pending == METADATA && field(p, a) && !*p && metadata && name_length && a == name_length) {
          UI::details(seconds, filament);
          filename_page();
          UI::status("Loading thumbnail...");
          request(THUMBNAIL, 'T', preview_id);
        }
        break;
      case 'T':
        if (pending == THUMBNAIL && field(p, a) && a <= 2 && !*p) {
          pending = NONE;
          thumb_done = true;
          if (a != 1) UI::thumbnail_placeholder();
          UI::preview_controls(choice, true, level_before_print);
          UI::status("");
        }
        break;
      case 'K':
        if (pending == PING && !*p) pending = NONE;
        break;
      case 'E':
        if (field(p, a) && !*p)
          fail(a == 2 ? "File or folder changed" : a == 3 ? "Printer busy"
               : a == 4 ? "Printer not ready" : a == 5 ? "Print rejected" : "OctoPrint request failed");
        break;
    }
    return true;
  }
}
#endif
