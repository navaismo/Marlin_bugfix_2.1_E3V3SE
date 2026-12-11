# Measurement methodology

Flash is `.text + .rodata + .data`; static RAM is `.data + .bss`, using the existing ARM `size -A` / manifest accounting. BIN file length, vector padding and debug sections are not substituted for linked Flash. The project guardrails remain 241172 Flash /26214 static RAM bytes on C13; C14 gets no inferred equivalent.

The frozen Phase 2 HEADs are recorded before new work. New controls run in independent worktrees, using identical source, toolchain, resolved local dependencies and controlled compilation metadata. Only the selected feature and mandatory dependencies differ. Feature cost is the ON total minus the OFF total, even when a reference already has the feature ON and the new control disables it. AURA includes its existing driver/debug/timing policy. FT, driver debug and legacy shaping use AURA OFF contexts. No FT-only/Standard-removal optimization is introduced.

Every reused link is independently checked against the accepted HEAD: runtime/build tree equality; resolver reconstruction matching exact Configuration header hashes; full final GCC MarlinConfig.h macro equality; GCC-expanded defaults; ELF `size -A` section equality and original BIN SHA256. The original compiler source commit remains authoritative; the accepted equivalent HEAD is recorded separately. Reuse is labeled VERIFIED_REUSE, not falsely dated as a new compile. Early dependency-scan macros are never used as final feature evidence.

The manifests retain exact requests, final features, compiler/core/library versions, source revisions and artifact hashes. Normal source-distribution metadata remains separate from actual compilation date. SOURCE_DATE_EPOCH is explicitly recorded for byte-equivalent comparisons. No historical compilation date is hardcoded into source.

A deliberate unmatched or failed compile provides no numeric cost. Unsupported options are N/A; unavailable pairs are UNMEASURED, never zero. A zero value is reported only when the matched pair proves it. Negative deltas are valid. Shared libraries, garbage collection, conditional compilation and alignment can make costs context-dependent and non-additive. The existing toolchain uses its recorded flags; no LTO or optimization flags are changed for measurements.

Measurements establish linked/static footprints. They do not establish peak stack, heap, ISR nesting, timing overhead, power-loss behavior, physical print quality or runtime stability. Optional EEPROM differences belong to those existing feature selections, not a Phase 3 schema change. No printer is flashed and no new physical test is claimed.

Reproduction: scripts/reproduce_measurements.py accepts explicit repository, workspace, output, PlatformIO core, dependency and Phase 2 evidence paths; --dry-run validates inputs without building. Exact executed build/configuration commands are also retained per build. Run dataset.py, documents.py and charts.py to regenerate artifacts from recorded measurements. The original live workspace is preserved under ExperimentalPatches/aura_production_phase3. Original artifact directories must never be overwritten.

## Final Leveling Debug policy adjustment

Only 11 targeted Diagnostic links are rebuilt: C13 Pure/EVA/SD after-policy, plus before/after legacy and three C14 targets. Existing C13 before measurements are reused with source equivalence. Fifteen unchanged Production/Development/manual controls are verified by exact header SHA256 and full final GCC macro equivalence; no full feature matrix is repeated. Original Phase 3 inputs, measurements, source commits, charts and checksums remain immutable in the parent package. This directory supersedes its current workflow inventory, Diagnostic totals and publication fragments.
