# Marlin for the Creality Ender-3 V3 SE — EVA-01 Pure OctoPrint (C13)

<!-- marlin-installation-guide -->
> [!TIP]
> **Looking for firmware, installation instructions or help setting up your Ender-3 V3 SE?**
>
> Visit the project's user guide for firmware selection, installation, calibration and everyday printing.
>
> [**Open the user guide →**](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/) · English · Español · Русский
<!-- /marlin-installation-guide -->

An upstream-first Marlin 2.1.x bugfix fork for the **Creality Ender-3 V3 SE**, maintained with community reports, printer tests and contributions. Marlin supplies the motion, thermal, G-code and safety foundations; this fork adapts the printer's display, calibration and host integration, and adds the optional AURA extrusion path.

This README is the technical reference for advanced users and contributors who want to understand, customize or build the firmware. The [user guide](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/) covers installation and everyday operation; the [Wiki](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki) holds extended procedures and supporting references.

**This candidate:** `c13_octorpint_cleanu_eva01` · C13 (GD32F303 / STM32F103RE-class compilation target) · `STM32F103RET6_creality` · configuration profile `c13_pure_octoprint`.

Host-only printing with native menus and M9001 v2. Printer-side SD printing/PLR are excluded; bootloader SD updates remain available. AURA is an optional initial C13 target here.

The AURA and build-profile information below describes the accepted local integration candidates. These documentation commits do not promote them to the public production branches or publish a release. Existing downloads and release-preparation artifacts are distinguished below.

## Contents

