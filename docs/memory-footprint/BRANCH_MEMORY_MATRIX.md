# Branch Production memory baselines

Matched-source Production and complete GUI-default selections are distinguished explicitly. Pure/EVA matched presets turn four optional menus OFF; Pure GUI defaults retain those menus ON. SD defaults already have them OFF. AURA ON is explicit in every ON case.

| Build | Variant | Flash B | Static RAM B | Flash headroom B | RAM headroom B | Guardrail result | Evidence |
| --- | --- | --- | --- | --- | --- | --- | --- |
| pure-production-off | C13 Pure | 208676 | 17536 | 32496 | 8678 | Within project budget | VERIFIED_REUSE |
| pure-production-on | C13 Pure | 217572 | 18732 | 23600 | 7482 | Within project budget | VERIFIED_REUSE |
| pure-workflow-defaults-off | C13 Pure | 213396 | 17552 | 27776 | 8662 | Within project budget | CURRENT_MEASUREMENT |
| pure-workflow-defaults-on | C13 Pure | 222296 | 18752 | 18876 | 7462 | Within project budget | VERIFIED_REUSE |
| eva-production-off | C13 EVA01 | 208676 | 17536 | 32496 | 8678 | Within project budget | VERIFIED_REUSE |
| eva-production-on | C13 EVA01 | 217564 | 18732 | 23608 | 7482 | Within project budget | VERIFIED_REUSE |
| sd-production-off | C13 SD | 229428 | 22464 | 11744 | 3750 | Within project budget | VERIFIED_REUSE |
| sd-production-on | C13 SD | 238308 | 23660 | 2864 | 2554 | Within project budget | VERIFIED_REUSE |
| sd-production-sound | C13 SD | 238956 | 23668 | 2216 | 2546 | Within project budget | VERIFIED_REUSE |
| legacy-workflow-defaults | C13 legacy | 252260 | 28284 | -11088 | -2070 | Project budget rejected | VERIFIED_REUSE |
| c14-sd-production | C14 SD | 242688 | 22836 | N/A — no C13 policy | N/A — no C13 policy | Board/linker limits passed | VERIFIED_REUSE |
| c14-host-production | C14 host | 246960 | 23188 | N/A — no C13 policy | N/A — no C13 policy | Board/linker limits passed | VERIFIED_REUSE |
| c14-pure-production | C14 Pure | 210888 | 17548 | N/A — no C13 policy | N/A — no C13 policy | Board/linker limits passed | VERIFIED_REUSE |

The legacy default is buildable within its linker limits but rejected by both C13 project guardrails, even without AURA. Legacy AURA is unsupported. C14 rows have no invented C13 guardrail and no AURA. C14 per-feature prices are not inferred from the C13 bars. Every row has full source, MCU target, environment, compiler, inputs, final effective features and artifact provenance in BUILD_PROVENANCE.json.
