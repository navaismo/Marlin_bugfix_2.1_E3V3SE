# Advanced firmware reference

[Main README](../README.md)

**This branch:** Host only; no printer-side SD jobs; M9001 v2 host drawing; thumbnails/metadata processed by the host. Details of other project protocols below are references, not additional compiled-in capabilities.

## Resonance host protocol

The host-armed flow uses `M495 Q2` → `echo:PIS:RT:READY:2`, then a start with `I<id> S W`. Homing/positioning emits `HOMED` and `ARMED_WAIT`; the host starts acquisition and sends `M495 I<id> R`, followed by `ARM_ACK`/`START`. `COMPLETE` follows motion drain. The arm wait expires after 30 seconds; `M496` cancels. The version 1 discovery/start path remains. See [resonance protocol and validation](resonance-host-events.md).

## Bed Level Map

Auto Z Offset's Delta and X variants share probing infrastructure. The optional Bed Level Map is in **Leveling**, reads a mesh snapshot without moving the printer, and preserves ordinary serial mesh output. Six-by-six measured points form five-by-five surface cells. It displays interpolated colors, min/max/range/standard deviation, the original assessment and QR help. Missing points are gray/INCOMPLETE. The title is centered yellow and background XYZ axes give depth. Encoder Back remains available during paced drawing; the default command interval is 10 ms (minimum 5 ms), adjustable with `BED_LEVEL_VISUALIZER_DRAW_DELAY_MS`.

| Bed-map rating | Maximum range (mm) | Maximum population standard deviation (mm) |
| --- | ---: | ---: |
| PERFECT | 0.3 | 0.1 |
| GOOD | 0.5 | 0.2 |
| OK | 1.0 | 0.3 |
| BAD | 2.0 | 1.0 |
| HORRIBLE | Above either BAD limit | Above either BAD limit |

The best rating must satisfy both limits; it is a mesh assessment, not a guaranteed first-layer result. The original help QR uses `https://bit.ly/navaismo-bed-leveling`. Auto-offset failure handling is described in [the safety review](auto-offset-safety.md).

## Thumbnail protocols

```mermaid
flowchart LR
    G["G-code / cached metadata"] --> P["OctoPrint image processing"]
    P --> Q["Normal numbered / MeatPack queue"]
    Q --> V["M9001 v2 validation"]
    V --> E["Bounded incremental executor"]
    E --> L["TJC LCD"]
    N["Native menus, fields and prompts"] --> L
```

The v2 executor has a bounded payload (42 bytes) rather than a full framebuffer. B/D/E/A records carry session IDs, sequence checks and CRC32; G-free Base64 preserves the existing MeatPack encoding constraint. Ordinary `ok` does not prove LCD completion: the matching final DONE/fence is required. Optional full-screen rendering requires explicit `M9001 QF` discovery and a full-screen BEGIN; it is not assumed by a thumbnail client. The host releases only its own job hold after preparation; it does not answer unrelated M600 prompts or auto-resume a real pause.

Print cards retain native Tune/pause/stop controls. `M73 L` provides current layers; `M9000 L/H/E` supplies total layers, nominal layer height and fixed total ETA in v2, while elapsed time comes from Marlin. Missing metadata use placeholders. Returning from Tune restores fields and controls without retransferring the thumbnail. `M117` uses the blue title/header temporarily and then restores the normal title; the header timeout is ten seconds and does not take over the print screen. Rendering CRC protects drawing records, not arbitrary G-code communication errors.

Pure MAIN Print opens the upload-to-host message with working Back. The job card keeps the filename, 96×96 thumbnail/frame, native progress cube, layer/height/ETA/elapsed fields, Tune/Pause/Stop and temperature/status fields. Labels are cyan, total layers/ETA yellow and live fields white. Missing images use MODEL. Older per-fixture traffic counts remain in the renderer documentation rather than being advertised as real transfer times.

## Legacy shaping precision

The legacy LCD input-shaping editor uses the same live frequency/damping setters as M593. Frequency 0 disables the axis; other values are bounded by the representable timer interval up to 999.99 Hz. Damping spans 0.00–1.00. FT Motion/AURA must be OFF for the legacy LCD menu.

## Profile and upstream maintenance

```sh
# After an intentional manual configuration edit
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint derive
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint check

# Review options disabled by this hardware profile after an upstream update
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint stale
```

For an upstream merge, review the changes, preserve fork hooks, take the appropriate upstream configuration baseline, then apply the active profile. Residual patch failures are a request to adapt the configuration, not to discard upstream code. Review stale options, run boundary/config/build checks and validate the affected variants before release. See the [fork working rules](../AGENTS.E3V3SE.md) for repository conventions.

## Developer checks

```sh
# These repository baseline checks compare against HEAD; review changes first
python3 buildroot/share/e3v3se/check_profile.py boundary
python3 buildroot/share/e3v3se/check_profile.py config
python3 buildroot/share/e3v3se/check_profile.py build
```

`--update` accepts a deliberate, reviewed baseline change; it is not permission to raise the product's memory budgets. Native and upstream build-test entry points remain available through the Makefile (`make unit-test-all-local`, `make tests-all-local`); focused commands are in [the contributor instructions](../.github/copilot-instructions.md).

## Settings and calibration context

Matching C13 reference configurations use V93 settings with 771 bytes in the tested layout. The wizard and enhanced PLR retain their separate raw EEPROM regions. Optional fields may change compatibility; a shared version label alone does not prove identical layouts for arbitrary selections. Keep measured extrusion calibration and check the loaded M92 E rather than copying a reference-machine value. [Auto-offset safety review](auto-offset-safety.md)
