# Revised build profile matrix

Production and Development defaults are unchanged. Diagnostic now enables applicable AURA counters and driver debugging while keeping extended Leveling Debug OFF. AURA diagnostics, native resonance and Pinput remain selectable with their original constraints. Leveling Debug has no workflow selector in any profile.

| Variant | Before Flash B | After Flash B | Delta Flash B | Before RAM B | After RAM B | Delta RAM B | Current result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| pure | 231876 | 221312 | -10564 | 19124 | 19096 | -28 | Within C13 project budgets |
| eva | 231876 | 221304 | -10572 | 19124 | 19096 | -28 | Within C13 project budgets |
| sd | 252504 | 242048 | -10456 | 24048 | 24024 | -24 | Blocked by C13 project budgets |
| legacy | 270788 | 260248 | -10540 | 28324 | 28296 | -28 | Blocked by C13 project budgets |
| c14_sd | 261708 | 250748 | -10960 | 22888 | 22848 | -40 | Existing C14 board/linker checks pass |
| c14_host | 266028 | 255028 | -11000 | 23240 | 23200 | -40 | Existing C14 board/linker checks pass |
| c14_pure | 230036 | 218980 | -11056 | 17592 | 17560 | -32 | Existing C14 board/linker checks pass |

C13 SD Diagnostic remains above the Flash recommendation by 876 B; no optimization or budget adjustment is attempted. C13 legacy Diagnostic remains a rejected control. C14 receives no C13 budget and no AURA support. These are compilation/link results, not new physical acceptance. Production and the representative Development configuration are verified equivalent in PRODUCTION_AND_MANUAL_EQUIVALENCE.json.
