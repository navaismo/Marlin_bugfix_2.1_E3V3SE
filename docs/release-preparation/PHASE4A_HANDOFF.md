# Phase 4A maintainer handoff

Status: editorially accepted; documentation finalization completed on 2026-12-11.

| Item | This candidate |
| --- | --- |
| Distribution | `c14_pure_octoprint` |
| Documentation branch | `docs/aura-phase4a-c14-pure` |
| Accepted Phase 2/3 integration base | `aa7f5649161815a1b6d7fda9d891cb2dd769b0d4` |
| Previous documentation HEAD | `aea3283e616679c7ba4d5e4c2fba285c21df4b2e` |
| Final documentation commit | `git log -1 --format=%H` on this candidate after finalization; recorded centrally in the final acceptance matrix |

The [main README](../../README.md), [workflow inventory](../workflow-options.md), [advanced reference](../advanced-reference.md), branding and supporting assets preserve the approved branch-local documentation. Measured feature costs, benchmark datasets, charts, historical snapshots and original upstream README suffix are preserved. The final diff contains documentation only; firmware, configuration defaults, workflows, motion, HAL, AURA, UART and EEPROM are unchanged. No compilation or benchmark rerun is part of this finalization.

The complete final acceptance matrix and checksums are archived under `Artifacts/TMC_Research/AURA_Integration/PRODUCTION_CONSOLIDATION/PHASE_04A_FINALIZATION/`. The earlier README, editorial and cross-branch acceptance packages remain intact. Their original reports and hashes retain the evidence available at their respective review dates.

There is no documentation blocker to Phase 4B scope review. Its work remains unstarted and requires maintainer approval. Existing firmware limitations remain unchanged: C14 AURA is unavailable, C13 combined AURA is unsupported, recorded over-budget combinations are rejected, and untested physical combinations retain their documented validation status. Documentation acceptance does not replace firmware or physical acceptance.

Before an eventual push, perform the separately planned Krasnaya 7 / Belaya 9 / Zelyonaya 2 identity bump and synchronize README identity tables with `Version.h`; preserve EVA01's separate identity. No version bump is included in this documentation-only commit.

See the [roadmap](PROJECT_ROADMAP.md) and [content map/backlog](DOCUMENTATION_BACKLOG.md). Stop after Phase 4A: no production promotion, merge, push, release, Wiki or Pages publication, or start of Phase 4B is authorized here.
