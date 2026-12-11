# Dependencies and branch defaults

Every exact final workflow schema is recorded in WORKFLOW_INPUT_INVENTORY.json. `env` and `build_profile` are configuration selectors. Explicit choices take precedence over profile defaults; mandatory constraints reject conflicts instead of silently disabling requested features.

## AURA

Input: `aura`. Macros: `AURA`. FT Motion; C13 standalone-E, UART, TMC_DEBUG and pulse policy; conventional LA excluded.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | N/A | N/A / fixed or unavailable |
| C14 SD | N/A | N/A / fixed or unavailable |
| C14 host | N/A | N/A / fixed or unavailable |
| C14 Pure | N/A | N/A / fixed or unavailable |

## AURA diagnostics

Input: `aura_diagnostics`. Macros: `AURA_DIAGNOSTICS`. AURA ON; lightweight M9002 status remains when counters are OFF.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | Auto / choice |
| C13 EVA01 | SELECTABLE | Auto / choice |
| C13 SD | SELECTABLE | Auto / choice |
| C13 legacy | N/A | N/A / fixed or unavailable |
| C14 SD | N/A | N/A / fixed or unavailable |
| C14 host | N/A | N/A / fixed or unavailable |
| C14 Pure | N/A | N/A / fixed or unavailable |

## Auto Z Offset — Delta

Input: `d_routine_auto_offset`. Macros: `D_ROUTINE_AUTO_OFFSET`. Shared mandatory probe/HX711 code remains; marginal cost does not represent the full probe subsystem.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | True / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## Auto Z Offset — X

Input: `x_routine_auto_offset`. Macros: `X_ROUTINE_AUTO_OFFSET`. Shared probe/HX711 subsystem; no recalibration or EEPROM reset occurs.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## Bed Level Visualizer

Input: `bed_level_visualizer`. Macros: `BED_LEVEL_VISUALIZER`. Existing leveling mesh and DWIN; optional LCD helpers share code.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## Bed MINTEMP override

Input: `e3v3se_ignore_bed_mintemp`. Macros: `E3V3SE_IGNORE_BED_MINTEMP`. Inventory control only, default OFF; never a memory-saving recommendation.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## Build environment

Input: `env`. Macros: N/A — selector. Configuration selector; no universal marginal feature cost.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | STM32F103RET6_creality / choice |
| C13 EVA01 | SELECTABLE | STM32F103RET6_creality / choice |
| C13 SD | SELECTABLE | STM32F103RET6_creality / choice |
| C13 legacy | SELECTABLE | STM32F103RET6_creality / choice |
| C14 SD | SELECTABLE | STM32F401RE_creality / choice |
| C14 host | SELECTABLE | STM32F401RE_creality / choice |
| C14 Pure | SELECTABLE | STM32F401RE_creality / choice |

## Build profile

Input: `build_profile`. Macros: N/A — selector. Configuration selector; compare complete resolved builds rather than assigning a universal feature cost.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | Production / choice |
| C13 EVA01 | SELECTABLE | Production / choice |
| C13 SD | SELECTABLE | Production / choice |
| C13 legacy | SELECTABLE | Production / choice |
| C14 SD | SELECTABLE | Production / choice |
| C14 host | SELECTABLE | Production / choice |
| C14 Pure | SELECTABLE | Production / choice |

## Custom Extrude menu

Input: `dwin_custom_extrude`. Macros: `DWIN_CUSTOM_EXTRUDE`. DWIN menu; ordinary extrusion remains without the extra menu.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## Driver debugging

Input: `driver_debug`. Macros: `TMC_DEBUG`. Mandatory with AURA; marginal standalone measurement uses AURA OFF.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | Auto / choice |
| C13 EVA01 | SELECTABLE | Auto / choice |
| C13 SD | SELECTABLE | Auto / choice |
| C13 legacy | SELECTABLE | Auto / choice |
| C14 SD | SELECTABLE | Auto / choice |
| C14 host | SELECTABLE | Auto / choice |
| C14 Pure | SELECTABLE | Auto / choice |

## Extra Preheat Labels

Input: `extra_preheat_labels`. Macros: `EXTRA_PREHEAT_LABELS`. Optional stored presets; existing EEPROM compatibility rules still apply.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## FT Motion

Input: `ft_motion`. Macros: `FT_MOTION`. Required by AURA and Pinput; incompatible with the legacy LCD shaping menu; Standard Motion remains compiled.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | True / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## LCD Dimmer menu

Input: `dwin_dimm_menu`. Macros: `DWIN_DIMM_MENU`. DWIN; optional menus share rendering helpers.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## LCD Input Shaping menu

Input: `dwin_input_shaping_menu`. Macros: `DWIN_INPUT_SHAPING_MENU`. FT Motion and AURA must be OFF; includes legacy X/Y shapers and their queues.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## LCD Skew menu

Input: `dwin_skew_menu`. Macros: `DWIN_SKEW_MENU`. Derives SKEW_CORRECTION; table cost includes correction unless already present.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## LCD Thumbnail rendering

