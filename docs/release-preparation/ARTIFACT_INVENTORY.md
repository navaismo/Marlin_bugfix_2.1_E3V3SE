# Existing firmware artifacts and release preparation

This is an inventory of existing files, not a download catalog or release approval. No BIN was generated in Phase 4A. Source refs are accepted Phase 2 candidates including the final Leveling Debug policy; Phase 3 measurements/provenance are reused. The candidate commit map is in SOURCE_BASELINES.json.

## Accepted configuration evidence

| Configuration | Flash B | Static RAM B | Existing BIN / ELF / MAP | Memory eligibility | Publication |
| --- | ---: | ---: | --- | --- | --- |
| pure-production-off | 208676 | 17536 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| pure-production-on | 217572 | 18732 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| eva-production-on | 217564 | 18732 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| sd-production-off | 229428 | 22464 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| sd-production-on | 238308 | 23660 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| sd-production-sound | 238956 | 23668 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| pure-diagnostic-on | 221312 | 19096 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| eva-diagnostic-on | 221304 | 19096 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| sd-diagnostic-on | 242048 | 24024 | All present, hashes verified | Rejected research control | Local evidence; not a new public release |
| c13_octoprint-workflow-defaults | 252260 | 28284 | All present, hashes verified | Rejected research control | Local evidence; not a new public release |
| c14-sd-production | 242688 | 22836 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| c14-host-production | 246960 | 23188 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| c14-pure-production | 210888 | 17548 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| eva-production-off | 208676 | 17536 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| pure-development-pinput | 237972 | 19668 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| c14-sd-diagnostic | 250748 | 22848 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| c14-host-diagnostic | 255028 | 23200 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |
| c14-pure-diagnostic | 218980 | 17560 | All present, hashes verified | Eligible by configured gate | Local evidence; not a new public release |

The full archive audit covers 49 manifest-backed BIN/ELF/MAP sets, including matched feature-cost controls, plus one compile-rejected OctoPrint OFF control with no BIN. It does not make all 49 release candidates. Production Pure/EVA/SD ON and OFF already have source-equivalent artifacts; revised Pure/EVA/SD and C14 Diagnostic links also exist. Memory-rejected controls keep raw research files but their workflow payload is empty. No C14 AURA BIN is nominated. SD+AURA+sound lacks dedicated physical acceptance. The personal EVA01 production baseline and Golden references remain separate, unchanged artifacts.

`ARTIFACT_INVENTORY.json` records filenames, hashes, source commits, eligibility and evidence kind. Original archive locations are retained in the external Phase 4A audit, not exposed as fake repository download links. Original compilation commits can precede the latest policy/docs HEAD: preserved equivalence proofs link unchanged runtime/configuration controls to the accepted candidate. A compilation timestamp, distribution string and Git commit date are different metadata.

## Current public release inspection

The Zelyonaya_1 asset list has two theme ZIP files and no standalone BIN asset. Their contents were downloaded and inspected, rather than inferred from the ZIP names:

| Published ZIP | Nested historical printer firmware | LCD resource |
| --- | --- | --- |
| Eva01_Theme.zip | Eva01_Theme/C13_EVA01.bin | TJC_SET/tjc.tft |
| Octoprint_Theme.zip | Octoprint_Theme/C13_Zel.bin | TJC_SET/tjc.tft |

These are existing C13 pre-AURA bundles. `PUBLIC_RELEASE_ZIP_INVENTORY.json` records their ZIP and nested BIN hashes; the publisher's filenames are not changed. The task's initial assumption that these archives contained only themes is corrected by the actual contents. No archive is relabeled as an AURA build. Tracked FW_HWC13 files remain historical and unchanged; their occurrences are recorded in TRACKED_HISTORICAL_BIN_INVENTORY.json.

## Remaining release preparation

1. Review these documentation candidates without promoting production refs automatically.
2. Choose exact Production feature sets and identify their matching existing manifests/ELFs/BINs; keep AURA source defaults OFF while allowing explicitly selected AURA release builds.
3. Preserve eligibility classifications, source/configuration provenance, authoritative branch version names and hashes when preparing packaging. Existing local artifacts are not newly published downloads.
4. Keep Diagnostic/Development/custom builds in Actions on the eventual promoted source; oversized SD Diagnostic and combined defaults are not normal payloads. No memory override is introduced.
5. Keep the stated physical-acceptance limits and unsupported C14/combined AURA status visible. This checklist does not reopen firmware investigations or impose new printer tests in Phase 4A.
6. Plan Pages user-facing integration in Phase 4C and the technical article in Phase 5 before claiming those resources are available. Release naming, dates, production updates and publication remain separate maintainer decisions.
