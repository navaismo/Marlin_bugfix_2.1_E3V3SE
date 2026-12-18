#pragma once

#include <stdint.h>

// Used only by the host-only C13 menu and M9000/M9001 handlers.
namespace HostBrowser {
  void open();
  void tick(int8_t input); // -1 / +1 rotate, 2 click, 0 idle
  bool receive(const char *args);
  void connection_changed();
  bool preview_drawing(uint32_t sid);
  void preview_activity(uint32_t sid);
  void leave_if_hidden();
  bool owns_screen();
  bool blocks_legacy_start();

  namespace UI {
    enum RowIcon : uint8_t { NO_ICON, FILE_ICON, FOLDER_ICON, BACK_ICON };
    enum class PreviewChoice : uint8_t { LEVEL_BED, CANCEL, PRINT };
    bool visible();
    bool ready_to_start();
    bool supports_leveling();
    bool level_bed();
    void back();
    void list();
    void connecting();
    void row(uint8_t row, RowIcon icon, const char *label, bool selected);
    void cursor(uint8_t from, uint8_t to);
    void preview();
    void thumbnail_placeholder();
    void details(uint32_t seconds, uint32_t filament_mm);
    void filename(uint8_t row, char *text);
    void preview_controls(PreviewChoice choice, bool ready, bool level_before_print);
    void status(const char *text);
    void started();
  }
}