Input: `dwin_render_thumbnail`. Macros: `DWIN_RENDER_THUMBNAIL`. Selectable in SD/legacy/C14 host workflows; fixed ON in Pure/EVA host architecture.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | FIXED | N/A / fixed or unavailable |
| C13 EVA01 | FIXED | N/A / fixed or unavailable |
| C13 SD | SELECTABLE | True / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | FIXED | N/A / fixed or unavailable |

## LCD Z Home menu

Input: `dwin_zhome_menu`. Macros: `DWIN_ZHOME_MENU`. Optional stored field; selected configurations may have different EEPROM layouts.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## MeatPack

Input: `meatpack`. Macros: `MEATPACK_ON_SERIAL_PORT_1`. Serial protocol support; not a motion engine.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## Native resonance testing

Input: `resonance_test`. Macros: `RESONANCE_TEST`. FT Motion calibration; independent from Pinput host events.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | Auto / choice |
| C13 EVA01 | SELECTABLE | Auto / choice |
| C13 SD | SELECTABLE | Auto / choice |
| C13 legacy | SELECTABLE | Auto / choice |
| C14 SD | SELECTABLE | Auto / choice |
| C14 host | SELECTABLE | Auto / choice |
| C14 Pure | SELECTABLE | Auto / choice |

## OctoPrint plugin integration

Input: `octoprint_plugin`. Macros: `OCTOPRINT_PLUGIN`. Selectable legacy/host branches; fixed ON in Pure/EVA. Legacy OFF control currently fails compilation (HostPrint guard).

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | FIXED | N/A / fixed or unavailable |
| C13 EVA01 | FIXED | N/A / fixed or unavailable |
| C13 SD | N/A | N/A / fixed or unavailable |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | N/A | N/A / fixed or unavailable |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | FIXED | N/A / fixed or unavailable |

## One Click Print

Input: `one_click_print`. Macros: `ONE_CLICK_PRINT`. Requires SD; unavailable in host-only Pure/EVA.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | N/A | N/A / fixed or unavailable |
| C13 EVA01 | N/A | N/A / fixed or unavailable |
| C13 SD | SELECTABLE | True / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | True / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | N/A | N/A / fixed or unavailable |

## Pinput resonance events

Input: `pinput_resonance_events`. Macros: `PINPUT_RESONANCE_EVENTS`. Derives RESONANCE_TEST, FT_MOTION and EMERGENCY_PARSER. Package cost includes them unless already present.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | N/A | N/A / fixed or unavailable |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | N/A | N/A / fixed or unavailable |
| C14 host | N/A | N/A / fixed or unavailable |
| C14 Pure | SELECTABLE | False / boolean |

## Power Loss Recovery

Input: `power_loss_recovery`. Macros: `POWER_LOSS_RECOVERY`, `DWIN_PLR_MENU`. POWER_LOSS_RECOVERY + DWIN_PLR_MENU; SD only; memory and periodic IO costs are separate concerns.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | N/A | N/A / fixed or unavailable |
| C13 EVA01 | N/A | N/A / fixed or unavailable |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | N/A | N/A / fixed or unavailable |

## Preheat Alert

Input: `preheat_alert`. Macros: `PREHEAT_ALERT`. Existing buzzer/DWIN support; independent of Print Done Sound.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

## Print Done Sound

Input: `print_done_sound`. Macros: `DWIN_PRINT_DONE_SOUND`. DWIN_LCD_BEEP derived; runtime sound switch starts OFF even when compiled in.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | True / boolean |
| C13 EVA01 | SELECTABLE | True / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | True / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | True / boolean |
| C14 Pure | SELECTABLE | True / boolean |

## Skew Correction

Input: `skew_correction`. Macros: `SKEW_CORRECTION`. Underlying transformation is also required by the optional Skew menu.

| Variant | Availability | Workflow default/type |
| --- | --- | --- |
| C13 Pure | SELECTABLE | False / boolean |
| C13 EVA01 | SELECTABLE | False / boolean |
| C13 SD | SELECTABLE | False / boolean |
| C13 legacy | SELECTABLE | False / boolean |
| C14 SD | SELECTABLE | False / boolean |
| C14 host | SELECTABLE | False / boolean |
| C14 Pure | SELECTABLE | False / boolean |

Optional Z Home and extra preheat settings can inherently change the optional EEPROM schema. The phase changes no schema, calibration or firmware code, and performs no EEPROM reset or migration. Per-feature RAM deltas do not imply equivalent EEPROM layouts across different selections.

## Manual Leveling Debug development

No workflow input. DEBUG_LEVELING_FEATURE stays OFF in Production, Diagnostic and Development defaults. Upstream implementation and source-level activation remain unchanged. The accepted +10600 Flash /+24 static RAM matched cost is retained as a manual option and reverified from source/macro equivalence. Ordinary M420 V mesh output, Bed Level Visualizer, probing, calibration and Auto Z Offset do not require this extended debug selection.
