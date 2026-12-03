# C13 standalone extruder candidate

I rebuilt the preserved `c13_tmc_debug` working configuration before changing the
driver declaration. Its BIN SHA256 is
`3404b3f428061a3bff16913511327ea7455c81efb4d9bd0f41266fa506a46c93`, identical
to the previously hardware-validated UART candidate. The rebuilt ELF differs
because its debug information records the new persistent build paths.

I then built one candidate with XYZ `TMC2208` and E0 `TMC2208_STANDALONE`.
I have not flashed or physically validated this standalone candidate, and I do
not consider the original TPU extrusion failure resolved yet.

## Scope

I use the factory-board premise that R89, between PB15 and extruder UART, is not
populated. I made no hardware changes and did not independently measure R89.
The original E All LOW result also occurs with official Creality firmware.

I preserved the validated UART source byte-for-byte, TIM7, 19200 requested baud,
STM32duino 2.6.0, TMCStepper 0.8.10 and the `0x08007000` vector/firmware address.
The existing dependency applicator re-applied its tracked patch to pristine
project-local TMCStepper sources in both builds; global packages were not edited.

I preserved both motion engines, FT Motion as the default, EDGE_STEPPING,
`FTM_DIR_CHANGE_HOLD_E`, default E-steps 715.12 and the existing XYZ settings.
I did not change either motion engine or introduce an E-steps conversion.
The candidate identifier adds `E0_STANDALONE`; the short version is preserved.

`MONITOR_DRIVER_STATUS` remains disabled. I also set the inactive monitoring
block's `CURRENT_STEP_DOWN` to zero and commented out `STOP_ON_ERROR` and
`REPORT_CURRENT_CHANGE`, so that enabling a diagnostic option later cannot
silently enable those automatic actions. Thermal protection and watchdog remain
enabled. `TMC_DEBUG` is available for manual queries only.

## Compiled verification

I compiled ARM probes using each firmware build's exact compiler flags, compared
the results, and inspected both linked ELFs and their disassembly.

| Property | UART baseline | Standalone candidate |
| --- | --- | --- |
| XYZ double-edge stepping | Enabled | Enabled |
| E double-edge stepping | Enabled | Disabled |
| E UART object / initialization | Present | Absent |
| E conventional STEP pulses | No | Yes |
| Minimum STEP HIGH / LOW configuration | 100 / 100 ns | Unchanged |
| Direction pre / post configuration | 50 / 50 microseconds | Unchanged |
| FT direction-change hold on E | Enabled | Enabled |
| FT pressure compensation | Available | Available |
| Traditional LIN_ADVANCE | Disabled | Unchanged |
| Standard Motion | Available | Available |
| FT Motion | Available, default | Available, default |
| Watchdog | Four seconds | Unchanged |
| Periodic TMC monitoring | Absent | Absent |
| Default E-steps | 715.12 | 715.12 |
| Static RAM | 18116 bytes | 18048 bytes |
| Linked application flash | 234280 bytes | 232056 bytes |

I retained these exact artifacts:

| Artifact | SHA256 |
| --- | --- |
| `C13_UART_BASELINE.bin` | `3404b3f428061a3bff16913511327ea7455c81efb4d9bd0f41266fa506a46c93` |
| `C13_UART_BASELINE.elf` | `c804617bac12f5ae476ab26e6d6de0ba28bb456616985ae73233249d42e8fe53` |
| `C13_E0_STANDALONE.bin` | `372b770a61ef9ef9c9c381f3e7ae69aceace9d6ee54fc79d689211e08bfe4463` |
| `C13_E0_STANDALONE.elf` | `d1ba05de55837fcbd753d50b1d00ad022f85f061eb27c9edc5bb19e5c6cd7c87` |

I found exactly three changed values in the compiled configuration probe: E UART,
E configurable-TMC classification, and E double-edge stepping. Pulse timing,
direction timing, XYZ current/microsteps/interpolation/hybrid settings and
movement-mode availability did not change.