- [Firmware highlights](#firmware-highlights)
- [Supported hardware and branches](#supported-hardware-and-branches)
- [Introducing AURA](#introducing-aura)
- [Build profiles and firmware distribution](#build-profiles-and-firmware-distribution)
- [Optional features and measured memory footprint](#optional-features-and-measured-memory-footprint)
- [Memory recommendations and configuration trade-offs](#memory-recommendations-and-configuration-trade-offs)
- [Advanced configuration and G-code](#advanced-configuration-and-g-code)
- [Repository architecture and upstream integration](#repository-architecture-and-upstream-integration)
- [Building and guardrails](#building-and-guardrails)
- [Validation and known limitations](#validation-and-known-limitations)
- [Documentation and community](#documentation-and-community)
- [Credits, license and upstream attribution](#credits-license-and-upstream-attribution)
- [Original upstream README](#marlin-3d-printer-firmware)

## Firmware highlights

- Native encoder menus, Tune controls, print progress, pause/M600 prompts and configurable preheat presets on the Creality DWIN/TJC display.
- Automatic Z-offset using the load-cell/CRTouch path, with failure handling and return navigation; optional filled Bed Level Map with statistics, assessment and QR help.
- SD thumbnails and metadata on SD-capable variants; host-side thumbnail processing and native print controls on Pure OctoPrint variants.
- Upstream FT Motion and Input Shaping, conventional motion support, pressure compensation, optional native resonance sweeps and Pinput host events.
- Optional enhanced SD power-loss recovery with an advanced LCD menu. Host-streamed jobs are outside its recovery scope.
- Optional **AURA** on the three initial C13 targets, with its own extrusion execution, pressure advance and smoothing path.

Features and defaults depend on the branch and selected build profile. A capability in this overview is not a claim that every feature is enabled together or physically validated on every board.

## Supported hardware and branches

<a id="branches"></a>

The remote default is **`c13_sd`**. The seven distribution branches are:

| Branch | Board / target | Print source | LCD / host protocol | AURA in accepted integration |
| --- | --- | --- | --- | --- |
| `c13_pure_octoprint` | C13, STM32F103RE-class build target | Host only | Standard theme, M9001 v2 | Optional; initial target |
| `c13_octorpint_cleanu_eva01` | C13, STM32F103RE-class build target | Host only | EVA-01 cosmetic variant, M9001 v2 | Optional; initial target |
| `c13_sd` | C13, STM32F103RE-class build target | Standalone SD | Native SD thumbnail/metadata renderer | Optional; initial target |
| `c13_octoprint` | C13, STM32F103RE-class build target | SD + host | Legacy M9001 v1 integration | Unsupported; memory constrained |
| `c14_sd` | C14, STM32F401RE target | Standalone SD | Native SD thumbnail/metadata renderer | Under investigation; not available |
| `c14_octoprint` | C14, STM32F401RE target | SD + host | Legacy M9001 v1 integration | Under investigation; not available |
| `c14_pure_octoprint` | C14, STM32F401RE target | Host only | M9001 v2 | Under investigation; not available |

C13 is built with `BOARD_CREALITY_V3_GD303`; the photographed C13 sample has a GD32F303RET6. That physical identification does not establish every production lot's components. C14 uses its own board/pin map and STM32F401RE environment. Select the board revision before choosing a build.

**Host-only excludes printer-side SD job printing, not SD bootloader firmware installation.** Standalone SD variants retain ordinary serial G-code control but do not provide the combined OctoPrint LCD integration. EVA-01 changes appearance and firmware identity, not the AURA algorithm or motion settings.

The maintained [LCD_E3V3SE plugin `main`](https://github.com/navaismo/Octoprint-LCD_E3V3SE/tree/main) documents unified M9001 v1/v2 detection. Pure/EVA require a v2-capable sender; combined branches use v1 START/C/END. An old v1-only plugin cannot render a Pure v2 card. Earlier validation reports refer to `main_cleanup`; those historical references do not mean it is the only current plugin choice. Match firmware, protocol and TFT resources. See [host integration](#octoprint-and-thumbnail-protocols) and the [plugin's protocol compatibility guide](https://github.com/navaismo/Octoprint-LCD_E3V3SE/blob/main/docs/unified-protocols.md).

`Bed_Scale_test`, `c13_tmc_debug` and `fix/53-one-click-print-start-wrong-file` are research/fix branches, not additional standard firmware choices. The old `legacy/*` branches were removed and are not part of the maintained distribution. Historical reports may still use their old names; the Phase 3 dataset's internal `legacy` identifier means today's **`c13_octoprint` combined variant**, not a deleted branch.

Seven source variants do not mean seven released or physically validated AURA binaries. Standard C14 support is separate from an AURA port. The project does not currently have a confirmed, dedicated C14 STM32F401 board for physical AURA validation, and no C14 AURA release date is promised.

## Introducing AURA

AURA grew out of the extrusion reliability investigation: reliable UART reads alone did not explain the printing failures, so the work examined extrusion trajectories, pressure compensation and actual STEP consumption. The accepted implementation adds a dedicated extruder execution path alongside Marlin's existing motion infrastructure.

With AURA enabled, Marlin **Fixed-Time Motion** still generates the motion trajectory and supplies the X/Y shaping framework. AURA applies its centered triangular pressure-advance/smoothing path to extrusion and hands E pulses to its dedicated executor. It does not replace the whole planner, homing system, temperature manager or safety mechanisms. Input Shaping and Pressure Advance are established upstream capabilities; AURA changes their extrusion integration, not their origin.

**Hybrid** means that both FT Motion and conventional motion infrastructure remain compiled. It is not a second extrusion algorithm or a user-selectable AURA mode. Normal printing uses the supported FT/AURA path; conventional paths remain available for the operations that need them.

PA is available during normal printing, and the supported filament-change, purge and resume paths preserve the configured extrusion behavior. This does not mean every E-only purge or retraction receives a pressure lead: AURA's printing lead is conditioned on forward extrusion with XY motion. Supported pause/M600 operation and restoration are covered by the accepted regression evidence.

`AURA` is **commented out by default** in `Configuration_adv.h`. Select it explicitly in a supported workflow or local build. `AURA_DIAGNOSTICS` is separate; lightweight `M9002` status remains available without extended instrumentation. Initial support is limited to C13 Pure, EVA-01 and standalone SD. The current C13 adapter requires XYZ UART and selects the standalone E driver/pulse policy; it is not a general-purpose adapter for other boards.

Calibration still matters. AURA neither calibrates the printer automatically nor guarantees a particular surface finish. `M900 K…` sets pressure advance; `M9002` reports AURA status and its smoothing window. See the [G-code reference](#motion-shaping-and-pressure-advance) for the persistence distinction. The accepted source's `AURA_E_STEPS_PER_MM` is a validation-machine initial default (433.57), not a universal calibration: check the loaded `M92 E` and retain the printer's measured calibration.

The detailed architecture, research methodology and execution analysis belong in the dedicated AURA article planned for **Phase 5**. A user-facing AURA guide is planned for GitHub Pages in Phase 4C; it is not advertised as published here.

## Build profiles and firmware distribution

Hardware configuration profiles and build presets serve different purposes. The active machine profile is `c13_pure_octoprint`; the presets below choose diagnostics and calibration tools without changing the printer model.

| Preset | Intended use | Default policy |
| --- | --- | --- |
| **Production** | Everyday printing; recommended starting point | AURA opt-in; extended development diagnostics and resonance/Pinput calibration off; selected configuration must pass the applicable memory gate |
| **Diagnostic** | Troubleshooting and collecting additional information | Applicable AURA counters and driver debugging; added size may not fit every feature combination |
| **Development** | Explicit advanced calibration/development selections | Starts without extended diagnostics or calibration; does not enable every feature automatically |

Leveling Debug (`DEBUG_LEVELING_FEATURE`) is **OFF in all three presets and absent from every workflow**. The upstream implementation remains available for manual source development. This does not remove Bed Level Visualizer, ordinary serial mesh output, Auto Z Offset, probing or safety checks. Driver debug required by a hardware policy can remain compiled even in Production; it is distinct from extended AURA diagnostics. Periodic driver monitoring is not enabled by the presets.

`Auto` follows the chosen preset or mandatory hardware policy. Explicit selections are honored; incompatible requests are rejected with a reason. Pinput derives its resonance, FT Motion and emergency-parser dependencies, but does not silently override an explicitly conflicting choice. The legacy shaping LCD menu requires FT Motion OFF. See [build-profile rules](buildroot/share/e3v3se/BUILD_PROFILES.txt).

### Distribution and existing files

The intended release layout is precompiled **Production BINs** for supported configurations, with **Diagnostic**, **Development** and custom combinations available through GitHub Actions. AURA remains OFF in source/build defaults; an explicitly selected Production+AURA configuration can still be distributed after release approval. A successful build's “Release Candidate” label is not publication approval.

No new AURA release is created by this documentation phase. Local Pure/EVA/SD Production ON/OFF BINs already exist with manifests; revised Diagnostic artifacts also exist. SD Diagnostic+AURA and oversized combined controls are rejected by the current memory gate and are research evidence, not release choices. See the [artifact inventory and release-preparation checklist](docs/release-preparation/ARTIFACT_INVENTORY.md).

The public [Zelyonaya_1 release](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/tag/Zelyonaya_1) exposes **`Eva01_Theme.zip` and `Octoprint_Theme.zip`**, not standalone BIN assets. Inspection of their contents confirms that they bundle historical C13 `C13_EVA01.bin` / `C13_Zel.bin` files alongside `TJC_SET/tjc.tft`. They are existing pre-AURA downloads, not the accepted AURA integration builds. The ZIP inventory and hashes are recorded in the artifact inventory. Tracked `FW_HWC13/` binaries are historical release files as well; none is relabeled as a new AURA release.

### Profile footprints and practical selections

| Measured configuration | Flash bytes | Static RAM bytes | Result |
| --- | ---: | ---: | --- |
| Pure Production, AURA OFF | 208,676 | 17,536 | Within C13 recommendations |
| Pure Production, AURA ON — matched cost reference | 217,572 | 18,732 | Within C13 recommendations |
| EVA-01 Production, AURA ON — matched cost reference | 217,564 | 18,732 | Within C13 recommendations |
| C13 SD Production, AURA OFF | 229,428 | 22,464 | Within C13 recommendations |
| C13 SD Production, AURA ON — workflow defaults | 238,308 | 23,660 | Within C13 recommendations |
| C13 SD Production, AURA ON + sound | 238,956 | 23,668 | Within C13 recommendations |
| Pure Diagnostic, AURA ON | 221,312 | 19,096 | Within C13 recommendations |
| EVA-01 Diagnostic, AURA ON | 221,304 | 19,096 | Within C13 recommendations |
| C13 SD Diagnostic, AURA ON | 242,048 | 24,024 | Rejected by C13 gate |
| C13 combined Production, AURA OFF — workflow defaults | 252,260 | 28,284 | Rejected by C13 gate |
| C14 SD Production, AURA OFF | 242,688 | 22,836 | Existing C14 board/linker checks pass |
| C14 combined Production, AURA OFF | 246,960 | 23,188 | Existing C14 board/linker checks pass |
| C14 Pure Production, AURA OFF | 210,888 | 17,548 | Existing C14 board/linker checks pass |

These are the final accepted linked measurements, not new Phase 4 benchmarks. Pure/EVA matched Production references turn four optional menus off; Pure GUI defaults retain them and use 222,296 Flash / 18,752 static RAM bytes with AURA ON. Do not confuse the matched cost baseline with every checkbox's default. C13 SD intentionally defaults `dwin_custom_extrude`, `dwin_dimm_menu`, `dwin_zhome_menu` and `extra_preheat_labels` to OFF; all four remain selectable. Other variants' defaults were not changed by that SD adjustment.

Use the [complete recorded workflow selections](docs/memory-footprint/RECOMMENDED_WORKFLOW_CONFIGURATIONS.md) rather than summing feature costs. SD Diagnostic+AURA remains **876 Flash bytes over budget** after removing Leveling Debug. This release preparation does not optimize it further or silently delete another selected feature.

## Optional features and measured memory footprint

<a id="common-switches"></a>

These are **marginal linked bytes** from the final accepted Phase 3 dataset. Most pairs use C13 Pure with AURA ON; SD features use standalone SD, and FT Motion, driver-debug and legacy-shaping controls use AURA OFF. Costs include the stated dependency context, can overlap and are not universally additive. C14 per-feature costs are not inferred from C13. `UNMEASURED` is not zero.

| Feature | Purpose / dependencies | Availability | Default | Flash cost | RAM cost |
| --- | --- | --- | --- | --- | --- |
| AURA | Independent extrusion execution with centered triangular pressure advance. FT Motion; C13 standalone-E, UART, TMC_DEBUG and pulse policy; conventional LA excluded. | C13 Pure, C13 EVA01, C13 SD | OFF | +8,896 B | +1,196 B |
| AURA diagnostics | Extended counters for troubleshooting AURA. AURA ON; lightweight M9002 status remains when counters are OFF. | C13 Pure, C13 EVA01, C13 SD | Auto (profile/policy) | +3,740 B | +364 B |
| Auto Z Offset — Delta | Select the Delta-pattern automatic Z-offset routine. Shared mandatory probe/HX711 code remains; marginal cost does not represent the full probe subsystem. | All seven variants | ON | +0 B | +0 B |
| Auto Z Offset — X | Select the X-pattern automatic Z-offset routine. Shared probe/HX711 subsystem; no recalibration or EEPROM reset occurs. | All seven variants | OFF | +16 B | +0 B |
| Bed Level Visualizer | Inspect the colored mesh, assessment and QR from Leveling. Existing leveling mesh and DWIN; optional LCD helpers share code. | All seven variants | OFF | +5,176 B | +304 B |
| Bed MINTEMP override | Existing option bypassing only the bed minimum-temperature check. Inventory control only, default OFF; never a memory-saving recommendation. | All seven variants | OFF | -24 B | +0 B |
| Custom Extrude menu | Edit custom extrusion lengths from the LCD. DWIN menu; ordinary extrusion remains without the extra menu. | All seven variants | OFF: C13 SD; ON: other variants | +1,584 B | +0 B |
| Driver debugging | TMC_DEBUG register diagnostics and M122. Mandatory with AURA; marginal standalone measurement uses AURA OFF. | All seven variants | Auto (profile/policy) | +8,200 B | +8 B |
| Extra Preheat Labels | Add the extra material presets. Optional stored presets; existing EEPROM compatibility rules still apply. | All seven variants | OFF: C13 SD; ON: other variants | +1,664 B | +16 B |
| FT Motion | Fixed-time motion, shaping and pressure compensation. Required by AURA and Pinput; incompatible with the legacy LCD shaping menu; Standard Motion remains compiled. | All seven variants | ON | +15,772 B | +4,132 B |
| LCD Dimmer menu | Configure LCD brightness and dimming. DWIN; optional menus share rendering helpers. | All seven variants | OFF: C13 SD; ON: other variants | +816 B | +0 B |
| LCD Input Shaping menu | Edit legacy M593 X/Y input shaping. FT Motion and AURA must be OFF; includes legacy X/Y shapers and their queues. | All seven variants | OFF | +4,624 B | +5,100 B |
| LCD Skew menu | Calculate skew correction from LCD measurements. Derives SKEW_CORRECTION; table cost includes correction unless already present. | All seven variants | OFF | +5,488 B | +36 B |
| LCD Thumbnail rendering | Render G-code thumbnails and supported metadata. Selectable in SD/legacy/C14 host workflows; fixed ON in Pure/EVA host architecture. | C13 SD, C13 SD+host, C14 SD, C14 SD+host; fixed ON: C13 Pure, C13 EVA01, C14 Pure | ON | +6,116 B | +3,540 B |
| LCD Z Home menu | Edit the post-homing Z height. Optional stored field; selected configurations may have different EEPROM layouts. | All seven variants | OFF: C13 SD; ON: other variants | +564 B | +4 B |
| MeatPack | Compress host serial G-code traffic. Serial protocol support; not a motion engine. | All seven variants | ON: host variants; OFF: standalone SD | +816 B | +40 B |
| Native resonance testing | Generate native resonance calibration sweeps. FT Motion calibration; independent from Pinput host events. | All seven variants | Auto (profile/policy) | +4,544 B | +192 B |
| OctoPrint plugin integration | Integrate host controls and printing status with the LCD. Selectable legacy/host branches; fixed ON in Pure/EVA. Legacy OFF control currently fails compilation (HostPrint guard). | C13 SD+host, C14 SD+host; fixed ON: C13 Pure, C13 EVA01, C14 Pure | ON | UNMEASURED | UNMEASURED |
| One Click Print | Preview/start the selected newest SD print. Requires SD; unavailable in host-only Pure/EVA. | C13 SD, C13 SD+host, C14 SD, C14 SD+host | ON: standalone SD; OFF: host variants | +560 B | +0 B |
| Pinput resonance events | Correlate resonance sweeps with the host plugin. Derives RESONANCE_TEST, FT_MOTION and EMERGENCY_PARSER. Package cost includes them unless already present. | C13 Pure, C13 EVA01, C13 SD+host, C14 Pure | OFF | +16,372 B | +572 B |
| Power Loss Recovery | Save SD recovery checkpoints and expose the advanced LCD menu. POWER_LOSS_RECOVERY + DWIN_PLR_MENU; SD only; memory and periodic IO costs are separate concerns. | C13 SD, C13 SD+host, C14 SD, C14 SD+host | OFF | +6,812 B | +668 B |
| Preheat Alert | Sound an alert when LCD preheating completes. Existing buzzer/DWIN support; independent of Print Done Sound. | All seven variants | OFF | +472 B | +8 B |
| Print Done Sound | Play completion audio with the validated B3 ordering. DWIN_LCD_BEEP derived; runtime sound switch starts OFF even when compiled in. | All seven variants | ON: host variants; OFF: standalone SD | +648 B | +8 B |
| Skew Correction | Apply configured geometric skew compensation. Underlying transformation is also required by the optional Skew menu. | All seven variants | OFF | +1,400 B | +12 B |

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

[Mobile Flash — light](docs/memory-footprint/charts/feature-flash-light-mobile.svg) · [dark](docs/memory-footprint/charts/feature-flash-dark-mobile.svg) · [Mobile RAM — light](docs/memory-footprint/charts/feature-ram-light-mobile.svg) · [dark](docs/memory-footprint/charts/feature-ram-dark-mobile.svg). The original horizontal SVGs are reused byte for byte; their purple bar is the manual option below, not another workflow checkbox.

| Manual development option | Source macro | Default in every preset | Marginal Flash | Marginal static RAM |
| --- | --- | --- | ---: | ---: |
| Leveling Debug (manual) | `DEBUG_LEVELING_FEATURE` | OFF; absent from workflows | +10,600 B | +24 B |

The native resonance option is independent of Pinput. The Pinput measurement includes its required sweep generator; Skew menu cost includes correction. Host thumbnail layout is fixed ON in Pure/EVA, so its SD parser cost is not a removable Pure buffer price. OctoPrint integration remains UNMEASURED because the matched combined-firmware OFF control does not compile; the missing HostPrint guard is deferred. Source macros and exact matched pairs are listed in the [feature matrix](docs/memory-footprint/FEATURE_COST_MATRIX.md) and [canonical JSON](docs/memory-footprint/FEATURE_COST_MATRIX.json).

Environment and build preset are selectors, not features with a universal byte price. The table's default states describe workflow/profile policy; direct source configuration is a separate layer. A zero marginal result (for example the shared Auto Z Offset path) does not mean that the underlying subsystem occupies no memory.

## Memory recommendations and configuration trade-offs

<a id="memory-budget"></a>

| C13 resource | Recommended operational budget |
| --- | ---: |
| Application Flash | **241,172 bytes** |
| Static RAM | **26,214 bytes** |

These are conservative project recommendations based on practical testing. Configurations close to or above them have been associated with instability and unexpected resets; that observation is not a universal failure threshold. If you decide to go beyond them in your own builds, that's up to you, but stability outside the recommended budgets cannot be guaranteed and those configurations are outside standard project validation.

Keep these different quantities separate:

- **Physical capacity:** the C13 compilation target describes 512 KiB Flash and 64 KiB RAM; actual board/lot identification is a separate question.
- **Application allowance:** the C13 PlatformIO target allows 495,616 Flash bytes after its bootloader reservation; VTOR is `0x08007000`.
- **Linked usage:** the accepted memory accounting uses `.text + .rodata + .data` for Flash and `.data + .bss` for static RAM, not BIN file length.
- **Runtime requirements:** stack, interrupt nesting, heap and transient allocations are not all represented by the static RAM figure. A positive budget margin is not measured free RAM or a guaranteed stack margin.
- **Project policy:** the standard workflows and product build hook reject configurations over the configured C13 budgets and publish no eligible BIN payload. There is no ordinary workflow override. Physical linker capacity alone does not make a configuration eligible.

C14 retains its existing board/linker limits and optional baseline checks; the C13 recommendations are not applied to C14. See the [canonical methodology](docs/memory-footprint/MEASUREMENT_METHODOLOGY.md) and [memory recommendations](docs/memory-footprint/README_MEMORY_SECTION.md).

Standalone SD includes file browsing, filesystem state, thumbnail/metadata parsing and native SD controls, so it has less headroom than Pure. Completion sound fits the measured SD+AURA budget but still lacks its own dedicated physical validation; PLR+AURA exceeds Flash. Shared helpers, dependencies and alignment make combinations non-additive. Check the final manifest and gate result for the exact selection.

## Advanced configuration and G-code

<a id="enabling-and-disabling-features-by-hand"></a>

Features remain ordinary Marlin defines in `Configuration.h` or `Configuration_adv.h`. For example, comment/uncomment `AURA`, `BED_LEVEL_VISUALIZER` or `POWER_LOSS_RECOVERY` as appropriate, then derive and check the active hardware profile before building. Source definitions, preset defaults and explicit workflow choices are separate layers. Upstream sanity checks and the resolver validate dependencies.

### Motion, shaping and pressure advance

<a id="input-shaping-with-ft_motion-m493"></a>
<a id="linear-advance-legacy-vs-ft_motion"></a>

| Path | Configuration / controls | Scope |
| --- | --- | --- |
| Conventional motion Linear Advance | `LIN_ADVANCE`, `M900 K…` | Standard-motion stepper advance; distinct from FT trajectory compensation |
| Conventional FT Motion | `FT_MOTION`, `M493`, `M900 K…` | Upstream fixed-time trajectory, shapers and built-in advance; available with extruders even without legacy ISR advance |
| AURA | `AURA`, `M900 K…`, `M9002` | Supported FT trajectory plus the fork's extrusion PA/smoothing and dedicated E executor; legacy `LIN_ADVANCE` is excluded by its policy |

The LCD **Input Shaping** menu is for legacy `M593` X/Y shapers only. It cannot configure FT Motion. Selecting it with FT Motion in the accepted resolver is an explicit conflict, not a promise that the checkbox will be silently ignored. To use it, disable FT Motion and AURA, enable `DWIN_INPUT_SHAPING_MENU`, and retain the required legacy axes. The menu uses the same live frequency/damping setters as M593, with frequency 0 disabling an axis, otherwise within the timer-representable range up to 999.99 Hz, and damping 0.00–1.00.

| Command | Effect / persistence |
| --- | --- |
| `M493` | Report FT Motion and shaper configuration |
| `M493 S1` / `M493 S0` | Enable FT Motion / return to conventional motion; this is not an AURA algorithm selector |
| `M493 X C<mode> A<Hz>` / `M493 Y C<mode> A<Hz>` | Set FT shaper type and frequency per axis |
| `M493 X Y I<zeta> Q<vtol>` | Set damping/vibration tolerance where supported |
| `M493 P0` / `M493 P1` | Disable/enable FT advance without replacing the calibrated K |
| `M900 K<value>` | Set pressure-advance K; use `M500` for supported settings persistence |
| `M9002` | Lightweight AURA status when compiled in |
| `M9002 S1 T<seconds>` | Set the AURA triangular window, 0.002–0.080 s; synchronizes motion, **not stored by M500** |
| `M593` | Report/set legacy standard-motion input shaping |

FT shaper modes: `0` None, `1` ZV, `2` ZVD, `3` ZVDD, `4` ZVDDD, `5` EI, `6` 2HEI, `7` 3HEI, `8` MZV. The source reference uses X None at 37 Hz and Y 3HEI at 42 Hz; these are starting values, not a resonance measurement for every printer. Example manual settings:

```gcode
M493 Y C7 A42
M493 X C1 A37
M500
```

Pressure advance starts with `K=0` until calibrated for the actual filament, hotend and print conditions. Earlier README extrusion reports came from previous implementations/test setups and are preserved as history, not evidence that today's AURA has the same failure. Do not carry a historical K or E calibration into a new setup without checking it.

### Resonance and Pinput

<a id="resonance-tests-with-pinput_shaping-m495--m496"></a>

`RESONANCE_TEST` selects native `M495`/`M496` sweeps. `PINPUT_RESONANCE_EVENTS` adds host correlation for [Pinput_Shaping](https://github.com/navaismo/Octoprint-Pinput_Shaping) where the workflow supports it; it requires native sweeps, FT Motion and `EMERGENCY_PARSER`. Both calibration options start OFF in the accepted Production profile; normal FT shaping does not require them. Development does not enable them automatically either.

The host-armed flow uses `M495 Q2` → `echo:PIS:RT:READY:2`, then a start with `I<id> S W`. Homing/positioning emits `HOMED` and `ARMED_WAIT`; the host starts acquisition and sends `M495 I<id> R`, followed by `ARM_ACK`/`START`. `COMPLETE` follows motion drain. The arm wait expires after 30 seconds; `M496` cancels. The version 1 discovery/start path remains. See [resonance protocol and validation](docs/resonance-host-events.md).

### LCD calibration, presets and recovery

Auto Z Offset's Delta and X variants share probing infrastructure. The optional Bed Level Map is in **Leveling**, reads a mesh snapshot without moving the printer, and preserves ordinary serial mesh output. Six-by-six measured points form five-by-five surface cells. It displays interpolated colors, min/max/range/standard deviation, the original assessment and QR help. Missing points are gray/INCOMPLETE. The title is centered yellow and background XYZ axes give depth. Encoder Back remains available during paced drawing; the default command interval is 10 ms (minimum 5 ms), adjustable with `BED_LEVEL_VISUALIZER_DRAW_DELAY_MS`.

| Bed-map rating | Maximum range (mm) | Maximum population standard deviation (mm) |
| --- | ---: | ---: |
| PERFECT | 0.3 | 0.1 |
| GOOD | 0.5 | 0.2 |
| OK | 1.0 | 0.3 |
| BAD | 2.0 | 1.0 |
| HORRIBLE | Above either BAD limit | Above either BAD limit |

The best rating must satisfy both limits; it is a mesh assessment, not a guaranteed first-layer result. The original help QR uses `https://bit.ly/navaismo-bed-leveling`. Auto-offset failure handling is described in [the safety review](docs/auto-offset-safety.md).

`PREHEAT_ALERT` optionally sounds three short beeps after an LCD preheat reaches the selected nozzle/bed targets. Editing presets does not arm it; cooldown, target changes or print start cancel it. Presets are independent, including PETG/ABS when `EXTRA_PREHEAT_LABELS` is selected. The alert yields between beeps.

`DWIN_PRINT_DONE_SOUND` adds the completion-sound switch under Prepare → Display Settings. Its runtime factory switch starts OFF and is saved with M500; M502 turns it off. The accepted B3 ordering separates completion audio and the final Completed draw. Sound remains independent of encoder clicks. Its waveform is the existing short-short-long rhythm; no audio sample buffer or new background renderer is introduced. Its compiled default is OFF on standalone SD and ON on host variants.

Enhanced PLR is OFF by default and only available on SD-capable variants. Its single workflow input toggles `POWER_LOSS_RECOVERY` and `DWIN_PLR_MENU` together. **Control → Power-loss recovery** provides heater behavior while awaiting confirmation, bed boost, optional auto-resume temperature, Z clearance, purge length and checkpoint interval. Store Settings/M500 saves; M501 reloads; M502 resets. Recovery takes priority over One Click Print and uses the standard progress screen after recovery. It does not recover streamed OctoPrint jobs; host-only Pure variants reject SD/PLR selections. See [power-loss recovery behavior](docs/power-loss-recovery.md).

### OctoPrint and thumbnail protocols

<a id="host-octoprint-integration"></a>

The [LCD plugin](https://github.com/navaismo/Octoprint-LCD_E3V3SE) uses OctoPrint's normal command queue and MeatPack path, not a second serial connection. MeatPack helps only when the host actually sends packed G-code. Native Marlin prompts and M876 remain part of pause/M600 handling; an LCD pause of a streamed job requests the host action rather than substituting SD M25 behavior.

<a id="m9001-v2-architecture"></a>

| Integration | Image processing / transport | Restrictions |
| --- | --- | --- |
| SD thumbnail | Printer parses the supported embedded image and metadata | SD-capable firmware, with parser/buffer bounds and panel pacing |
| Legacy M9001 v1 | Host sends acknowledged RGB565 rows using START/C/END | Combined SD/host branches; not a v2 sender |
| M9001 v2 | Host decodes/fits 96×96 images, merges runs and batches drawing operations | Pure/EVA; requires CAPS/session/CRC/sequence support and matching TFT artwork |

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

Print cards retain native Tune/pause/stop controls. `M73 L` provides current layers; `M9000 L/H/E` supplies total layers, nominal layer height and fixed total ETA in v2, while elapsed time comes from Marlin. Missing metadata use placeholders. Returning from Tune restores fields and controls without retransferring the thumbnail. `M117` uses the blue title/header temporarily and then restores the normal title; the accepted integration uses ten seconds and does not take over the print screen. Rendering CRC protects drawing records, not arbitrary G-code communication errors.

Historical thumbnail/transport counts and earlier timeout observations remain in [the pre-consolidation README snapshot](docs/readme-history/README.before-phase4a.txt) and existing renderer reports. They are fixture/history evidence, not current physical render-time or universal stability claims.

<a id="lcd-screens"></a>

#### LCD artwork references

Artwork is installed separately from printer firmware and drawing commands. These retained resources show the native layout; EVA-01 is a cosmetic variant. [Image provenance](docs/screens/README.md) and [host implementation/history](docs/c13-cleanup.md) retain their original context.

<img src="docs/screens/splash.png" width="160" alt="OctoPrint and Marlin splash artwork reference">

<img src="docs/screens/main-print.png" width="86" alt="Native Print button reference"> <img src="docs/screens/main-prepare.png" width="86" alt="Native Prepare button reference"> <img src="docs/screens/main-control.png" width="86" alt="Native Control button reference"> <img src="docs/screens/main-leveling.png" width="86" alt="Native Leveling button reference">

<img src="docs/screens/progress-cube.png" width="92" alt="Native progress cube at zero percent">

Pure MAIN Print opens the upload-to-host message with working Back. The job card keeps the filename, 96×96 thumbnail/frame, native progress cube, layer/height/ETA/elapsed fields, Tune/Pause/Stop and temperature/status fields. Labels are cyan, total layers/ETA yellow and live fields white. Missing images use MODEL. Older per-fixture traffic counts remain in the renderer documentation rather than being advertised as real transfer times.

### EEPROM and thermal safety

<a id="bed-minimum-temperature-safety-override"></a>

The accepted C13 matched controls retain the ordinary V93 settings layout (771 bytes in the tested configurations) and preserve the fork's separate wizard/PLR raw regions. Optional features can affect compatibility; do not interpret a shared version label as proof that every arbitrary feature combination has the same layout. M500/M501/M502 apply to compiled-in settings; M115's compilation timestamp and Version.h distribution metadata are different things. Branch-specific firmware names remain authoritative.

`E3V3SE_IGNORE_BED_MINTEMP` is OFF by default. If deliberately enabled, it bypasses only the bed minimum-temperature shutdown; bed MAXTEMP, thermal runaway and heating-failed protections remain active. Its negative marginal Flash row is an inventory result, **not a memory-saving recommendation**. Source and workflow options do not replace checking a faulty sensor or wiring. C13 fan PWM policy is documented in the historical notes; it does not imply a measured acoustic improvement on every printer.

## Repository architecture and upstream integration

<a id="why-this-architecture"></a>
<a id="project-structure"></a>
<a id="configuration-profiles"></a>

The goal is to make upstream merges reviewable and reduce conflicts, not to promise that every upstream change can be merged without adaptation.

1. **Upstream owns the core.** Keep changes outside fork-owned paths close to upstream, using small hooks where needed.
2. **Fork code has an explicit home.** Printer-specific behavior belongs in `Marlin/src/e3v3se/` and `Marlin/src/lcd/dwin/creality/`; source filters and feature guards control inclusion.
3. **Configuration is derived.** Pristine upstream Configuration files plus reviewed overrides and residual patches produce the machine files.

<a id="how-the-pieces-fit-together"></a>

```mermaid
flowchart TB
    U["Upstream Marlin core / HAL / pristine config"] --> A["Profile apply / derive"]
    P["overrides.txt + residual patches"] --> A
    A --> C["Machine Configuration headers"]
    U --> B["PlatformIO build"]
    C --> B
    F["Fork-owned E3V3SE / DWIN features"] --> B
    G["Boundary, config and build guardrails"] -. review .-> B
```

```text
Marlin/src/e3v3se/
  AutoOffset.*, M8015.cpp, G212.cpp   Probe/load-cell automatic Z-offset
  ThumbRender.cpp                   SD image/metadata code (excluded on Pure)
  OctoHost.*                        Host job lifecycle and native fields
  LcdDraw.*                         Bounded M9001 v2 executor / transport
  aura/                             Optional extrusion integration and executor
Marlin/src/lcd/dwin/creality/        Printer-specific native LCD
buildroot/share/e3v3se/
  active_profile                    c13_pure_octoprint in this candidate
  profiles/<name>/overrides.txt      Define states and values
  profiles/<name>/residual.*.patch   Fork-specific configuration blocks
  config_profile.py                 apply / derive / check / stale
  build_profiles.json               Build presets, inputs and capabilities
  build_config.py / build_workflow.py  Resolution / generated workflow
  check_profile.py / baseline.json  Reviewed boundaries and baseline checks
```

The map describes the shared architecture; SD/host/AURA files are included only when supported and selected. It is not a promise that every source file exists in every variant. The [November upstream integration report](docs/upstream-integration-2026-11.md) remains a historical compatibility reference.

### Profile and upstream maintenance

<a id="merging-upstream"></a>

```sh
# After an intentional manual configuration edit
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint derive
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint check

# Review options disabled by this hardware profile after an upstream update
python3 buildroot/share/e3v3se/config_profile.py --profile c13_pure_octoprint stale
```

For an upstream merge, review the changes, preserve fork hooks, take the appropriate upstream configuration baseline, then apply the active profile. Residual patch failures are a request to adapt the configuration, not to discard upstream code. Review stale options, run boundary/config/build checks and validate the affected variants before release. The original detailed merge/build instructions remain in [the snapshot](docs/readme-history/README.before-phase4a.txt) and [fork working rules](AGENTS.E3V3SE.md).

## Building and guardrails

<a id="building"></a>
<a id="guardrails"></a>

Use PlatformIO Core 6.2 or newer with the repository's pinned STM32 environment/dependencies. For this candidate:

```sh
pio run -e STM32F103RET6_creality
```

A direct PlatformIO build uses the checked-out source configuration; AURA stays OFF unless explicitly enabled. The product post-build hook still produces the final manifest and applies its configured eligibility gate. For preset resolution before compiling:

```sh
python3 buildroot/share/e3v3se/build_firmware.py --profile Production
# Other presets: --profile Diagnostic or --profile Development
python3 buildroot/share/e3v3se/build_firmware.py --profile Production AURA=true
```

The existing `.github/scripts/apply_marlin_options.py NAME=true|false` interface remains supported. Inspect `.e3v3se-build/request.json` and the final compiler-derived manifest to distinguish requested choices, dependencies and effective flags. A rejected selection retains reports but no eligible firmware payload.

### GitHub Actions

<a id="building-with-github-actions"></a>

In a fork containing this integration candidate, open **Actions → Build E3V3SE Firmware → Run workflow**, choose the matching distribution branch and leave the environment at `STM32F103RET6_creality`. Choose Production for everyday use, select AURA only where supported, then select optional features. The workflow performs compilation, reports memory and packages eligible BIN/ELF/MAP plus manifest/checksums. Its ordinary artifact retention is seven days; verify the run summary rather than assuming an old artifact is still downloadable.

Do not copy a C13 environment into a C14 build or treat a successful link as hardware validation. Conflicting options fail explicitly. There is no `leveling_debug` input and no memory-budget override. Standalone SD's four menu checkboxes start OFF; explicitly turning them ON remains possible and is checked against the actual linked size.

### Source guardrails and tests

```sh
# These repository baseline checks compare against HEAD; review changes first
python3 buildroot/share/e3v3se/check_profile.py boundary
python3 buildroot/share/e3v3se/check_profile.py config
python3 buildroot/share/e3v3se/check_profile.py build
```

`--update` accepts a deliberate, reviewed baseline change; it is not permission to raise the product's memory budgets. Native and upstream build-test entry points remain available through the Makefile (`make unit-test-all-local`, `make tests-all-local`); focused commands are in [the contributor instructions](.github/copilot-instructions.md). No compilation or benchmark was repeated for this README-only phase.

## Validation and known limitations

The evidence separates several different checks:

| Evidence | What it establishes | What it does not establish |
| --- | --- | --- |
| Automated/native tests | Menu/state boundaries, parser comparisons, regression cases and simulated interleavings | Physical LCD timing or electrical STEP waveforms |
| ARM compilation and linked footprint | Target/configuration compatibility and actual section sizes | Printer stability by itself |
| Golden replay equivalence | The accepted extrusion behavior matches its recorded reference cases | Universal quality for every G-code/material |
| Physical printer validation | Behavior observed on the tested C13 setup and firmware | An untested C14 port or every optional combination |
| Maintainer printing reports | Practical use beyond synthetic fixtures | Instrumented timing, electrical measurements or perfect surface finish |

The accepted evidence includes menu coexistence/navigation, four independent preheat presets, M117 ownership, B3 completion, SD/host lifecycle, pause/M600/purge, parser differential cases, EEPROM checks and Golden AURA replay. Later maintainer use also reports **more than seven hours of complex PETG EVA-02 components with AURA and PA enabled**, at **K=0.080–0.096**, without reported extrusion or motion failures. This is a real-world usage report, not an instrumented hardware measurement, and those K values are not defaults or recommendations for other filament setups.

Remaining limits:

- **SD+AURA+sound:** inside the measured budget, without dedicated physical acceptance of that exact combination.
- **SD+AURA+PLR:** over the current Flash budget.
- **C13 SD+host:** memory constrained; AURA is unsupported. Even the recorded default non-AURA combined configuration exceeds the project budget; a smaller explicit selection is needed before it can be a standard workflow artifact.
- **C14:** standard targets compile; AURA is under investigation without dedicated confirmed physical test hardware.
- **Pause/resume positional shift:** outside this release scope; not claimed fixed by AURA or README changes.
- **Driver research:** UART transport validation and semiconductor investigations have their own evidence. This release does not claim every TMC UART, driver mode or extruder issue is solved.

Measured profile totals and feature costs are configuration-specific. The [artifact inventory](docs/release-preparation/ARTIFACT_INVENTORY.md) distinguishes existing local binaries, rejected controls, public historical files and remaining release work. The preserved [2026-11-15 report](docs/releases/2026-11-15.md) is supporting history; it does not replace the final Phase 3 measurements above.

## Documentation and community

<a id="further-documentation"></a>

- [User guide — English, Español, Русский](https://navaismo.github.io/Marlin_bugfix_2.1_E3V3SE/): firmware selection, installation, calibration and daily printing.
- [Project Wiki](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki): extended procedures and references.
- [Build profiles](buildroot/share/e3v3se/BUILD_PROFILES.txt), [active profile](buildroot/share/e3v3se/active_profile) and [final memory dataset](docs/memory-footprint/FEATURE_COST_MATRIX.json).
- [LCD and thumbnail references](#octoprint-and-thumbnail-protocols), [power-loss recovery](docs/power-loss-recovery.md), and [calibration](#lcd-calibration-presets-and-recovery).
- [LCD_E3V3SE plugin](https://github.com/navaismo/Octoprint-LCD_E3V3SE) and [Pinput_Shaping](https://github.com/navaismo/Octoprint-Pinput_Shaping).
- [Support and bug reports](https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/issues): include board revision, exact firmware identity/commit, configuration and relevant serial output.
- [Upstream Marlin documentation](https://marlinfw.org/docs/basics/introduction.html) and [G-code reference](https://marlinfw.org/meta/gcode/).
- [Phase 4A consolidation notes and backlog](docs/release-preparation/DOCUMENTATION_BACKLOG.md): preserved content, planned Wiki/Pages work and unresolved older-document inconsistencies.

Phase 4B will address extended-document curation; Phase 4C will integrate the user-facing AURA guide into GitHub Pages. Phase 5 is reserved for the dedicated technical AURA article. These are planned destinations, not links to articles that already exist. This phase edits neither Pages nor the Wiki.

## Credits, license and upstream attribution

The project is maintained by Kraplax and Navaismo with community contributions. Thanks to the Marlin developers, the Ender-3 V3 SE community, issue reporters and everyone sharing tests and fixes. Creality's printer/firmware references, [eduard-sukharev's TJC reverse-engineering work](https://github.com/eduard-sukharev/TJC-firmware-reverse-engineering), the thumbnail/rendering contributions and the OctoPrint community all inform this fork. Existing acknowledgements and supporting measurements remain in the preserved documentation and upstream README below.

Marlin and this fork are distributed under the [GNU GPL v3](LICENSE). Preserve source, attribution and license requirements when redistributing changes. [Upstream Marlin](https://github.com/MarlinFirmware/Marlin) remains the foundation; the following original README, branding, badges and contributor links are retained verbatim.

<a id="marlin-3d-printer-firmware"></a>

The original Marlin README follows, as required by the upstream project's policy.

<br>
<br>
<hr>
<br>

<br>
<br>
<hr>
<br>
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
