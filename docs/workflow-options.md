# Workflow options for c13_sd

[README](../README.md#building-and-customization) · [Workflow source](../.github/workflows/build-marlin.yml) · [Canonical option model](../buildroot/share/e3v3se/build_profiles.json)

These are this branch's actual dispatch inputs. Defaults below are the initial workflow selections; `Auto` follows the selected preset or mandatory dependencies. Source-only configuration can differ. Explicit selections are preserved and conflicts are reported.

| Input | Type / choices | Default | Purpose |
| --- | --- | --- | --- |
| `env` | STM32F103RET6_creality | STM32F103RET6_creality | PlatformIO environment to compile |
| `bed_level_visualizer` | boolean | OFF | BED_LEVEL_VISUALIZER (filled isometric bed mesh in Leveling) |
| `d_routine_auto_offset` | boolean | ON | D_ROUTINE_AUTO_OFFSET (Z offset, Delta pattern) |
| `dwin_custom_extrude` | boolean | OFF | DWIN_CUSTOM_EXTRUDE (custom extrude menu) |
| `dwin_dimm_menu` | boolean | OFF | DWIN_DIMM_MENU (brightness/dimmer menu) |
| `dwin_input_shaping_menu` | boolean | OFF | DWIN_INPUT_SHAPING_MENU (legacy M593 only; requires FT_MOTION off) |
| `dwin_render_thumbnail` | boolean | ON | DWIN_RENDER_THUMBNAIL (render G-code thumbnail on the LCD) |
| `dwin_skew_menu` | boolean | OFF | DWIN_SKEW_MENU (requires SKEW_CORRECTION) |
| `dwin_zhome_menu` | boolean | OFF | DWIN_ZHOME_MENU (Z height after homing menu) |
| `e3v3se_ignore_bed_mintemp` | boolean | OFF | E3V3SE_IGNORE_BED_MINTEMP (skip bed MINTEMP shutdown; default off) |
| `extra_preheat_labels` | boolean | OFF | EXTRA_PREHEAT_LABELS (two extra preheat materials) |
| `ft_motion` | boolean | ON | FT_MOTION (configure with M493; disables legacy shaping menu) |
| `meatpack` | boolean | OFF | MEATPACK_ON_SERIAL_PORT_1 (host transmission compression) |
| `one_click_print` | boolean | ON | ONE_CLICK_PRINT (SD card only; keep off for OctoPrint) |
| `power_loss_recovery` | boolean | OFF | POWER_LOSS_RECOVERY + DWIN_PLR_MENU (SD recovery and advanced LCD menu; uses memory) |
| `print_done_sound` | boolean | OFF | DWIN_PRINT_DONE_SOUND (completion sound and LCD switch; runtime default off) |
| `preheat_alert` | boolean | OFF | PREHEAT_ALERT (beep when LCD preheating is complete) |
| `skew_correction` | boolean | OFF | SKEW_CORRECTION |
| `x_routine_auto_offset` | boolean | OFF | X_ROUTINE_AUTO_OFFSET (Z offset, X pattern) |
| `build_profile` | Production/Diagnostic/Development | Production | Build preset; explicit feature choices override its defaults |
| `aura` | boolean | OFF | AURA independent E engine (C13 supported branches only; opt-in) |
| `aura_diagnostics` | Auto/On/Off | Auto | Extended AURA counters; Auto follows profile, requires AURA |
| `driver_debug` | Auto/On/Off | Auto | TMC_DEBUG register diagnostics; Auto follows profile/hardware requirements |
| `resonance_test` | Auto/On/Off | Auto | RESONANCE_TEST calibration; Auto defaults off, Pinput requires On |

## Fixed capabilities and exclusions

- Environment `STM32F103RET6_creality`, active profile `c13_sd`, board `BOARD_CREALITY_V3_GD303`.
- Print source: Standalone SD.
- AURA: Optional; **OFF by default**.
- PLR: selectable for SD jobs, default OFF.
- Leveling Debug is absent from the workflow and OFF in every preset; manual upstream development support remains.
- Pinput host events are not a selectable workflow capability here; native resonance testing remains separately selectable.

## Conflicts and memory

- Legacy LCD shaping requires FT Motion OFF; it cannot be combined with AURA.
- Pinput, where offered, derives FT Motion, resonance tests and the emergency parser. Skew menu derives Skew Correction. PLR derives both recovery and its LCD menu.
- C13 gate: 241,172 Flash / 26,214 static RAM bytes. Standard build eligibility checks remain enforced.
- The source-specific firmware name is `v2.1.x Krasnaya 6`; the compilation timestamp is separate from distribution metadata.