The factory maximum E feedrate is 30 mm/s: approximately 21453.6 commanded
steps/s at 715.12 steps/mm. The regression G-code overrides this with `M203 E40`,
approximately 28604.8 steps/s if that limit is reached with K=0. I have not
measured a sustainable hardware step-rate limit. The configured driver cap
5 MHz, the FT timer resolution 2 MHz, and the estimated Standard Motion
single-step ISR budget 61538 Hz are different quantities; none establishes
actual sustained printer throughput.

I retained the existing `FTM_SHAPER_E` compiler warning. E shaping remains off;
FT pressure compensation still exists independently of E UART. I did not enable
additional shaping or change motion tuning to remove the warning.

## Regenerated software tests and diagrams

The previous `/tmp` harness and traces did not survive reboot. I regenerated a
new suite from the actual local SoftwareSerialM 1.0.0 / TMCStepper 0.7.3 reference
and the preserved compatibility source. This is not a recovery of identical old
test files, nor a fresh physical UART measurement.

I passed 22 UART executions: reference and compatibility each run valid reads,
32 repeated reads, axis transitions, initialization writes/readback, absent
responses, CRC errors, retry recovery, wrong headers, truncated frames and bad
stop bits. Compatibility also runs stalled-timer and masked-interrupt tests.
The transaction functions are extracted from the real library sources; GPIO,
clock and timer services are native simulation shims. Three empty reference
busy-waits yield to the simulator; the firmware transport source is unchanged.

I matched transmitted bits and byte spacing, and the common receive samples and
turnaround in the single-read comparison. The modeled timer interval is
1225/72 MHz = 17.013889 microseconds; byte-start spacing is 561.458333
microseconds; release occurs 306.25 microseconds after final stop-bit start.
Compatibility deliberately reclaims output later than the reference and has no
modeled overlapping driver/output-enable events in these cases.

I also passed four native pulse-path executions: baseline/candidate under
Standard and FT Motion. I used the actual ARM-resolved STEP macros, the extracted
FT ISR, Standard Motion's pulse macros, the FT direction-hold function and FT
pressure formula. Each execution checks 192 commanded steps, forward/retraction
net counts, edge/rising-edge counts, one-frame direction hold, K=0, K>0 and no
pressure compensation on retractions. Simulated rates are 1, 21.454 and 60 kHz.
The GPIO shim assigns a synthetic 500 ns cost per store; pulse widths and CPU
throughput in these diagrams are not physical measurements or certified limits.
I did not simulate the complete planner, scheduler or full print in this harness.

I generated 12 comparative VCD traces for GTKWave and three standalone SVGs.
All carry simulation labels. Previous physical XYZ UART/CRC/M906/M122 validation
remains separate evidence; the new E pulse pattern still needs printer testing.

## EEPROM

I compared the actual ARM `SettingsDataStruct` layout and the active serialized
read/write sequence for both builds: V93, 771 bytes, 60 fields, identical field offsets and
128 identical serialization operations. Driver-class changes do not remove the E
storage slots or change extruder count. No EEPROM version bump or reset is needed
for this change.

I preserved firmware storage and loading of extrusion calibration, Z-offset and
leveling. I did not access or alter the physical printer's EEPROM. On startup,
saved calibration can override compiled defaults; compare reports before and
after flashing. Do not run `M502` as part of this validation and do not overwrite
a previously calibrated E value with a blind `M92` command.

E's UART current/mode/threshold slots are ignored in standalone. Saving settings
can replace those unused slots; returning later to E UART requires reviewing E
driver settings again. This does not affect the E steps/mm slot.

## Diagnostic commands

| Command | Candidate behavior |
| --- | --- |
| `M122 Q` | One X IOIN read with CRC and elapsed time |
| `M122 X V`, `M122 Y V`, `M122 Z V` | Full XYZ register access |
| `M122` | E is omitted from UART reporting and connection checks |
| `M906` | XYZ current control remains; E is not controllable over UART |
| `M569` | XYZ mode selection remains; E is not configurable |
| `M913` | XYZ hybrid thresholds remain; E is not configurable |
| `M493 S0` / `M493 S1` | Select Standard / FT Motion in this one candidate |
| `M900 K0` | Disable pressure compensation for the first validation stages |

I found no linked periodic TMC-monitor routine in either ELF. This change adds
no periodic register requests during printing. Explicit diagnostics, startup
initialization and requested configuration writes still use XYZ UART. Full manual
register dumps can block the main loop and belong in the idle checks below.

