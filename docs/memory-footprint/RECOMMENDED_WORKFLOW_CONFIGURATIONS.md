# Revised workflow selections

Use Production for everyday printing; AURA remains opt-in. Diagnostic now excludes extended Leveling Debug in all variants. Remove the retired `leveling_debug` field from API/CLI workflow payloads; new dispatches reject that obsolete input. No other existing input names, defaults, semantics or capabilities change. The four standalone C13 SD menu defaults remain OFF.

| Configuration | Profile | Flash B | Static RAM B | Result | Exact selections |
| --- | --- | --- | --- | --- | --- |
| c14-host-diagnostic | Diagnostic | 255028 | 23200 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-host-diagnostic.json) |
| c14-host-production | Production | 246960 | 23188 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-host-production.json) |
| c14-pure-diagnostic | Diagnostic | 218980 | 17560 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-pure-diagnostic.json) |
| c14-pure-production | Production | 210888 | 17548 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-pure-production.json) |
| c14-sd-diagnostic | Diagnostic | 250748 | 22848 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-sd-diagnostic.json) |
| c14-sd-production | Production | 242688 | 22836 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/c14-sd-production.json) |
| eva-diagnostic-on | Diagnostic | 221304 | 19096 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/eva-diagnostic-on.json) |
| eva-production-off | Production | 208676 | 17536 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/eva-production-off.json) |
| eva-production-on | Production | 217564 | 18732 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/eva-production-on.json) |
| legacy-diagnostic | Diagnostic | 260248 | 28296 | Rejected by unchanged C13 project budgets | [Complete inputs](workflow-configurations/legacy-diagnostic.json) |
| legacy-workflow-defaults | Production | 252260 | 28284 | Rejected by unchanged C13 project budgets | [Complete inputs](workflow-configurations/legacy-workflow-defaults.json) |
| pure-development-pinput | Development | 237972 | 19668 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-development-pinput.json) |
| pure-diagnostic-on | Diagnostic | 221312 | 19096 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-diagnostic-on.json) |
| pure-production-off | Production | 208676 | 17536 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-production-off.json) |
| pure-production-on | Production | 217572 | 18732 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-production-on.json) |
| pure-workflow-defaults-off | Production | 213396 | 17552 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-workflow-defaults-off.json) |
| pure-workflow-defaults-on | Production | 222296 | 18752 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/pure-workflow-defaults-on.json) |
| sd-diagnostic-on | Diagnostic | 242048 | 24024 | Rejected by unchanged C13 project budgets | [Complete inputs](workflow-configurations/sd-diagnostic-on.json) |
| sd-overbudget-options | Production | 254928 | 24664 | Rejected by unchanged C13 project budgets | [Complete inputs](workflow-configurations/sd-overbudget-options.json) |
| sd-production-off | Production | 229428 | 22464 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/sd-production-off.json) |
| sd-production-on | Production | 238308 | 23660 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/sd-production-on.json) |
| sd-production-sound | Production | 238956 | 23668 | Within existing limits; no new physical validation | [Complete inputs](workflow-configurations/sd-production-sound.json) |

SD Diagnostic remains rejected rather than silently disabling another feature. Manual upstream Leveling Debug remains available by defining DEBUG_LEVELING_FEATURE in Configuration.h for a direct source build. This is not a workflow feature or a new budget override. The existing distinction between recommendations, physical limits and freedom to experiment remains in README_MEMORY_SECTION.md.
