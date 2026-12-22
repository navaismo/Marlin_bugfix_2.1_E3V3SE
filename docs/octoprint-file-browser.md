# Native OctoPrint file browser

When explicitly enabled on C13/C14 Pure or EVA01, **Print** opens OctoPrint's local uploads on the original TJC LCD. Press **Cancel** to return to MAIN while waiting for the first page. Rotate to move through the list and press to enter a folder or preview a file. Select **..** to go up or **Back** to return to MAIN.

The preview shows the TJC print graphic when a thumbnail is unavailable and starts with **Cancel** selected. Turn left to select **Bed leveling** and press to toggle it for that file. Turn right to select the confirm button, then press to print. If enabled, the firmware completes its native homing and bed mesh routine before asking OctoPrint to start. A homing or probe failure prevents that request. The native progress screen opens after OctoPrint emits `PrintStarted`.

## Installation

The firmware option and plugin switch are both **OFF by default**. This port supports C13/C14 Pure and EVA01; combined SD/host variants are excluded.

1. Enable `octoprint_file_browser` in Build E3V3SE Firmware, or uncomment `OCTOPRINT_FILE_BROWSER` in `Configuration_adv.h` and derive/check the active profile. Build C13 with `pio run -e STM32F103RET6_creality` or C14 with `pio run -e STM32F401RE_creality`. Use only the matching board binary in its environment output directory.
2. Verify the motherboard matches the C13/C14 build target. Follow the [Creality motherboard update procedure](https://store.creality.com/blogs/all/ender-3-v3-se-firmware-update) using the built binary and a FAT32 SD card. Power the printer off before inserting the update card. The existing matching TJC assets work with this browser. The SD card is used for the bootloader update.
3. Install the matching [OctoPrint-LCD_E3V3SE browser plugin branch](https://github.com/navaismo/Octoprint-LCD_E3V3SE/tree/main) in OctoPrint's Python environment, then restart OctoPrint. Enable **Browse and start OctoPrint files from the printer LCD** in the plugin settings. Use **Auto** or **M9001 Draw v2** and connect at 115200 baud.
4. Upload a G-code file to OctoPrint local storage. In OrcaSlicer, include M73 progress and a 96×96 PNG or JPEG thumbnail if you want a preview.

The browser needs both sides of this feature. An older plugin, or the browser switch left OFF, leaves browser negotiation unanswered. With the firmware flag OFF, Print keeps its existing host-start instructions; M9001 thumbnails and host controls remain available. MAIN still supports the existing host-started printing flow with a matching M9001 v2 plugin. The updated plugin sends browser records in response to a firmware probe. Existing M9000 print controls and standard M9001 print-card transfers retain their wire formats. Reserved `M9000 B ...` records are consumed without modifying normal M9000 state even when the browser is compiled OFF.

## Browser protocol v1

The firmware emits bare serial lines `M9000 browser <kind> <request> ...`. The plugin queues G-code `M9000 B <kind><request> ...` through OctoPrint. Spaces separate fields except for the response kind and request ID, which are adjacent. Every numeric field is exactly eight uppercase hexadecimal digits. Each name field is uppercase hex for the display bytes. The largest response is 79 characters before OctoPrint's line number and checksum. All records avoid the MeatPack G-code marker.

| Firmware request fields after kind | Plugin response fields after kind and request | Meaning |
| --- | --- | --- |
| `Q request 00000001` | `C session count` | Negotiate v1, refresh the root snapshot, and issue a new nonzero session ID. |
| `L request session offset limit` | `I index encoded-entry` repeated, then `L` | Return up to 1–5 entries at a zero-based offset. The first decoded byte is ASCII `0` for file or `1` for directory, then 1–22 GBK bytes. |
| `D request session entry` | `D count parent` | Enter a folder by its one-based ordinal. Zero goes to the parent. The returned parent flag is 1 away from root. |
| `P request session entry` | `M seconds filament-mm`, `N offset name-bytes` repeated, then `P name-length` | Inspect a file by its one-based ordinal. A zero estimate or filament value means unknown. Name chunks have up to 26 decoded bytes, aligned to display characters, and the total is capped at 254 bytes. The request ID becomes the preview token. |
| `T request session preview` | M9001 v2 transfer if available, then `T result` | Result 0 means missing or disabled, 1 means complete, and 2 means transfer failed. The M9001 begin packet has mode byte 2 and its session ID equals this request ID. ACK, data, CRC, bounds, abort and display fencing use the existing thumbnail transport. |
| `S request session preview` | `J session` or `E code` | Consume a confirmation and ask OctoPrint to select and start the resolved file. `J` follows a matching `PrintStarted` event. Independently started host jobs may use `J00000000 session` while the browser is open. |
| `K request session` | `K` | Check link liveness while the browser is idle. |
| `X request session close-mode` | None | Invalidate the preview. Mode 0 also closes the session. |

The plugin may also send `M9000 B X00000000 session` to revoke the current browser session without claiming a print started, for example when the switch is disabled. Firmware ignores revocations for other sessions and restores MAIN for a matching session. Disabling does not cancel a start already accepted by the native OctoPrint API.

A nonzero request ID increments on each firmware request. The host ignores old-session and duplicate or out-of-order non-handshake requests. A fresh handshake can follow a reboot, even when the request counter restarted. Firmware accepts response records for its outstanding request and checks the session on job-start replies. It displays a page after all expected entries and its terminator arrive. It does not retransmit start requests.

Error records are `E code` for the originating request. Code 1 is an invalid ID, operation or storage path. Code 2 is a missing or changed file/folder. Code 3 means busy. Code 4 means not ready or connection changed. Code 5 means the host reported a job failure. Code 6 is an unexpected host error. An unsupported version does not negotiate.

The firmware flag removes the browser cache, state, UI and M9000 browser handlers when OFF. M9001 preview mode 2 is also rejected when OFF; ordinary print-card and full-screen modes retain their existing behavior.

The firmware starts with one page and requests subsequent pages from the encoder position. It keeps at most 15 entries, fetches ahead of the visible window, and drops distant pages before loading more. Set `PLATFORMIO_BUILD_FLAGS=-DOCTOPRINT_BROWSER_BATCH_SIZE=3` for a non-default build. The supported range is 1–5 and the default is 5. The host retains one stable directory snapshot per browse session, with folders first and case-insensitive display sorting with a canonical path tie-breaker. Reopen the folder to refresh its contents.

An unanswered directory, page, or metadata request expires in six seconds. Thumbnail transfer has an initial ten-second deadline, advanced by existing drawing acknowledgements. A start without an event is reported as unconfirmed after 15 seconds. The browser never retries or resumes a print on reconnect. A failed negotiation, timeout or revoked session cannot keep ordinary host-started card rendering blocked.

## Build and verification

I compiled matched C13 `STM32F103RET6_creality` builds with STM32duino 2.6.0,
TMCStepper 0.8.10, FT Motion ON and AURA OFF. These are linked section sizes,
not BIN lengths. The standard C13 gate remains 241,172 Flash / 26,214 static RAM
bytes for both Actions and direct PlatformIO builds.

| Build | Application Flash | Static RAM |
| --- | ---: | ---: |
| Unmodified `c13_pure_octoprint` at `709b1142df` | 208,676 B | 17,536 B |
| Revised browser source, option OFF | 208,844 B | 17,536 B |
| Revised browser source, option ON | 215,156 B | 18,248 B |
| ON minus OFF | +6,312 B | +712 B |

With the option OFF, no HostBrowser state or functions are linked. The shared
mode-aware M9001 adapter adds 168 Flash bytes and zero static RAM relative to the
unmodified base, including the reserved-record guard against stale browser replies. Feature costs depend on effective options; the earlier PR's
measurements used a different configuration and are not a universal byte price.

I also compiled both actual GHA Production presets with AURA and browser explicitly ON and all other inputs at their workflow defaults: C13 Pure and EVA01 each use **228,760 Flash / 19,472 static RAM bytes** and pass the unchanged gate. No explicitly selected menu was removed. These builds preserve the distinct Zelyonaya 2 and OctoEva-01 firmware identities.

Run `python3 test/test_c13_host_browser.py` for the host-serial and encoder simulation, `python3 test/test_c13_cleanup_protocol.py` for the existing M9001 native harness, and `python3 buildroot/share/e3v3se/check_profile.py config` and `build` for the committed profile and memory guard. The plugin suite uses OctoPrint's local storage implementation with simulated printer commands, events and drawing replies.

## Physical validation

Earlier PR hardware feedback confirmed browsing and print initiation on an earlier build. I have not physically validated this revised opt-in integration. The updated waiting screen, TJC print graphic fallback and optional bed leveling need a physical check.

1. Cold-boot with the stock LCD. Check Print, Back, nested and empty folders, and more than 30 files. Scroll in both directions. Include files with the same basename in different folders and long names with spaces and non-ASCII characters.
2. Select files with complete, absent and invalid thumbnails. Check that the native TJC print graphic appears when a thumbnail is unavailable. Verify estimate and filament against the host file, then cancel from the LCD. Confirm that browsing and previewing leave the printer idle.
3. Start a known small job by confirming from the LCD. Repeat with **Bed leveling** enabled and verify that probing finishes before the job starts. Check that the progress screen appears after the host starts the correct file. Exercise Tune, pause, resume, cancel, and a separate M600 job. Verify heater targets and finished behavior during attended tests.
4. Remove a selected file and repeat. Test browsing with the plugin disabled, unplug during listing and during a preview, then reconnect. Confirm that a fresh confirmation is required for a new job.
5. Check sustained printing, USB serial resend counts and display pacing on the actual C13 and Alpine host. Try with the installed MeatPack setting if applicable.

Only OctoPrint local G-code storage is browsable. When the panel font cannot display a character, the label shows a question mark. The full canonical path remains on OctoPrint. Directory changes made by another client become visible on re-entry. The revised C13 Pure/EVA01 and Alpine hardware path still needs physical acceptance.


## C14 Pure port validation

I ported the existing browser to `c14_pure_octoprint` without changing its
motion, driver UART, pin mapping, firmware identity, EEPROM or completion
implementation. `OCTOPRINT_FILE_BROWSER` and workflow `octoprint_file_browser`
remain OFF by default. The existing plugin switch remains required and OFF
by default; its browser negotiation has no C13-only board restriction.
Combined SD/host variants remain excluded. C14 does not gain AURA support.

Matched `STM32F401RE_creality` builds use STM32duino 2.6.0 and TMCStepper 0.8.10:

| Configuration | Linked Flash | Static RAM |
|---|---:|---:|
| Unmodified C14 Pure control at `474f175a8b` | 204,976 B | 17,532 B |
| Port, source defaults, browser OFF | 205,160 B | 17,532 B |
| Port, same source configuration, browser ON | 211,496 B | 18,244 B |

OFF adds 184 Flash bytes and zero static RAM for shared transport protection.
ON minus OFF adds 6,336 Flash bytes and 712 static RAM bytes in this C14 pair.
These are C14 measurements, separate from the earlier C13 results. Existing
C14 board/linker limits remain enforced; no C13 project gate is imported.
Native browser/protocol/navigation/pause tests pass, as do the profile and
generated-workflow checks. The stripped planner, stepper, FT Motion, settings,
pause, timer and driver initialization objects match the C14 control in the
matched source pair. The firmware was not flashed: C14 physical browser,
preview, start/cancel, reconnect and thumbnail acceptance remain pending.

I also compiled the actual C14 GHA Production defaults with only the browser
explicitly ON: 217,424 Flash bytes and 18,268 static RAM bytes. All other
workflow selections were retained. This is a different effective configuration
from the matched source-default pair above.