## Physical validation, one candidate and no automatic recalibration

Before installing the candidate, record the current `M503`, `M851`, `M420 V`,
`M493` and `M900` outputs. Keep the known-good baseline BIN available.

1. Install the standalone candidate manually and complete a full power cycle,
   including removing USB backpower if it keeps the controller/drivers powered.
   Confirm the `E0_STANDALONE` build identifier with `M115`.
2. While idle, send `M155 S0`, `M122 Q`, `M122 X V`, `M122 Y V`, `M122 Z V`.
   Expect valid CRC, VERSION 0x20 and XYZ connection OK. E must be omitted.
3. Compare `M503`, `M851` and `M420 V` with the pre-flash record. Check the
   retained E calibration, leveling, Z-offset, XYZ currents and thresholds.
   Do not reset or save EEPROM during the initial tests.
4. Heat to the appropriate temperature for the loaded material. The supplied TPU
   file starts at 205 C, then uses 200 C. Keep cold-extrusion protection enabled.
   With a filament reference mark, request a short slow 5 mm extrusion and measure
   actual intake. Stop if there is a clear 2x/0.5x scale error or skipped steps;
   record it without compensating with E-steps.
5. Select Standard Motion and run the following block. Record extrusion and
   retraction behavior; the block requests a net 5 mm intake.

   ```gcode
   M400
   M493 S0
   M900 K0
   M83
   G1 E5 F60
   M400
   G1 E-1 F120
   M400
   G4 P1000
   G1 E1 F120
   M400
   ```

6. Repeat the same block with `M493 S1`. Keep `M900 K0` and compare FT Motion
   against Standard Motion before increasing speed.
7. Re-run the unmodified `Flexi_Lace_TPU_1h39m.gcode` through OctoPrint, first
   with FT Motion and K=0. This branch is host-only; it does not print from SD.
   The file contains no `M493` or `M900`, but host startup scripts can still
   override them: confirm the active mode/K before starting. The file sets
   `M203 X700 Y700 Z10 E40`; preserve the initial reports and restore original
   limits afterward if needed. Keep checksum/transport faults, pauses, feed
   accuracy and layer quality in the test record. If needed, compare the same
   file under Standard Motion using the same candidate, without another flash.
8. Only after all previous stages pass, test FT pressure compensation explicitly
   with a previously justified material-specific K, then repeat the TPU print.
   Do not automatically save or recalibrate. Restore the desired motion mode,
   limits, extrusion mode and K from the recorded settings when finished.

The retained G-code SHA256 is
`ccfa630969889be2faec79a2074d5a8157dac4a30aa2aa3187797a2c5225378c`.

## Persistent artifacts and reproduction

I stored the complete build sources, baseline/candidate BIN and ELF, build logs,
compiler commands, dependency snapshots/manifests, patches, tests, diagrams and
validation results under:

```text
/home/shaka/Projects/Marlin/Artifacts/TMC_Research/2026-12-01-C13-E0-standalone/
```

Essential scripts live in `buildroot/share/e3v3se/tmc_research/` and the native
harness in `test/tmc_compat/`. The artifact bundle includes copies as well.
I pinned SOURCE_DATE_EPOCH to 1796086818 in both builds. Use a fresh output
directory for a full rebuild; do not overwrite the archived evidence.

```sh
python3 buildroot/share/e3v3se/tmc_research/build.py \
  --source /path/to/source-snapshot --output /path/to/fresh-output \
  --core /path/to/artifacts/pio-core --label C13_E0_STANDALONE
python3 -m unittest discover -s test -p test_tmc_uart_compat_patch.py
python3 buildroot/share/e3v3se/tmc_research/validate.py /path/to/artifacts
python3 test/tmc_compat/run_uart.py /path/to/artifacts
python3 test/tmc_compat/run_steps.py /path/to/artifacts
python3 test/tmc_compat/render_traces.py /path/to/artifacts
```

The ARM validation script needs pyelftools; the native harness needs g++ and
Python. The complete command log is retained with the artifacts. No script
flashes, commits, pushes or merges firmware.
