# Marlin for the Creality Ender-3 V3 SE — EVA-01 Pure OctoPrint (C13)

<!-- marlin-installation-guide -->
> [!TIP]
> **Looking for firmware, installation instructions or help setting up your Ender-3 V3 SE?**
>
> Visit the project's user guide for firmware selection, installation, calibration and everyday printing.
>
> [**Open the user guide →**](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/) · English · Español · Русский
<!-- /marlin-installation-guide -->

A community-driven, upstream-first **Marlin 2.1.x** firmware fork for the **Creality Ender-3 V3 SE**. It brings native Creality LCD controls, extended calibration, SD and OctoPrint integration, and customizable motion features together while keeping Marlin's core architecture close to upstream.

**EVA-01 Pure OctoPrint (C13).** EVA-01 cosmetic theme for the Pure OctoPrint firmware, with the same functional architecture. Hardware: C13, STM32F103RE-class compilation target. Build environment: `STM32F103RET6_creality`; configuration profile: `c13_pure_octoprint`.

This README is for advanced users who want to understand, customize or build the firmware. Start with the [user guide](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/) for installation and everyday printing, and the [Wiki](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki) for extended procedures and references.

## Contents

- [Firmware highlights](#firmware-highlights)
- [Introducing AURA](#introducing-aura)
- [Supported hardware and firmware variants](#supported-hardware-and-firmware-variants)
- [Build profiles and firmware distribution](#build-profiles-and-firmware-distribution)
- [Optional features and measured memory footprint](#optional-features-and-measured-memory-footprint)
- [Memory recommendations and configuration trade-offs](#memory-recommendations-and-configuration-trade-offs)
- [Advanced configuration and G-code](#advanced-configuration-and-g-code)
- [Repository architecture and upstream integration](#repository-architecture-and-upstream-integration)
- [Building and customization](#building-and-customization)
- [Validation and known limitations](#validation-and-known-limitations)
- [Documentation and community](#documentation-and-community)
- [Credits, license and upstream attribution](#credits-license-and-upstream-attribution)
- [Original upstream README](#marlin-3d-printer-firmware)

## Firmware highlights

Project-wide highlights; the [branch details](#this-firmware-variant) identify which capabilities are available here.

- **Native LCD integration:** encoder navigation, Tune controls, progress, temperature fields, pause/M600 prompts and configurable preheat presets.
- **Calibration tools:** Automatic Z Offset using the load-cell/CRTouch path, optional Bed Level Visualizer with a filled heatmap, mesh assessment and QR help, plus optional skew and Z-home menus.
- **A choice of print sources:** standalone SD, combined SD/host, or lighter Pure OctoPrint firmware with host-side thumbnail processing.
- **Thumbnails and print information:** model previews, layers, elapsed time and remaining-time fields, with native printing controls.
- **Motion customization:** Marlin Fixed-Time Motion, Input Shaping, Pressure Advance, optional resonance testing and Pinput host integration.
- **AURA extrusion:** centered triangular PA smoothing and a dedicated extruder execution path for supported C13 variants.
- **Selectable features:** build presets, measured memory costs, optional preheat alerts, completion sound and enhanced SD power-loss recovery.

<p align="center">
  <img src="docs/assets/lcd-eva01/splash.png" width="140" alt="EVA-01 OctoPrint and Marlin splash artwork with original author credits">
  <br>
  <img src="docs/assets/lcd-eva01/main-print.png" width="80" alt="Native Print icon">
  <img src="docs/assets/lcd-eva01/main-prepare.png" width="80" alt="Native Prepare icon">
  <img src="docs/assets/lcd-eva01/main-control.png" width="80" alt="Native Control icon">
  <img src="docs/assets/lcd-eva01/main-leveling.png" width="80" alt="Native Leveling icon">
</p>

EVA-01 LCD resources from the [TJC project](https://github.com/eduard-sukharev/TJC-firmware-reverse-engineering), retaining their original credits. These are artwork references, not running-screen captures. On C13 Pure/EVA01, enabling `OCTOPRINT_FILE_BROWSER` and the matching plugin setting makes Print open the [native OctoPrint file browser](docs/octoprint-file-browser.md). Both options default OFF; otherwise Print retains the upload-to-host message with Back. [Artwork provenance](docs/assets/README.md).

<p align="center">
  <img src="docs/assets/aura/AURA.svg" width="480" alt="AURA — Adaptive Unified Rate Advance — Project R89">
</p>

## Introducing AURA

### Adaptive Unified Rate Advance

> **AURA in this branch:** Optional; **OFF by default**.

Born from Project R89, AURA introduces an alternative extrusion architecture for Marlin Fixed-Time Motion, combining Pressure Advance, centered triangular smoothing and dedicated extruder execution.

By retaining Marlin's trajectory generation and Input Shaping infrastructure while introducing its own extrusion processing and execution path, AURA is designed to improve extrusion reliability and provide predictable pressure compensation.

**Key capabilities**

- Pressure Advance with centered triangular smoothing.
- Dedicated extruder STEP/DIR execution.
- Native integration with Marlin Fixed-Time Motion.
- Compatibility with Input Shaping.
- Configurable Pressure Advance and smoothing window.
- Support for filament changes, purge and resume operations.
- Optional diagnostic instrumentation.

Pressure Advance adjusts extrusion demand as the extrusion rate changes. Centered triangular smoothing blends neighboring compensated trajectory samples, weighting samples near the center more heavily to soften abrupt changes. Printing pressure lead applies to forward extrusion with XY motion; E-only purges and retractions receive no such lead. The dedicated E executor follows the coordinated motion plan, keeping extrusion synchronized with XYZ.

Use `M900 K…` for PA, `M9002` for status and `M9002 S1 T…` for a 0.002–0.080 s smoothing window. The window is not saved by M500; supported K settings follow normal persistence rules.

AURA is available as an optional feature for supported C13 firmware variants.

Its architecture, mathematical foundations, development history and validation methodology are covered in [AURA — Rethinking Extrusion on the Ender-3 V3 SE](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki/AURA-Rethinking-Extrusion-on-the-Ender-3-V3-SE).

```mermaid
flowchart LR
    P["Marlin planner"] --> FT["Fixed-Time Motion trajectory"]
    FT --> IS["XYZ Input Shaping"]
    FT --> A["AURA extrusion processing<br>PA + centered triangular smoothing"]
    IS --> C["Coordinated stepping plan"]
    A --> C
    C --> XYZ["XYZ execution"]
    C --> E["Dedicated AURA E executor"]
```

Conceptual architecture, not a measured waveform. [C13 Pure, EVA-01 and standalone SD](#supported-hardware-and-firmware-variants) are the initial AURA targets. AURA is opt-in and disabled by default in the source/build configuration.

## Supported hardware and firmware variants

<a id="branches"></a>
<a id="supported-hardware-and-branches"></a>

### This firmware variant

| Item | This branch |
| --- | --- |
| Firmware identity | `v2.1.x OctoEva-01` ([Version.h](Marlin/src/inc/Version.h)) |
| Board / compilation target | `BOARD_CREALITY_V3_GD303`; STM32F103RE-class target (tested C13 hardware: GD32F303RET6) |
| PlatformIO / profile | `STM32F103RET6_creality` / `c13_pure_octoprint` |
| Printing mode | Host only; no printer-side SD jobs |
| LCD theme | EVA-01; artwork installed separately |
| Thumbnails / plugin | M9001 v2 host drawing; thumbnails/metadata processed by the host. LCD_E3V3SE with v2 support; matching TFT resources required. |
| Power-loss recovery | Unavailable; host-only firmware excludes SD recovery |
| AURA | Optional; **OFF by default**. |
| Memory policy | C13 gate: 241,172 Flash / 26,214 static RAM bytes |

[Workflow options and defaults for `c13_octorpint_cleanu_eva01`](docs/workflow-options.md) list the selections available on this branch.

The default branch is **[c13_sd](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c13_sd)**. Choose the motherboard revision and printing mode before selecting firmware.

| Branch | Board / target | Printing mode | LCD / thumbnail protocol | AURA |
| --- | --- | --- | --- | --- |
| [c13_pure_octoprint](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c13_pure_octoprint) | C13, STM32F103RE-class | Host only | Standard theme, M9001 v2 | Optional |
| [c13_octorpint_cleanu_eva01](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c13_octorpint_cleanu_eva01) | C13, STM32F103RE-class | Host only | EVA-01 cosmetic theme, M9001 v2 | Optional |
| [c13_sd](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c13_sd) | C13, STM32F103RE-class | Standalone SD | Native SD thumbnails and metadata | Optional |
| [c13_octoprint](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c13_octoprint) | C13, STM32F103RE-class | SD + host | Legacy M9001 v1 | Unsupported; memory constrained |
| [c14_sd](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c14_sd) | C14, STM32F401RE | Standalone SD | Native SD thumbnails and metadata | Under investigation |
| [c14_octoprint](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c14_octoprint) | C14, STM32F401RE | SD + host | Legacy M9001 v1 | Under investigation |
| [c14_pure_octoprint](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/c14_pure_octoprint) | C14, STM32F401RE | Host only | M9001 v2 | Under investigation |

C13 uses `BOARD_CREALITY_V3_GD303` and an STM32F103RE-class compilation target; GD32F303RET6 is confirmed on the tested C13 board. C14 has a separate STM32F401RE board/pin map and environment.

**Host-only firmware still supports firmware installation through the SD bootloader.** It excludes printer-side SD job printing and PLR. Standalone SD builds retain ordinary serial G-code control; combined variants add OctoPrint LCD integration. EVA-01 changes appearance and firmware identity while sharing the Pure variant's functional architecture.

For host thumbnails, use the maintained [LCD_E3V3SE plugin](https://github.com/navaismo/Octoprint-LCD_E3V3SE/tree/main), which supports both M9001 protocols. Pure/EVA need a v2-capable sender; combined variants use v1 START/C/END. Match the plugin, firmware and TFT artwork. See the [protocol compatibility guide](https://github.com/navaismo/Octoprint-LCD_E3V3SE/blob/main/docs/unified-protocols.md).

Standard C14 firmware support remains available separately from AURA. AURA is not available on C14 while integration is under investigation; there is no confirmed dedicated C14 STM32F401 board for physical AURA validation or promised release date.

## Build profiles and firmware distribution

The machine configuration profile identifies the hardware variant. Build presets choose diagnostics and calibration tools:

| Preset | Choose it for | Default policy |
| --- | --- | --- |
| **Production** | Everyday printing | AURA opt-in; extended instrumentation and resonance/Pinput calibration OFF; applicable hardware policy enforced |
| **Diagnostic** | Troubleshooting and collecting additional information | Applicable AURA counters and driver debugging; extra memory may rule out some combinations |
| **Development** | Advanced calibration and development | Explicit tool selection; does not enable every optional feature automatically |

Leveling Debug (`DEBUG_LEVELING_FEATURE`) is **OFF in all presets and is not a workflow option**. It remains available through manual source configuration. Bed Level Visualizer, normal serial mesh output, Auto Z Offset and probing remain available.

`Auto` follows the preset or mandatory hardware policy. Explicit choices are preserved; conflicting choices fail with an explanation. Pinput derives its resonance, FT Motion and emergency-parser dependencies. The legacy Input Shaping LCD menu requires FT Motion OFF.

Lightweight `M9002` status is part of an AURA build; `AURA_DIAGNOSTICS` adds optional counters for troubleshooting. Hardware-required driver debugging is separate and may remain compiled in Production. Periodic driver monitoring is disabled by the preset policy.

<a id="distribution-and-existing-files"></a>

### Firmware downloads

Start at the [user guide](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/) for published firmware and installation instructions. The distribution model is precompiled Production firmware for supported configurations, with Diagnostic, Development and custom selections through GitHub Actions.

Choose firmware by board, printing mode and the explicit **AURA OFF/ON** label in [Releases](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases). AURA ON applies only to eligible C13 standalone SD, Pure OctoPrint and EVA01 builds; C14 and combined SD/host do not support AURA. Source defaults remain OFF. The older [Zelyonaya_1 bundles](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/tag/Zelyonaya_1) contain C13 firmware; they are not C14 downloads.

## Optional features and measured memory footprint

<a id="common-switches"></a>

These are marginal linked-memory measurements, not source-file sizes. Most controls use C13 Pure with AURA ON; SD-specific features use standalone SD, while FT Motion, driver-debug and legacy-shaping controls use AURA OFF. Dependencies can overlap, so costs are not universally additive and are not assumed identical on C14. **UNMEASURED is not zero.**

| Feature | Purpose / dependencies | Flag / configuration file | Availability | Default | Flash cost | RAM cost |
| --- | --- | --- | --- | --- | --- | --- |
| AURA | Independent extrusion execution with centered triangular pressure advance. FT Motion; C13 standalone-E, UART, TMC_DEBUG and pulse policy; conventional LA excluded. | `AURA` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L36) | C13 Pure, C13 EVA01, C13 SD | OFF | +8,896 B | +1,196 B |
| AURA diagnostics | Extended counters for troubleshooting AURA. AURA ON; lightweight M9002 status remains when counters are OFF. | `AURA_DIAGNOSTICS` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L37) | C13 Pure, C13 EVA01, C13 SD | Auto (profile/policy) | +3,740 B | +364 B |
| Auto Z Offset — Delta | Select the Delta-pattern automatic Z-offset routine. Shared mandatory probe/HX711 code remains; marginal cost does not represent the full probe subsystem. | `D_ROUTINE_AUTO_OFFSET` / [`Configuration.h`](Marlin/Configuration.h#L155) | All seven variants | ON | +0 B | +0 B |
| Auto Z Offset — X | Select the X-pattern automatic Z-offset routine. Shared probe/HX711 subsystem; no recalibration or EEPROM reset occurs. | `X_ROUTINE_AUTO_OFFSET` / [`Configuration.h`](Marlin/Configuration.h#L147) | All seven variants | OFF | +16 B | +0 B |
| Bed Level Visualizer | Inspect the colored mesh, assessment and QR from Leveling. Existing leveling mesh and DWIN; optional LCD helpers share code. | `BED_LEVEL_VISUALIZER` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1802) | All seven variants | OFF | +5,176 B | +304 B |
| Bed MINTEMP override | Existing option bypassing only the bed minimum-temperature check. Inventory control only, default OFF; never a memory-saving recommendation. | `E3V3SE_IGNORE_BED_MINTEMP` / [`Configuration.h`](Marlin/Configuration.h#L1023) | All seven variants | OFF | -24 B | +0 B |
| Custom Extrude menu | Edit custom extrusion lengths from the LCD. DWIN menu; ordinary extrusion remains without the extra menu. | `DWIN_CUSTOM_EXTRUDE` / [`Configuration.h`](Marlin/Configuration.h#L2697) | All seven variants | OFF: C13 SD; ON: other variants | +1,584 B | +0 B |
| Driver debugging | TMC_DEBUG register diagnostics and M122. Mandatory with AURA; marginal standalone measurement uses AURA OFF. | `TMC_DEBUG` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L3796) | All seven variants | Auto (profile/policy) | +8,200 B | +8 B |
| Extra Preheat Labels | Add the extra material presets. Optional stored presets; existing EEPROM compatibility rules still apply. | `EXTRA_PREHEAT_LABELS` / [`Configuration.h`](Marlin/Configuration.h#L2681) | All seven variants | OFF: C13 SD; ON: other variants | +1,664 B | +16 B |
| FT Motion | Fixed-time motion, shaping and pressure compensation. Required by AURA and Pinput; incompatible with the legacy LCD shaping menu; Standard Motion remains compiled. | `FT_MOTION` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1178) | All seven variants | ON | +15,772 B | +4,132 B |
| LCD Dimmer menu | Configure LCD brightness and dimming. DWIN; optional menus share rendering helpers. | `DWIN_DIMM_MENU` / [`Configuration.h`](Marlin/Configuration.h#L281) | All seven variants | OFF: C13 SD; ON: other variants | +816 B | +0 B |
| LCD Input Shaping menu | Edit legacy M593 X/Y input shaping. FT Motion and AURA must be OFF; includes legacy X/Y shapers and their queues. | `DWIN_INPUT_SHAPING_MENU` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1298) | All seven variants | OFF | +4,624 B | +5,100 B |
| LCD Skew menu | Calculate skew correction from LCD measurements. Derives SKEW_CORRECTION; table cost includes correction unless already present. | `DWIN_SKEW_MENU` / [`Configuration.h`](Marlin/Configuration.h#L2588) | All seven variants | OFF | +5,488 B | +36 B |
| LCD Thumbnail rendering | Render G-code thumbnails and supported metadata. Selectable in SD/legacy/C14 host workflows; fixed ON in Pure/EVA host architecture. | `DWIN_RENDER_THUMBNAIL` / [`Configuration.h`](Marlin/Configuration.h#L137) | C13 SD, C13 SD+host, C14 SD, C14 SD+host; fixed ON: C13 Pure, C13 EVA01, C14 Pure | ON | +6,116 B | +3,540 B |
| LCD Z Home menu | Edit the post-homing Z height. Optional stored field; selected configurations may have different EEPROM layouts. | `DWIN_ZHOME_MENU` / [`Configuration.h`](Marlin/Configuration.h#L2004) | All seven variants | OFF: C13 SD; ON: other variants | +564 B | +4 B |
| MeatPack | Compress host serial G-code traffic. Serial protocol support; not a motion engine. | `MEATPACK_ON_SERIAL_PORT_1` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L4283)<br>`MEATPACK_ON_SERIAL_PORT_2` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L4284) | All seven variants | ON: host variants; OFF: standalone SD | +816 B | +40 B |
| Native resonance testing | Generate native resonance calibration sweeps. FT Motion calibration; independent from Pinput host events. | `RESONANCE_TEST` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1329) | All seven variants | Auto (profile/policy) | +4,544 B | +192 B |
| OctoPrint LCD file browser | Browse and start local host uploads from the LCD. Requires M9001 v2 and the matching plugin setting; both selectors default OFF. | `OCTOPRINT_FILE_BROWSER` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L2230) | C13 Pure, C13 EVA01, C14 Pure | OFF | +6,312 B: C13; +6,336 B: C14 (AURA OFF) | +712 B |
| OctoPrint plugin integration | Integrate host controls and printing status with the LCD. Selectable legacy/host branches; fixed ON in Pure/EVA. Legacy OFF control currently fails compilation (HostPrint guard). | `OCTOPRINT_PLUGIN` / [`Configuration.h`](Marlin/Configuration.h#L138) | C13 SD+host, C14 SD+host; fixed ON: C13 Pure, C13 EVA01, C14 Pure | ON | UNMEASURED | UNMEASURED |
| One Click Print | Preview/start the selected newest SD print. Requires SD; unavailable in host-only Pure/EVA. | `ONE_CLICK_PRINT` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1898) | C13 SD, C13 SD+host, C14 SD, C14 SD+host | ON: standalone SD; OFF: host variants | +560 B | +0 B |
| Pinput resonance events | Correlate resonance sweeps with the host plugin. Derives RESONANCE_TEST, FT_MOTION and EMERGENCY_PARSER. Package cost includes them unless already present. | `PINPUT_RESONANCE_EVENTS` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1331) | C13 Pure, C13 EVA01, C13 SD+host, C14 Pure | OFF | +16,372 B | +572 B |
| Power Loss Recovery | Save SD recovery checkpoints and expose the advanced LCD menu. POWER_LOSS_RECOVERY + DWIN_PLR_MENU; SD only; memory and periodic IO costs are separate concerns. | `POWER_LOSS_RECOVERY` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1928)<br>`DWIN_PLR_MENU` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L1930) | C13 SD, C13 SD+host, C14 SD, C14 SD+host | OFF | +6,812 B | +668 B |
| Preheat Alert | Sound an alert when LCD preheating completes. Existing buzzer/DWIN support; independent of Print Done Sound. | `PREHEAT_ALERT` / [`Configuration.h`](Marlin/Configuration.h#L2696) | All seven variants | OFF | +472 B | +8 B |
| Print Done Sound | Play completion audio with the validated B3 ordering. DWIN_LCD_BEEP derived; runtime sound switch starts OFF even when compiled in. | `DWIN_PRINT_DONE_SOUND` / [`Configuration_adv.h`](Marlin/Configuration_adv.h#L2237) | All seven variants | ON: host variants; OFF: standalone SD | +648 B | +8 B |
| Skew Correction | Apply configured geometric skew compensation. Underlying transformation is also required by the optional Skew menu. | `SKEW_CORRECTION` / [`Configuration.h`](Marlin/Configuration.h#L2581) | All seven variants | OFF | +1,400 B | +12 B |

<picture>
  <source media="(prefers-color-scheme: dark) and (max-width: 600px)" srcset="docs/memory-footprint/charts/feature-flash-dark-mobile.svg">
  <source media="(max-width: 600px)" srcset="docs/memory-footprint/charts/feature-flash-light-mobile.svg">
  <source media="(prefers-color-scheme: dark)" srcset="docs/memory-footprint/charts/feature-flash-dark.svg">
  <img alt="Marginal Flash consumption per feature; matched reference pairs vary by row" src="docs/memory-footprint/charts/feature-flash-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark) and (max-width: 600px)" srcset="docs/memory-footprint/charts/feature-ram-dark-mobile.svg">
  <source media="(max-width: 600px)" srcset="docs/memory-footprint/charts/feature-ram-light-mobile.svg">
  <source media="(prefers-color-scheme: dark)" srcset="docs/memory-footprint/charts/feature-ram-dark.svg">
  <img alt="Marginal static RAM consumption per feature; excludes runtime stack and heap" src="docs/memory-footprint/charts/feature-ram-light.svg">
</picture>

[Mobile Flash — light](docs/memory-footprint/charts/feature-flash-light-mobile.svg) · [dark](docs/memory-footprint/charts/feature-flash-dark-mobile.svg) · [Mobile RAM — light](docs/memory-footprint/charts/feature-ram-light-mobile.svg) · [dark](docs/memory-footprint/charts/feature-ram-dark-mobile.svg). Purple identifies the manual-only development option below.

| Manual development option | Source macro | Default in every preset | Marginal Flash | Marginal static RAM |
| --- | --- | --- | ---: | ---: |
| Leveling Debug (manual) | `DEBUG_LEVELING_FEATURE` / [`Configuration.h`](Marlin/Configuration.h#L2330) | OFF; absent from workflows | +10,600 B | +24 B |

Native resonance testing is independent of Pinput; the Pinput cost includes its sweep generator. Skew menu cost includes correction. Pure/EVA host thumbnail layout is fixed ON; the measured SD parser cost is not a removable Pure buffer price. OctoPrint integration is UNMEASURED because the matched OFF control fails compilation. See the [feature matrix and measurement pairs](docs/memory-footprint/FEATURE_COST_MATRIX.md) and [canonical JSON](docs/memory-footprint/FEATURE_COST_MATRIX.json).

Environment and build preset are selectors, not features with a universal byte price. The table's default states describe workflow/profile policy; direct source configuration is a separate layer. A zero marginal result (for example the shared Auto Z Offset path) does not mean that the underlying subsystem occupies no memory.

## Memory recommendations and configuration trade-offs

<a id="memory-budget"></a>

| C13 resource | Recommended operational budget |
| --- | ---: |
| Application Flash | **241,172 bytes** |
| Static RAM | **26,214 bytes** |

These conservative recommendations come from practical testing: configurations close to or above them have shown instability and unexpected resets. Custom feature selections remain available, but exceeding the C13 budgets is rejected by the supported build path; direct PlatformIO compilation does not bypass this check. Stability outside these budgets cannot be guaranteed.

The C13 compilation target describes 512 KiB Flash and 64 KiB RAM. Its application allowance is 495,616 Flash bytes after the bootloader reservation (`0x08007000`). The operational budgets leave additional margin below those limits. Linked Flash counts `.text + .rodata + .data`; static RAM counts `.data + .bss` and excludes peak stack, interrupt nesting and other transient requirements.

**GitHub Actions and direct `pio run` builds for the supported C13 product targets enforce the same memory gate.** An over-budget build fails the post-build gate and produces no eligible packaged BIN. Editing source configuration or invoking PlatformIO directly does not bypass enforcement; there is no workflow override. C14 retains its own board/linker limits; the C13 budgets are not applied to it. See the [measurement methodology](docs/memory-footprint/MEASUREMENT_METHODOLOGY.md).

<a id="profile-footprints-and-practical-selections"></a>

### Measured profile footprints

Pure OctoPrint leaves more memory available because it omits printer-side SD printing. Standalone SD includes file browsing, filesystem state, thumbnail/metadata parsing and native SD controls, so enabling AURA calls for more selective optional features.

| Measured configuration | Flash bytes | Static RAM bytes | Result |
| --- | ---: | ---: | --- |
| Pure Production, AURA OFF | 208,676 | 17,536 | Within C13 recommendations |
| Pure Production, AURA ON — matched reference | 217,572 | 18,732 | Within C13 recommendations |
| EVA-01 Production, AURA ON — matched reference | 217,564 | 18,732 | Within C13 recommendations |
| C13 SD Production, AURA OFF | 229,428 | 22,464 | Within C13 recommendations |
| C13 SD Production, AURA ON — workflow defaults | 238,308 | 23,660 | Within C13 recommendations |
| C13 SD Production, AURA ON + sound | 238,956 | 23,668 | Within C13 recommendations |
| Pure Diagnostic, AURA ON | 221,312 | 19,096 | Within C13 recommendations |
| EVA-01 Diagnostic, AURA ON | 221,304 | 19,096 | Within C13 recommendations |
| C13 SD Diagnostic, AURA ON | 242,048 | 24,024 | Rejected by C13 gate |
| C13 combined Production, AURA OFF — workflow defaults | 252,260 | 28,284 | Rejected by C13 gate |
| C14 SD Production, AURA OFF | 242,688 | 22,836 | C14 board/linker checks pass |
| C14 combined Production, AURA OFF | 246,960 | 23,188 | C14 board/linker checks pass |
| C14 Pure Production, AURA OFF | 210,888 | 17,548 | C14 board/linker checks pass |

Pure/EVA **matched measurement references** turn four optional menus OFF. Pure's actual GUI defaults retain them and use **222,296 Flash / 18,752 static RAM bytes** with AURA ON. C13 SD defaults `dwin_custom_extrude`, `dwin_dimm_menu`, `dwin_zhome_menu` and `extra_preheat_labels` to OFF; all remain selectable. Other variants retain their own defaults.

SD Diagnostic+AURA is **876 Flash bytes over budget**. Use the [recorded selections and configuration recipes](docs/memory-footprint/RECOMMENDED_WORKFLOW_CONFIGURATIONS.md) to compare complete builds. Costs overlap, so adding individual feature rows does not reliably predict a combination's final size. Explicit selections are never silently removed to make a build fit.

## Advanced configuration and G-code

<a id="enabling-and-disabling-features-by-hand"></a>

Features are ordinary Marlin defines in `Configuration.h` and `Configuration_adv.h`. Comment/uncomment options such as `AURA` or `BED_LEVEL_VISUALIZER`, then derive/check the active hardware profile. Source definitions, preset defaults and explicit workflow choices are separate layers; dependency and sanity checks apply to the effective configuration.

### Motion, shaping and pressure advance

<a id="input-shaping-with-ft_motion-m493"></a>
<a id="linear-advance-legacy-vs-ft_motion"></a>

| Path | Controls | Role |
| --- | --- | --- |
| Conventional Linear Advance | `LIN_ADVANCE`, `M900 K…` | Standard-motion stepper advance |
| Conventional FT Motion | `FT_MOTION`, `M493`, `M900 K…` | Upstream fixed-time trajectory, shapers and built-in advance |
| AURA | `AURA`, `M900 K…`, `M9002` | FT trajectory with AURA PA/smoothing and dedicated E execution; excludes legacy `LIN_ADVANCE` |

**Hybrid** means both FT Motion and conventional motion infrastructure remain compiled. It is not another AURA algorithm or selectable AURA mode, and is unrelated to combined SD/host printing. With Standard Motion selected, AURA's FT pressure compensation is inactive while its conventional E executor remains available.

The LCD **Input Shaping** menu configures legacy `M593` X/Y shapers. To use it, disable FT Motion and AURA, enable `DWIN_INPUT_SHAPING_MENU` and retain the required legacy axes. Its live frequency/damping settings share M593 and EEPROM persistence. FT shaping is configured with M493.

| Command | Effect / persistence |
| --- | --- |
| `M493` | Report FT Motion and shaper configuration |
| `M493 S1` / `M493 S0` | Enable FT Motion / select conventional motion |
| `M493 X C<mode> A<Hz>` / `M493 Y C<mode> A<Hz>` | Set FT shaper type and frequency |
| `M493 X Y I<zeta> Q<vtol>` | Set damping/vibration tolerance where supported |
| `M493 P0` / `M493 P1` | Disable/enable conventional FT advance without replacing K |
| `M900 K<value>` | Set pressure-advance K; M500 saves supported settings |
| `M9002` | Lightweight AURA status when compiled in |
| `M9002 S1 T<seconds>` | Set the AURA triangular window, 0.002–0.080 s; **not saved by M500** |
| `M593` | Report/set legacy standard-motion input shaping |

FT shapers: `0` None, `1` ZV, `2` ZVD, `3` ZVDD, `4` ZVDDD, `5` EI, `6` 2HEI, `7` 3HEI, `8` MZV. For example:

```gcode
M493 Y C7 A42
M493 X C1 A37
M500
```

These frequencies are starting values, not measurements for every printer. Start PA at K=0 and calibrate for the actual filament, hotend and print conditions. Keep the printer's measured E-steps; a reference machine's K or E calibration is not a universal default. `M900 K0` bypasses AURA's triangular compensation while retaining its E executor.

### Resonance and Pinput

<a id="resonance-tests-with-pinput_shaping-m495--m496"></a>

`RESONANCE_TEST` enables native M495/M496 sweeps. `PINPUT_RESONANCE_EVENTS` adds host correlation for [Pinput_Shaping](https://github.com/navaismo/Octoprint-Pinput_Shaping) on supported variants; it requires native sweeps, FT Motion and `EMERGENCY_PARSER`. Both calibration options start OFF in Production, and Development does not enable them automatically. Normal FT shaping needs neither tool. [Protocol and command details](docs/advanced-reference.md#resonance-host-protocol).

<a id="lcd-calibration-presets-and-recovery"></a>

### LCD calibration and recovery

Automatic Z Offset offers Delta and X patterns with shared probing infrastructure. Failed measurements return through the LCD's failure handling rather than accepting an invalid result. The optional **Leveling → Bed Level Map** displays the filled mesh, min/max/range/standard deviation, an assessment and QR help without moving the printer. Six-by-six measured points form five-by-five surface cells. [Assessment thresholds and drawing controls](docs/advanced-reference.md#bed-level-map).

`PREHEAT_ALERT` sounds three short beeps when an LCD preheat reaches its selected nozzle/bed targets. Preset editing does not arm heating or the alert. Cooldown, target changes and print start cancel it; material presets remain independent.

`DWIN_PRINT_DONE_SOUND` adds a completion-sound switch under **Prepare → Display Settings**. The runtime switch starts OFF, M500 saves it and M502 resets it. Completion audio precedes the final Completed redraw to avoid interleaving them. The feature's compiled default is OFF for standalone SD and ON for host variants.

Power-loss recovery and its LCD menu are **unavailable in this host-only build**, which excludes SD job printing. There is no PLR workflow checkbox or recovery menu here. The [SD recovery reference](docs/power-loss-recovery.md) describes the separate SD-capable variants.

### OctoPrint and thumbnail protocols

This branch uses **M9001 v2** and requires a v2-capable LCD_E3V3SE plugin. Printer-side SD thumbnails and PLR are excluded. The table below compares the project's separate protocols.

<a id="host-octoprint-integration"></a>
<a id="m9001-v2-architecture"></a>

The [LCD plugin](https://github.com/navaismo/Octoprint-LCD_E3V3SE) uses OctoPrint's normal command queue and MeatPack path. MeatPack reduces serial traffic when the host sends packed G-code. Native prompts and M876 handle pause/M600 confirmations; an LCD pause of a streamed print requests the host action rather than SD M25.

| Integration | Image processing / transport | Firmware |
| --- | --- | --- |
| SD thumbnails | Printer parses supported embedded thumbnails and metadata | SD-capable variants |
| M9001 v1 | Host sends RGB565 rows with START/C/END | Combined SD/host |
| M9001 v2 | Host fits 96×96 images and batches validated drawing operations | Pure/EVA |

Print cards retain native Tune/Pause/Stop controls. M73 supplies current-layer information; the v2 M9000 interface supplies total layers, layer height and fixed total ETA, while elapsed time comes from Marlin. Missing data use placeholders. Returning from Tune restores fields without retransferring the thumbnail. M117 temporarily shows messages in the blue header for ten seconds, then restores the normal title.

<a id="lcd-screens"></a>

<p align="center"><img src="docs/assets/lcd-eva01/progress-cube.png" width="92" alt="Native progress cube artwork"></p>

TFT artwork is installed separately from printer firmware. [Thumbnail protocols, native layout and rendering details](docs/advanced-reference.md#thumbnail-protocols) cover packet formats and metadata fields.

### EEPROM and thermal safety

<a id="bed-minimum-temperature-safety-override"></a>

Matching C13 configurations retain the V93 EEPROM layout and separate wizard/PLR regions. Optional features can affect the layout, so check compatibility when changing a build's feature set. M500/M501/M502 operate on compiled-in settings. Firmware compilation timestamps and Version.h distribution metadata have different roles; branch-specific firmware names remain authoritative.

`E3V3SE_IGNORE_BED_MINTEMP` is OFF by default. Enabling it bypasses only the bed minimum-temperature shutdown; MAXTEMP, runaway and heating-failed protection remain active. Its negative Flash cost is not a memory-saving recommendation. Check faulty sensors/wiring rather than treating an override as a repair.

## Repository architecture and upstream integration

<a id="why-this-architecture"></a>
<a id="project-structure"></a>
<a id="configuration-profiles"></a>
<a id="how-the-pieces-fit-together"></a>

Upstream owns the motion, thermal, G-code and HAL foundations. Printer-specific code lives in `Marlin/src/e3v3se/` and `Marlin/src/lcd/dwin/creality/`, with source filters and feature guards controlling inclusion. Configuration profiles derive the machine headers from upstream configuration plus reviewed overrides and residual patches.

```mermaid
flowchart TB
    U["Upstream Marlin / HAL / pristine configuration"] --> A["Profile apply / derive"]
    P["Machine overrides + residual patches"] --> A
    A --> C["Configuration headers"]
    U --> B["PlatformIO build"]
    C --> B
    F["E3V3SE and DWIN features"] --> B
    G["Boundary, configuration and build checks"] -. review .-> B
```

| Location | Responsibility |
| --- | --- |
| `Marlin/src/e3v3se/` | Printer-specific calibration, SD/host integration and optional AURA modules |
| `Marlin/src/lcd/dwin/creality/` | Native LCD controls and rendering |
| `buildroot/share/e3v3se/profiles/` | Hardware overrides and residual configuration patches |
| `config_profile.py` | Apply, derive, check and review stale profile options |
| `build_profiles.json`, `build_config.py`, `build_workflow.py` | Preset resolution and workflow generation |
| `check_profile.py`, `baseline.json` | Reviewed source/configuration/build boundaries |

The active profile here is `c13_pure_octoprint`; source availability depends on the variant. The [upstream integration report](docs/upstream-integration-2026-11.md) and [fork working rules](AGENTS.E3V3SE.md) explain the ownership boundaries.

<a id="merging-upstream"></a>

When updating upstream, review changed interfaces and preserve the fork hooks. Apply the hardware profile to the appropriate upstream configuration, adapt failed residual patches and review stale overrides. Validate affected variants before release; taking old fork code wholesale can undo an upstream fix. [Detailed configuration and merge procedures](docs/advanced-reference.md#profile-and-upstream-maintenance).

## Building and customization

<a id="building"></a>
<a id="building-and-guardrails"></a>
<a id="guardrails"></a>

Use PlatformIO Core 6.2 or newer with the repository's pinned STM32 environment and dependencies:

```sh
pio run -e STM32F103RET6_creality
```

Direct PlatformIO builds use the checked-out source configuration. For preset resolution before compiling:

```sh
python3 buildroot/share/e3v3se/build_firmware.py --profile Production
# Other presets: --profile Diagnostic or --profile Development
python3 buildroot/share/e3v3se/build_firmware.py --profile Production AURA=true
```

After intentional configuration edits:

```sh
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint derive
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint check
```

The `.github/scripts/apply_marlin_options.py NAME=true|false` interface is also supported. The request and final compiler-derived manifest distinguish requested features from their effective dependency-resolved configuration. The product build hook applies the memory gate to direct builds as well.

### GitHub Actions

<a id="building-with-github-actions"></a>

Open **Actions → Build E3V3SE Firmware → Run workflow**. Select the distribution branch, leave the environment at `STM32F103RET6_creality`, choose a build preset and select optional features. Production is the everyday starting point. AURA is selectable here and starts OFF. [See this branch's complete option/default list](docs/workflow-options.md).

Eligible runs package BIN/ELF/MAP, a manifest and checksums; artifact retention is normally seven days. Rejected combinations retain reports without an eligible firmware payload. There is no Leveling Debug checkbox or memory-budget override. Check both the configuration and memory summary before installation.

The boundary/config/build guardrails compare with HEAD; update a baseline only after review. [Developer checks and native test entry points](docs/advanced-reference.md#developer-checks) provide the detailed commands.

## Validation and known limitations

The AURA evidence below concerns the supported C13 paths.

AURA has undergone automated regression tests, ARM compilation, extrusion replay comparisons and physical C13 printer testing. LCD tests cover menu navigation and coexistence, independent preheat presets, status-message ownership, completion, SD/host lifecycle and pause/M600/purge handling. EEPROM and linked-memory checks complement those tests.

The maintainer also reports **more than seven hours of complex PETG EVA-02 printing with AURA and PA enabled**, using **K=0.080–0.096**, without reported extrusion or motion failures. This is practical printing experience, not an instrumented hardware measurement; the K values are specific to that setup.

| Limitation | Current status |
| --- | --- |
| SD+AURA with completion sound | Fits the measured budget; that exact combination lacks dedicated physical validation |
| SD+AURA with PLR | Exceeds the current Flash budget |
| C13 combined SD/host | Memory constrained; AURA unsupported; the recorded default non-AURA combination also exceeds the C13 budgets |
| C14 AURA | Under investigation; standard C14 compilation does not establish physical AURA validation |
| Pause/resume positional shift | Remains outside the current AURA scope |
| Driver investigations | UART/semiconductor research is separate; not every driver-mode or extrusion issue is resolved |

Native simulation, replay, linked memory and physical printer tests establish different things. In particular, software counters and conceptual diagrams are not electrical measurements. Use the exact board/configuration and calibration appropriate to the printer.

## Documentation and community

<a id="further-documentation"></a>

- [User guide — English, Español, Русский](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/): firmware selection, installation, calibration and everyday printing.
- [Project Wiki](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki): extended procedures and technical references.
- [Build profile reference](buildroot/share/e3v3se/BUILD_PROFILES.txt), [active profile](buildroot/share/e3v3se/active_profile) and [measured feature costs](docs/memory-footprint/FEATURE_COST_MATRIX.md).
- [Advanced command/protocol reference](docs/advanced-reference.md), [power-loss recovery](docs/power-loss-recovery.md) and [calibration controls](#lcd-calibration-and-recovery).
- [LCD_E3V3SE](https://github.com/navaismo/Octoprint-LCD_E3V3SE) and [Pinput_Shaping](https://github.com/navaismo/Octoprint-Pinput_Shaping) plugins.
- [Issues and support](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/issues): include board revision, exact firmware name/commit, configuration and relevant serial output.
- [Marlin documentation](https://marlinfw.org/docs/basics/introduction.html) and [upstream G-code reference](https://marlinfw.org/meta/gcode/).

## Credits, license and upstream attribution

Kraplax and Navaismo maintain this project with community contributions, issue reports and printer tests. Thanks to the Marlin developers, the Ender-3 V3 SE community and everyone sharing fixes and measurements. Creality's printer references, [eduard-sukharev's TJC reverse engineering](https://github.com/eduard-sukharev/TJC-firmware-reverse-engineering) and the OctoPrint community have all helped shape the fork.

AURA originated in Project R89. Its smoothing work draws on established extrusion research, including Kevin O'Connor's GPLv3 Klipper work, with attribution retained in the source. Marlin supplies the trajectory and Input Shaping foundations. The original AURA branding and LCD artwork retain their [credits](docs/assets/README.md).

Marlin and this fork use the [GNU GPL v3](LICENSE). [Upstream Marlin](https://github.com/MarlinFirmware/Marlin) remains the foundation; its original README, branding, badges and acknowledgements follow unchanged.

<a id="marlin-3d-printer-firmware"></a>

<hr>

<p align="center"><img src="buildroot/share/pixmaps/logo/marlin-outrun-nf-500.png" height="250" alt="MarlinFirmware's logo" /></p>

<h1 align="center">Marlin 3D Printer Firmware</h1>

<p align="center">
    <a href="/LICENSE"><img alt="GPL-V3.0 License" src="https://img.shields.io/github/license/marlinfirmware/marlin.svg"></a>
    <a href="//github.com/MarlinFirmware/Marlin/graphs/contributors"><img alt="Contributors" src="https://img.shields.io/github/contributors/marlinfirmware/marlin.svg"></a>
    <a href="//github.com/MarlinFirmware/Marlin/releases"><img alt="Last Release Date" src="https://img.shields.io/github/release-date/MarlinFirmware/Marlin"></a>
    <a href="//github.com/MarlinFirmware/Marlin/actions/workflows/ci-build-tests.yml"><img alt="CI Status" src="https://github.com/MarlinFirmware/Marlin/actions/workflows/ci-build-tests.yml/badge.svg"></a>
    <a href="//github.com/sponsors/thinkyhead"><img alt="GitHub Sponsors" src="https://img.shields.io/github/sponsors/thinkyhead?color=db61a2"></a>
    <br />
    <a href="//bsky.app/profile/marlinfw.org"><img alt="Follow marlinfw.org on Bluesky" src="https://img.shields.io/badge/Follow%20@marlinfw.org-0085ff?logo=bluesky&logoColor=white"></a>
    <a href="//fosstodon.org/@marlinfirmware"><img alt="Follow MarlinFirmware on Mastodon" src="https://img.shields.io/mastodon/follow/109450200866020466?domain=https%3A%2F%2Ffosstodon.org&logoColor=%2300B&style=social"></a>
</p>

### 🌍 Translations

<table>
<tr>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=an">Aragonés</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=bg">Български</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=ca">Català</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=cs">Čeština</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=da">Dansk</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=de">Deutsch</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=el">Ελληνικά</a></td>
</tr>
<tr>
  <td><a href="//github.com/MarlinFirmware/Marlin">English</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=es">Español</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=eu">Euskara</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=fi">Suomi</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=fr">Français</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=gl">Galego</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=hr">Hrvatski</a></td>
</tr>
<tr>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=hu">Magyar</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=it">Italiano</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=ja">にほんご</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=ko">한국어</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=nl">Nederlands</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=pl">Polski</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=pt">Português</a></td>
</tr>
<tr>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=pt-BR">Português (Brasil)</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=ro">Română</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=ru">Русский</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=sk">Slovenčina</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=sv">Svenska</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=tr">Türkçe</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=uk">Українська</a></td>
</tr>
<tr>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=vi">Tiếng Việt</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=zh-CN">简体中文</a></td>
  <td><a href="//translate.google.com/translate?u=github.com/MarlinFirmware/Marlin&sl=auto&tl=zh-TW">繁體中文</a></td>
  <td></td>
  <td></td>
  <td></td>
  <td></td>
</tr>
</table>

Official documentation can be found at the [Marlin Home Page](//marlinfw.org/).

Please test this firmware and let us know if it misbehaves in any way. Volunteers are standing by!

---

## Marlin 2.1 Bugfix Branch

**Not for production use. Use with caution!**

Marlin 2.1 supports both 32-bit ARM and 8-bit AVR boards while adding support for up to 9 coordinated axes and to up to 8 extruders.

This branch is for patches to the latest 2.1.x release version. Periodically this branch will form the basis for the next minor 2.1.x release.

Download earlier versions of Marlin on the [Releases page](//github.com/MarlinFirmware/Marlin/releases).

## Example Configurations

Before you can build Marlin for your machine you'll need a configuration for your specific hardware. Upon request, your vendor will be happy to provide you with the complete source code and configurations for your machine, but you'll need to get updated configuration files if you want to install a newer version of Marlin. Fortunately, Marlin users have contributed hundreds of tested configurations to get you started. Visit the [MarlinFirmware/Configurations](//github.com/MarlinFirmware/Configurations) repository to find the right configuration for your hardware. Make sure to select a compatible branch! [The Marlin Download Page](//marlinfw.org/meta/download/) matches compatible software and configuration packages.

## Building Marlin 2.1

To build and upload Marlin you will use one of these tools:

- The free [Visual Studio Code](//code.visualstudio.com/download) using the [Auto Build Marlin](//marlinfw.org/docs/basics/auto_build_marlin.html) extension.
- Marlin is optimized to build with the [PlatformIO IDE](//platformio.org/) extension for Visual Studio Code.
- You can also use VSCode with devcontainer : See [Installing Marlin (VSCode devcontainer)](https://marlinfw.org/docs/basics/install_devcontainer_vscode.html).
- You can still build Marlin with [Arduino IDE](//www.arduino.cc/en/main/software) : See [Building Marlin with Arduino](//marlinfw.org/docs/basics/install_arduino.html). We hope to improve the Arduino build experience, but at this time, PlatformIO is the preferred choice.

## 32-bit ARM boards

Marlin is compatible with a plethora of 32-bit ARM boards, which offer ample computational power and memory and allows Marlin to deliver state-of-the-art performance and features we like to see in modern 3d printers. Some of the newer features in Marlin will require use of a 32-bit ARM board.

## 8-Bit AVR Boards

Marlin originates from the era of Arduino based 8-bit boards, and we aim to support 8-bit AVR boards in perpetuity. Both 32-bit and 8-bit boards are covered by a single code base that can apply to all machines. Our goal is to support casual hobbyists, tinkerers, and owners of older machines and boards, striving to allow them to benefit from the community's innovations just as much as those with fancier machines and newer boards. In addition, these venerable AVR-based machines are often the best for testing and feedback!

## Hardware Abstraction Layer (HAL)

Marlin's Hardware Abstraction Layer provides a common API for all the platforms it targets. This allows Marlin code to address the details of motion and user interface tasks at the lowest and highest levels with no system overhead, tying all events directly to the hardware clock.

Every new HAL opens up a world of hardware. Marlin currently has HALs for more than a dozen platforms. While AVR and STM32 are the most well known and popular ones, others like ESP32 and LPC1768 support a variety of less common boards. At this time, an HAL for RP2040 is available in beta; we would like to add one for the Duet3D family of boards. A HAL that wraps an RTOS is an interesting concept that could be explored.

Did you know that Marlin includes a Simulator that can run on Windows, macOS, and Linux? Join the Discord to help move these sub-projects forward!

### Supported Platforms

| Platform | MCU | Example Boards |
| --- | --- | --- |
| [Arduino AVR](//www.arduino.cc/) | ATmega | RAMPS, Melzi, RAMBo |
| [Teensy++ 2.0](//www.microchip.com/en-us/product/AT90USB1286) | AT90USB1286 | Printrboard |
| [Arduino Due](//www.arduino.cc/en/Guide/ArduinoDue) | SAM3X8E | RAMPS-FD, RADDS, RAMPS4DUE |
| [ESP32](//github.com/espressif/arduino-esp32) | ESP32 | FYSETC E4, E4d@BOX, MRR |
| [GD32](//www.gigadevice.com/) | GD32 ARM Cortex-M4 | Creality MFL GD32 V4.2.2 |
| [HC32](//www.huazhoucn.com/) | HC32 | Ender-2 Pro, Voxelab Aquila |
| [LPC1768](//www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/general-purpose-mcus/lpc1700-cortex-m3/512-kb-flash-64-kb-sram-ethernet-usb-lqfp100-package:LPC1768FBD100) | ARM® Cortex-M3 | MKS SBASE, Re-ARM, Selena Compact |
| [LPC1769](//www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/general-purpose-mcus/lpc1700-cortex-m3/512-kb-flash-64-kb-sram-ethernet-usb-lqfp100-package:LPC1769FBD100) | ARM® Cortex-M3 | Smoothieboard, Azteeg X5 mini, TH3D EZBoard |
| [Pico RP2040](//www.raspberrypi.com/documentation/microcontrollers/pico-series.html) | Dual Cortex M0+ | BigTreeTech SKR Pico |
| [STM32F103](//www.st.com/en/microcontrollers-microprocessors/stm32f103.html) | ARM® Cortex-M3 | Malyan M200, GTM32 Pro, MKS Robin, BTT SKR Mini |
| [STM32F401](//www.st.com/en/microcontrollers-microprocessors/stm32f401.html) | ARM® Cortex-M4 | ARMED, Rumba32, SKR Pro, Lerdge, FYSETC S6, Artillery Ruby |
| [STM32F7x6](//www.st.com/en/microcontrollers-microprocessors/stm32f7x6.html) | ARM® Cortex-M7 | The Borg, RemRam V1 |
| [STM32G0B1RET6](//www.st.com/en/microcontrollers-microprocessors/stm32g0x1.html) | ARM® Cortex-M0+ | BigTreeTech SKR mini E3 V3.0 |
| [STM32H743xIT6](//www.st.com/en/microcontrollers-microprocessors/stm32h743-753.html) | ARM® Cortex-M7 | BigTreeTech SKR V3.0, SKR EZ V3.0, SKR SE BX V2.0/V3.0 |
| [SAMD21P20A](//www.adafruit.com/product/4064) | ARM® Cortex-M0+ | Adafruit Grand Central M4 |
| [SAMD51P20A](//www.adafruit.com/product/4064) | ARM® Cortex-M4 | Adafruit Grand Central M4 |
| [Teensy 3.2/3.1](//www.pjrc.com/teensy/teensy31.html) | MK20DX256VLH7 ARM® Cortex-M4 |
| [Teensy 3.5](//www.pjrc.com/store/teensy35.html) | MK64FX512-VMD12 ARM® Cortex-M4 |
| [Teensy 3.6](//www.pjrc.com/store/teensy36.html) | MK66FX1MB-VMD18 ARM® Cortex-M4 |
| [Teensy 4.0](//www.pjrc.com/store/teensy40.html) | MIMXRT1062-DVL6B ARM® Cortex-M7 |
| [Teensy 4.1](//www.pjrc.com/store/teensy41.html) | MIMXRT1062-DVJ6B ARM® Cortex-M7 |
| Linux Native | x86 / ARM / RISC-V | Raspberry Pi GPIO |
| Simulator | Windows, macOS, Linux | Desktop OS |
| [All supported boards](//marlinfw.org/docs/hardware/boards.html#boards-list) | All platforms | All boards |

## Marlin Discord

The [Marlin Firmware Discord](//discord.gg/marlin-firmware-461605380783472640) is a great place to discuss issues with Marlin users and developers, get interactive help with troubleshooting, and build on your best ideas to improve to Marlin in tandem with the most active members of the development team.

<p align="center">
  <a target="_blank" href="https://discord.gg/marlin-firmware-461605380783472640">
    <img src="https://dcbadge.limes.pink/api/server/https://discord.gg/marlin-firmware-461605380783472640">
  </a>
</p>

## Other Marlin Support

The Issue Queue is reserved for Bug Reports and Feature Requests. Please use the following resources for help with configuration and troubleshooting:

- [Marlin Documentation](//marlinfw.org) - Official Marlin documentation
- ["Marlin Firmware"](//www.facebook.com/groups/1049718498464482/) Facebook Group
- [Marlin Forum](//forums.reprap.org/list.php?415) at RepRap.org
- ["Marlin Firmware for 3D Printers"](//www.facebook.com/groups/3Dtechtalk/) Facebook Group
- [Marlin Configuration](//www.youtube.com/results?search_query=marlin+configuration) playlist on YouTube

## Contributing Patches

Contribute your patches to Marlin by submitting a Pull Request to the ([bugfix-2.1.x](//github.com/MarlinFirmware/Marlin/tree/bugfix-2.1.x)) branch.

- We use the `bugfix-2.1.x` branch to fix bugs and integrate new features into the latest firmware. Use with caution!
- We maintain `lts-x.x.x` branches, mainly for vendors, so that older versions of Marlin can be patched as-needed to stay functional and fix bugs.
- Follow the [Coding Standards](//marlinfw.org/docs/development/coding_standards.html) to gain points with the maintainers.
- Please submit Feature Requests and Bug Reports to the [Issue Queue](//github.com/MarlinFirmware/Marlin/issues/new/choose). See above for user support.
- Whenever you add new features, be sure to add one or more build tests to `buildroot/tests`. Any tests added to a PR will be run within that PR on GitHub servers as soon as they are pushed. To minimize iteration be sure to run your new tests locally, if possible.
  - Local build tests:
    - All: `make tests-config-all-local`
    - Single: `make tests-config-single-local TEST_TARGET=...`
  - Local build tests in Docker:
    - All: `make tests-config-all-local-docker`
    - Single: `make tests-config-all-local-docker TEST_TARGET=...`
  - To run all unit test suites:
    - Using PIO: `platformio run -t test-marlin`
    - Using Make: `make unit-test-all-local`
    - Using Docker + make: `make unit-test-all-local-docker`
  - To run a single unit test suite:
    - Using PIO: `platformio run -t marlin_<test-suite-name>`
    - Using make: `make unit-test-single-local TEST_TARGET=<test-suite-name>`
    - Using Docker + make: `make unit-test-single-local-docker TEST_TARGET=<test-suite-name>`
- If your feature can be unit tested, add one or more unit tests. For more information see our documentation on [Unit Tests](test).

## Contributors

Marlin is constantly improving thanks to a huge number of contributors from all over the world bringing their specialties and talents. Huge thanks are due to [all the contributors](//github.com/MarlinFirmware/Marlin/graphs/contributors) who regularly patch up bugs, help direct traffic, and basically keep Marlin from falling apart. Marlin's continued existence would not be possible without them.

Marlin Firmware original logo design by Ahmet Cem TURAN [@ahmetcemturan](//github.com/ahmetcemturan).

## Project Leadership

| Name | Role | Link | Donate |
| --- | --- | --- | --- |
| 🇺🇸 Scott Lahteine | Project Lead | [[@thinkyhead](//github.com/thinkyhead)] | [❤️ Donate](//marlinfw.org/docs/development/contributing.html#donate) |
| 🇳🇿 Peter Ellens | Admin | [[@ellensp](//github.com/ellensp)] | [❤️ Donate](//ko-fi.com/ellensp) |
| 🇬🇧 Chris Pepper | Admin | [[@p3p](//github.com/p3p)] |
| 🇺🇸 Keith Bennett | Admin | [[@thisiskeithb](//github.com/thisiskeithb)] | [❤️ Donate](//github.com/sponsors/thisiskeithb) |
| 🇺🇸 Roxanne Neufeld | Admin | [[@Roxy-3D](//github.com/Roxy-3D)] |
| 🇺🇸 Jason Smith | Admin | [[@sjasonsmith](//github.com/sjasonsmith)] |
| 🇧🇷 Victor Oliveira | Admin | [[@rhapsodyv](//github.com/rhapsodyv)] |
| 🇺🇸 Bob Kuhn | Admin | [[@Bob-the-Kuhn](//github.com/Bob-the-Kuhn)] |
| 🇳🇱 Erik van der Zalm | Founder | [[@ErikZalm](//github.com/ErikZalm)] |

## Star History

<a id="starchart" href="//star-history.com/#MarlinFirmware/Marlin&Date">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/svg?repos=MarlinFirmware/Marlin&type=Date&theme=dark" />
    <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/svg?repos=MarlinFirmware/Marlin&type=Date" />
    <img alt="Star History Chart" src="https://api.star-history.com/svg?repos=MarlinFirmware/Marlin&type=Date" />
  </picture>
</a>

## License

Marlin is published under the [GPL license](/LICENSE) because we believe in open development. The GPL comes with both rights and obligations. Whether you use Marlin firmware as the driver for your open or closed-source product, you must keep Marlin open, and you must provide your compatible Marlin source code to end users upon request. The most straightforward way to comply with the Marlin license is to make a fork of Marlin on GitHub, perform your modifications, and direct users to your modified fork.
