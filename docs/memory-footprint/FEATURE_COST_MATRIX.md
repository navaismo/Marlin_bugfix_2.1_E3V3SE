# Revised feature cost matrix

The workflow inventory now has 26 inputs: 24 firmware features and two selectors. Of the workflow features, 23 have verified matched costs; OctoPrint plugin OFF remains UNMEASURED due to the deferred HostPrint compile guard. Leveling Debug remains a separate manual source option with a verified measured cost. No current workflow exposes `leveling_debug`. Costs and unchanged original ARM pairs remain traceable through BUILD_PROVENANCE.json.

| Feature/option | Workflow input | Macros | Flash | Static RAM | Reference/scope |
| --- | --- | --- | --- | --- | --- |
| AURA | `aura` | AURA | +8,896 B | +1,196 B | Pure C13 FT Hybrid; mandatory AURA hardware/debug policy included |
| AURA diagnostics | `aura_diagnostics` | AURA_DIAGNOSTICS | +3,740 B | +364 B | Pure C13 AURA ON; leveling diagnostics OFF |
| Auto Z Offset — Delta | `d_routine_auto_offset` | D_ROUTINE_AUTO_OFFSET | +0 B | +0 B | Pure C13 AURA ON; shared probe implementation retained |
| Auto Z Offset — X | `x_routine_auto_offset` | X_ROUTINE_AUTO_OFFSET | +16 B | +0 B | Pure C13 AURA ON |
| Bed Level Visualizer | `bed_level_visualizer` | BED_LEVEL_VISUALIZER | +5,176 B | +304 B | Pure C13 AURA ON |
| Bed MINTEMP override | `e3v3se_ignore_bed_mintemp` | E3V3SE_IGNORE_BED_MINTEMP | -24 B | +0 B | Pure C13 AURA ON; inventory only, not recommended |
| Build environment | `env` | selector | N/A | N/A | selector |
| Build profile | `build_profile` | selector | N/A | N/A | selector |
| Custom Extrude menu | `dwin_custom_extrude` | DWIN_CUSTOM_EXTRUDE | +1,584 B | +0 B | Pure C13 AURA ON; other optional menus OFF |
| Driver debugging | `driver_debug` | TMC_DEBUG | +8,200 B | +8 B | Pure C13 AURA OFF; TMC_DEBUG only |
| Extra Preheat Labels | `extra_preheat_labels` | EXTRA_PREHEAT_LABELS | +1,664 B | +16 B | Pure C13 AURA ON; other optional menus OFF |
| FT Motion | `ft_motion` | FT_MOTION | +15,772 B | +4,132 B | Pure C13 AURA OFF; configured FT shapers/buffers/trajectory support included |
| LCD Dimmer menu | `dwin_dimm_menu` | DWIN_DIMM_MENU | +816 B | +0 B | Pure C13 AURA ON; other optional menus OFF |
| LCD Input Shaping menu | `dwin_input_shaping_menu` | DWIN_INPUT_SHAPING_MENU | +4,624 B | +5,100 B | Pure C13 AURA OFF, FT OFF; menu and X/Y legacy queues included |
| LCD Skew menu | `dwin_skew_menu` | DWIN_SKEW_MENU | +5,488 B | +36 B | Pure C13 AURA ON; correction plus LCD menu package |
| LCD Thumbnail rendering | `dwin_render_thumbnail` | DWIN_RENDER_THUMBNAIL | +6,116 B | +3,540 B | Standalone SD C13 AURA ON; thumbnail package |
| LCD Z Home menu | `dwin_zhome_menu` | DWIN_ZHOME_MENU | +564 B | +4 B | Pure C13 AURA ON; other optional menus OFF |
| Leveling Debug (manual) | manual source only | DEBUG_LEVELING_FEATURE | +10,600 B | +24 B | Pure C13 AURA ON; AURA counters OFF |
| MeatPack | `meatpack` | MEATPACK_ON_SERIAL_PORT_1 | +816 B | +40 B | Pure C13 AURA ON; MeatPack ON minus OFF |
| Native resonance testing | `resonance_test` | RESONANCE_TEST | +4,544 B | +192 B | Pure C13 AURA ON; native sweeps only |
| OctoPrint plugin integration | `octoprint_plugin` | OCTOPRINT_PLUGIN | UNMEASURED | UNMEASURED | Legacy C13 SD + host; OFF control fails compilation |
| One Click Print | `one_click_print` | ONE_CLICK_PRINT | +560 B | +0 B | Standalone SD C13 AURA ON |
| Pinput resonance events | `pinput_resonance_events` | PINPUT_RESONANCE_EVENTS | +16,372 B | +572 B | Pure C13 AURA ON; sweep generator and host package included |
| Power Loss Recovery | `power_loss_recovery` | POWER_LOSS_RECOVERY, DWIN_PLR_MENU | +6,812 B | +668 B | Standalone SD C13 AURA ON; recovery plus LCD menu |
| Preheat Alert | `preheat_alert` | PREHEAT_ALERT | +472 B | +8 B | Pure C13 AURA ON |
| Print Done Sound | `print_done_sound` | DWIN_PRINT_DONE_SOUND | +648 B | +8 B | Standalone SD C13 AURA ON; B3 and LCD sound support |
| Skew Correction | `skew_correction` | SKEW_CORRECTION | +1,400 B | +12 B | Pure C13 AURA ON; LCD Skew menu OFF |

The manual row is excluded from workflow availability. Its cost does not represent a feature removed from upstream Marlin. Dependencies, conditional costs and branch-specific prices remain unchanged. C14 prices are not inferred from C13.
