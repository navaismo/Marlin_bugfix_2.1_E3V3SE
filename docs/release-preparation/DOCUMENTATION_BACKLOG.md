# README consolidation map and documentation backlog

**Status (2026-12-11): Phase 4A is accepted and finalized on isolated documentation branches.** See the [roadmap](PROJECT_ROADMAP.md) and [maintainer handoff](PHASE4A_HANDOFF.md). Phase 4B and later work remain deferred.

Phase 4A consolidates the main README only. The per-candidate README.before-phase4a.txt is a byte-preserved historical snapshot, not a second set of current instructions. The upstream README suffix is retained verbatim in the main README. No Wiki or Pages page was edited.

## Content map

| Original README location | Current accessible location / treatment | Later destination |
| --- | --- | --- |
| Title, Pages callout, branch introduction | Main README opening; original HTML markers and language references preserved; per-branch identity corrected | Phase 4C guide navigation |
| Why this architecture / How pieces fit / Project structure | Main README architecture, updated shared map and diagrams; full old diagram remains in snapshot | Phase 4B contributor reference |
| Branches | Current seven-variant matrix; deleted legacy branches removed from active choices; full original matrix archived | Phase 4C selection guide |
| Configuration profiles / Enabling features / Common switches | Main README profile workflow, source controls and Phase 3 table; old switch list preserved in snapshot | Phase 4B configuration reference |
| Input shaping / Resonance / Linear Advance | Main README commands and separate conventional FT/AURA behavior; old conflicting defaults and historical K anecdote are archived, not repeated as current policy | Phase 4B calibration reference; Phase 4C practical calibration |
| Guardrails / Merging upstream | Main README reviewed boundaries, derive/check/stale and build rules; exact old commands retained | Phase 4B developer procedure |
| Host integration / M9001 architecture / LCD screens | Main README protocol split, current plugin reference and retained images where present; packet detail remains in existing host docs and snapshot | Phase 4B protocol reference; Phase 4C installation/troubleshooting |
| Preheat / BLV / PLR / Bed MINTEMP | Main README preserves menus, assessment thresholds, timing, safety and persistence scope; detailed recovery/safety files remain linked | Phase 4C regular-user procedures |
| Building / GitHub Actions | Main README has candidate-specific environment/profile and corrected final preset semantics; older step-by-step UI text remains in snapshot | Phase 4C workflow/installation guide |
| Memory budget / Historical renderer and traffic counts | Main README uses final Phase 3 dataset and exact reused charts; old dated numbers remain in snapshot and original reports | Phase 4B evidence curation |
| Further documentation / Credits / Upstream Marlin | Main README navigation, GPL, acknowledgements, original upstream branding/badges and full suffix | Keep accessible; no Phase 4B rewrite of historical attribution |

## Phase 4B — planned, not performed

- Curate extended Wiki/developer references and give current configuration instructions a clear home; retain dated evidence as dated evidence.
- Audit older BUILD_PROFILES.txt SD paragraph that still tells readers to manually uncheck the four menus. The final standalone C13 SD workflow already defaults them OFF. No workflow/default was changed in Phase 4A.
- Audit older c13-cleanup/host-status/release reports for stale “current” timing/default language. Preserve benchmark inputs and historical bytes; annotate their context rather than silently rewriting measurements.
- Reconcile older resonance documents that describe default-ON Pinput with the accepted default-OFF preset policy. The native protocol remains available when selected.
- Check remaining old branch counts in memory/agent notes as historical context, rather than editing Golden reports or treating removed branches as maintained.
- Curate host/firmware protocol version guidance: current plugin main is unified; earlier reports name main_cleanup. Keep the physical-validation scope attached to its original source/version.
- Keep the deferred HostPrint compile guard, probing/Auto Offset algorithms, R89, native MS35774, C14 AURA and memory optimization out of documentation-only work.

## Phase 4C — planned, not performed

- Integrate the AURA user guide into the existing multilingual Pages structure: board/source selection, explicit AURA opt-in, installation, calibration and everyday operation.
- Present the seven current distribution choices with SD/host/protocol differences and the C13 combined/C14 AURA restrictions.
- Explain precompiled Production versus custom/Diagnostic/Development Actions builds and gate failures without inventing downloads or bypasses.
- Keep current published ZIP/theme/embedded-firmware instructions distinct from future AURA artifacts. Explain that host-only still permits SD bootloader updates.
- Link concise LCD, thumbnail, pause/M600, PLR and recovery procedures without duplicating the advanced README.

## Phase 5 — reserved

The dedicated AURA architecture/research/validation article is future work. There is no placeholder hyperlink presented as a published article.

## Open documentation inconsistencies

The original public release note says BINs are inside its theme ZIPs; inspection confirms that. Only the standalone asset list is ZIP-only. Other older docs contain six/four-variant wording, old 15-second M117 descriptions, old Pinput defaults and historical timeout observations. Main README statements are corrected to accepted integration behavior; original reports and Pages/Wiki remain unchanged pending their respective phases. Exact original sections/line numbers and the archive snapshot hash are listed in CONTENT_RELOCATION.json.
