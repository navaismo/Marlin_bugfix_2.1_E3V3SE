"""Exercise the production browser scheduler and parser with a fake LCD and clock."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
MODULE = ROOT / "Marlin/src/e3v3se"

ADAPTER = r"""
#include "HostBrowser.h"
#include "LcdDraw.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#define COUNT(array) (sizeof(array)/sizeof(*array))
#define _MIN std::min
#define TEST(v, n) ((v) & (1U << (n)))
#define SBI(v, n) ((v) |= (1U << (n)))
#define CBI(v, n) ((v) &= ~(1U << (n)))
#define WITHIN(x, l, h) ((x) >= (l) && (x) <= (h))
#define ELAPSED(now, then) (int32_t((now) - (then)) >= 0)
#define HOST_LINK_UP() true
#define SERIAL_ECHOLN(line) std::cout << line << '\n'
using millis_t = uint32_t;
static millis_t clock_ms;
static bool visible = true;
static bool leveling_ok = true;
static millis_t millis() { return clock_ms; }
namespace LcdDraw {
  bool active() { return false; }
  void cancel() { std::cout << "ABORT\n"; }
}
namespace HostBrowser::UI {
  bool visible() { return ::visible; }
  bool ready_to_start() { return true; }
  bool supports_leveling() { return true; }
  bool level_bed() { std::cout << "BED_LEVEL\n"; return leveling_ok; }
  void back() { std::cout << "BACK\n"; }
  void list() { std::cout << "DRAW_LIST\n"; }
  void connecting() { std::cout << "CONNECTING_CANCEL\n"; }
  void row(uint8_t row, RowIcon icon, const char *label, bool selected) {
    std::cout << "ROW " << unsigned(row) << " " << unsigned(icon) << " " << selected
              << " " << (label ? label : "BACK") << '\n';
  }
  void cursor(uint8_t from, uint8_t to) { std::cout << "CURSOR " << unsigned(to) << '\n'; }
  void preview() { std::cout << "PREVIEW\n"; }
  void thumbnail_placeholder() { std::cout << "PLACEHOLDER\n"; }
  void details(uint32_t seconds, uint32_t mm) { std::cout << "DETAILS " << seconds << " " << mm << '\n'; }
  void filename(uint8_t, char *) {}
  void preview_controls(PreviewChoice choice, bool ready, bool level_before_print) {
    std::cout << "BUTTONS " << unsigned(choice) << ready << level_before_print << '\n';
  }
  void status(const char *text) { std::cout << "STATUS " << text << '\n'; }
  void started() { std::cout << "STARTED\n"; }
}
"""

RUNNER = r"""
int main() {
  std::string line;
  while (std::getline(std::cin, line)) {
    if (line == "O") HostBrowser::open();
    else if (line == "X") { visible = false; HostBrowser::leave_if_hidden(); }
    else if (line == "A") HostBrowser::connection_changed();
    else if (line == "F") leveling_ok = false;
    else if (line == "!") std::cout << "BLOCKS " << HostBrowser::blocks_legacy_start() << '\n';
    else if (line[0] == 'B') HostBrowser::receive(line.c_str());
    else if (line[0] == '?') {
      std::cout << HostBrowser::preview_drawing(std::stoul(line.substr(1))) << '\n';
    }
    else {
      auto input = std::stoi(line);
      if (input >= -1 && input <= 2) HostBrowser::tick(input);
      else {
        for (int i = 0; i < input; i += 10) {
          clock_ms += 10;
          HostBrowser::tick(0);
        }
      }
    }
    std::cout << "|\n" << std::flush;
  }
}
"""


class FirmwareBrowserTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory(prefix="c13-browser-")
        cls.addClassCleanup(cls.temp.cleanup)
        source = (MODULE / "HostBrowser.cpp").read_text()
        source = source[source.index("#ifndef OCTOPRINT_BROWSER_BATCH_SIZE"):source.rindex("#endif")]
        cls.fixture = Path(cls.temp.name) / "browser.cpp"
        cls.fixture.write_text(ADAPTER + source + RUNNER)
        cls.exe = cls.build(5)

    @classmethod
    def build(cls, batch):
        exe = Path(cls.temp.name) / ("browser-" + str(batch))
        subprocess.run(["clang++", "-std=c++17", "-g", "-O1", "-fsanitize=address,undefined",
                        "-DOCTOPRINT_BROWSER_BATCH_SIZE=" + str(batch),
                        "-I", str(MODULE), str(cls.fixture), "-o", str(exe)], check=True)
        return exe

    def setUp(self):
        self.proc = subprocess.Popen([str(self.exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     text=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
        self.addCleanup(self.close)

    def close(self):
        self.proc.stdin.close()
        self.assertEqual(self.proc.wait(timeout=5), 0)
        self.proc.stdout.close()

    def step(self, *inputs):
        rows = []
        for line in inputs:
            self.proc.stdin.write(str(line) + "\n")
            self.proc.stdin.flush()
            while True:
                output = self.proc.stdout.readline()
                self.assertTrue(output, "Firmware test fixture exited")
                if output == "|\n":
                    break
                rows.append(output.rstrip())
        return rows

    @staticmethod
    def requests(rows, kind=None):
        words = [row.split() for row in rows if row.startswith("M9000 browser ")]
        return [tuple([row[2]] + [int(value, 16) for value in row[3:]])
                for row in words if kind is None or row[2] == kind]

    def open(self, total):
        (_, query, version), = self.requests(self.step("O"), "Q")
        self.assertEqual(version, 1)
        return self.requests(self.step("B C%08X 00ABCDEF %08X" % (query, total)))

    def fill(self, listing, total, folder=False):
        _, request, session, first, limit = listing
        self.assertEqual(session, 0xABCDEF)
        out = []
        for index in range(first, min(first + limit, total)):
            name = ("1Folder" if folder and not index else "0file %02d" % index).encode()
            out += self.step("B I%08X %08X %s" % (request, index, name.hex().upper()))
        return out + self.step("B L%08X" % request, 80)

    def test_only_first_page_then_prefetch_and_reload_evicted_rows(self):
        total = 100000
        first, = self.open(total)
        self.assertEqual(first[3:], (0, 5))
        self.assertFalse(self.requests(self.fill(first, total)))
        fetched = [0]
        for direction in [1] * 24 + [-1] * 24:
            pending = self.requests(self.step(direction, 65), "L")
            while pending:
                listing = pending.pop(0)
                fetched.append(listing[3])
                pending += self.requests(self.fill(listing, total), "L")
        self.assertEqual(fetched[:5], [0, 5, 10, 15, 20])
        self.assertIn(0, fetched[1:])
        self.assertGreaterEqual(fetched.count(10), 2)

    def test_single_entry_batch_remains_lazy_until_encoder_moves(self):
        result = subprocess.run([str(self.build(1))],
                                input="O\nB C00000001 00ABCDEF 00000019\n"
                                      "B I00000002 00000000 3066696C65\nB L00000002\n80\n",
                                text=True, capture_output=True, check=True,
                                env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
        self.assertEqual(self.requests(result.stdout.splitlines(), "L"),
                         [("L", 2, 0xABCDEF, 0, 1)])

    def test_invalid_page_and_duplicate_rows_cannot_select(self):
        first, = self.open(1)
        _, request, _, _, _ = first
        self.step("B I%08X 00000000 3081" % request, "B I%08X 00000001 3066" % request)
        self.step("B L%08X" % request, 70, 1, 2)
        self.assertFalse(self.requests(self.step(6000), "P"))

    def test_folder_navigation_rejects_stale_pages(self):
        first, = self.open(10)
        self.fill(first, 10, folder=True)
        old_page, = self.requests(self.step(1, 80), "L")
        (_, request, _, index), = self.requests(self.step(2), "D")
        self.assertEqual(index, 1)
        self.assertFalse(self.requests(self.fill(old_page, 10)))
        new_page, = self.requests(self.step("B D%08X 00000001 00000001" % request))
        self.assertEqual(new_page[3:], (0, 5))
        self.fill(new_page, 1)
        (_, _, _, index), = self.requests(self.step(2), "D")
        self.assertEqual(index, 0)

    def preview(self):
        first, = self.open(1)
        self.fill(first, 1)
        (_, preview, _, file_id), = self.requests(self.step(1, 2), "P")
        self.assertEqual(file_id, 1)
        records = ["B M%08X 00000384 000014C9" % preview,
                   "B N%08X 00000000 4D792066696C65" % preview, "B P%08X 00000007" % preview]
        (_, thumbnail, _, token), = self.requests(self.step(*records), "T")
        self.assertEqual(token, preview)
        return preview, thumbnail

    def test_explicit_confirm_then_matching_job_started(self):
        preview, thumbnail = self.preview()
        self.assertEqual(self.step("?%d" % thumbnail, "?%d" % (thumbnail + 1)), ["1", "0"])
        out = self.step("B T%08X 00000002" % thumbnail)
        self.assertIn("BUTTONS 110", out)
        self.assertIn("PLACEHOLDER", out)
        self.assertFalse(self.requests(self.step(1), "S"))
        (_, request, _, token), = self.requests(self.step(2), "S")
        self.assertEqual(token, preview)
        self.assertFalse(self.requests(self.step(2), "S"))
        self.assertNotIn("STARTED", self.step("B J%08X 00ABCDEE" % request, "B J%08X 00ABCDEF" % preview))
        self.assertIn("STARTED", self.step("B J%08X 00ABCDEF" % request))
        self.assertNotIn("STARTED", self.step("B J%08X 00ABCDEF" % request))

    def test_selected_leveling_runs_on_print_confirmation_only(self):
        preview, thumbnail = self.preview()
        self.step("B T%08X 00000001" % thumbnail)
        toggle = self.step(-1, 2)
        self.assertIn("BUTTONS 011", toggle)
        self.assertNotIn("BED_LEVEL", toggle)
        out = self.step(1, 1, 2)
        self.assertEqual(self.requests(out, "S")[0][-1], preview)
        self.assertLess(out.index("BED_LEVEL"), next(i for i, line in enumerate(out) if line.startswith("M9000 browser S ")))

    def test_failed_leveling_suppresses_print_and_requires_new_confirmation(self):
        _, thumbnail = self.preview()
        out = self.step("B T%08X 00000001" % thumbnail, -1, 2, 1, 1, "F", 2)
        self.assertIn("BED_LEVEL", out)
        self.assertIn("STATUS Bed leveling failed", out)
        self.assertFalse(self.requests(out, "S"))

    def test_cancel_does_not_run_selected_leveling(self):
        _, thumbnail = self.preview()
        out = self.step("B T%08X 00000001" % thumbnail, -1, 2, 1, 2)
        self.assertNotIn("BED_LEVEL", out)
        self.assertFalse(self.requests(out, "S"))

    def test_cancel_disconnect_and_heartbeat_timeout(self):
        _, thumbnail = self.preview()
        out = self.step(2, "B T%08X 00000001" % thumbnail)
        self.assertIn("ABORT", out)
        self.assertFalse(self.requests(out, "S"))
        self.assertTrue(self.requests(out, "X"))
        self.assertIn("STATUS OctoPrint link changed", self.step("A"))

    def test_connecting_uses_cancel_and_list_uses_back(self):
        back_row = "ROW 0 3 1 BACK"
        connecting = self.step("O")
        self.assertNotIn(back_row, connecting)
        self.assertIn("CONNECTING_CANCEL", connecting)
        self.assertIn("BACK", self.step(2))
        self.assertEqual(self.open(0), [])
        self.assertIn(back_row, self.step(80))

    def test_first_page_preserves_the_hint_and_cancel_until_ready(self):
        self.assertEqual(len(self.open(1)), 1)
        self.assertNotIn("DRAW_LIST", self.step(80))
        out = self.step(2)
        self.assertIn("BACK", out)
        self.assertTrue(self.requests(out, "X"))
        first, = self.open(1)
        self.assertIn("DRAW_LIST", self.fill(first, 1))

    def test_missing_plugin_and_dropped_link(self):
        self.step("O")
        error = self.step(6010)
        self.assertIn("STATUS Browser plugin required", error)
        self.assertIn("ROW 0 3 1 BACK", error)
        self.assertIn("BACK", self.step(2))
        self.assertEqual(self.open(0), [])
        self.assertTrue(self.requests(self.step(3010), "K"))
        self.assertIn("STATUS OctoPrint disconnected", self.step(6010))

    def test_missing_or_disabled_browser_cannot_block_normal_host_card(self):
        self.step("O")
        self.assertEqual(self.step("!"), ["BLOCKS 0"])
        self.open(0)
        self.assertEqual(self.step("!"), ["BLOCKS 1"])
        self.assertNotIn("BACK", self.step("B X00000000 00ABCDEE"))
        self.assertIn("BACK", self.step("B X00000000 00ABCDEF"))
        self.assertEqual(self.step("!"), ["BLOCKS 0"])

    def test_timeout_releases_browser_session_for_normal_host_card(self):
        self.open(0)
        self.step(3010, 6010)
        self.assertEqual(self.step("!"), ["BLOCKS 0"])


if __name__ == "__main__":
    unittest.main()
