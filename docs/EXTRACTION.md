# ARRDE Extraction History

This document summarizes how the standalone ARRDE library was extracted,
cleaned, and validated. Per-pass instructions and full analysis reports are
archived in [`docs/extraction/`](extraction/).

## Origin

ARRDE was originally developed by Khoirul Faiq Muzakka inside **Minion**, a
much larger optimization framework containing many algorithms, a base-class
hierarchy (`MinimizerBase`, `Differential_Evolution`), configuration
machinery, and utility layers. The goal of the extraction was to produce a
minimal, standalone, single-optimizer C++17 library that preserves ARRDE's
numerical behavior exactly.

## Extraction goals

In priority order:

1. Preserve optimizer behavior.
2. Reduce complexity and dead code.
3. Improve readability.
4. Remove historical remnants of the Minion framework (base classes,
   configuration machinery, unused utilities).
5. Reduce file count and abstractions.

## Validation methodology

Every pass followed the same discipline:

1. **Behavior-preserving edits only.** No changes to formulas, RNG
   implementation, RNG call order, floating-point expressions, evaluation
   order, budget accounting, or callback semantics.
2. **Deterministic regression after every pass.** Two fixed configurations
   were compared byte-for-byte against recorded baselines:
   - `run.sh`: F24, D=20, 300000 evaluations, seed 20260817;
   - default driver invocation: F24, D=30, 300000 evaluations, seed 42.
   The only permitted difference between runs is wall-clock time.
3. **Evidence-based deletion.** Code was removed only with repository-wide
   reference analysis proving it unreachable or unused.

The regression gate caught exactly one non-obvious hazard during the whole
effort (see stage 7).

## Stages

| # | Stage | Prompt | Report |
|---|---|---|---|
| 0 | Pre-surgery inventory of the Minion-derived repo | — | [analysis_00](extraction/analysis_00_before_surgery.md) |
| 1 | Initial cleanup analysis (read-only) | [prompt_00](extraction/prompt_00_initial_analysis.md) | — |
| 2 | Dead-code removal in the DE implementation (~620 lines: unreachable mutation strategies, dead members, unused options) | [prompt_01](extraction/prompt_01_dead_code_pass.md), [prompt_02](extraction/prompt_02_first_cleanup_execution.md) | [analysis_01](extraction/analysis_01_dead_code_removal.md) |
| 3 | Post-cleanup inventory | [prompt_03](extraction/prompt_03_save_summary.md), [prompt_04](extraction/prompt_04_de_analysis.md) | [analysis_02](extraction/analysis_02_post_cleanup_inventory.md) |
| 4 | Flattening `Differential_Evolution` into ARRDE; removal of all virtual hooks | [prompt_05](extraction/prompt_05_post_cleanup_inventory.md), [prompt_06](extraction/prompt_06_de_flattening.md) | [analysis_03](extraction/analysis_03_de_flattening.md) |
| 5 | Reduction of `MinimizerBase` (maxiters machinery, dead enum values, stream operators); −143 lines | [prompt_07](extraction/prompt_07_minimizerbase_reduction.md) | [analysis_04](extraction/analysis_04_minimizerbase_reduction.md) |
| 6 | Flattening `MinimizerBase` into ARRDE — optimizer becomes a standalone class | [prompt_08](extraction/prompt_08_minimizerbase_flattening.md) | [analysis_05](extraction/analysis_05_minimizerbase_flattening.md) |
| 7 | Utility audit: repository-wide reference analysis; one symbol removed (`global_seed` extern declaration) | [prompt_09](extraction/prompt_09_utility_audit.md) | [analysis_06](extraction/analysis_06_utility_audit.md) |
| 8 | Utility merge with split translation units (see below) | [prompt_10](extraction/prompt_10_utility_merge.md) | [analysis_07](extraction/analysis_07_utility_merge_split_tu.md) |
| 9 | Public API audit identifying remaining Minion-derived identifiers | [prompt_11](extraction/prompt_11_api_audit.md) | [analysis_08](extraction/analysis_08_api_audit.md) |
| 10 | API identity cleanup: renames, visibility, comment purge | [prompt_12](extraction/prompt_12_api_identity_cleanup.md) | [analysis_09](extraction/analysis_09_api_identity_cleanup.md) |
| 11 | Repository polish: README, docs/ archive reorganization | [prompt_13](extraction/prompt_13_final_polish.md) | [analysis_10](extraction/analysis_10_repository_polish.md) |
| 12 | Zero-warning build and release documentation | [prompt_14](extraction/prompt_14_zero_warning_build.md) | this file |

## The translation-unit boundary finding

During stage 8, moving the utility function definitions into
`algorithms/arrde.cpp` — a byte-identical relocation — broke bit-exact
regression on one configuration: trajectories matched through ~96% of the
run and then diverged at the endgame.

Instrumented comparison (per-generation traces plus FNV bit-checksums of
fitness vectors) proved that RNG streams and control flow were identical,
but ulp-level floating-point differences appeared from generation ~2 onward.
Under `-O3 -march=native`, compiling the relocated FP code in the same
translation unit as its callers enables inlining/vectorization across former
call boundaries, which changes codegen; the resulting sub-ulp noise flipped a
threshold decision near termination.

Resolution: declarations/templates live in `arrde.h`; non-template utility
definitions are compiled separately in `algorithms/arrde_utils.cpp`. This
preserves the translation-unit boundary that produced the historical results
and restores exact baseline reproduction. The boundary must not be collapsed
if bit-exact regression matters.

## Final architecture

```
namespace arrde
├── types            ConfigValue · TerminationStatus · Result · Options · ObjectiveFunction
├── class ARRDE      public: constructor + optimize(); everything else private
└── free functions   seeding/RNG, sampling, selection/sorting, statistics,
                     bound enforcement (declarations + templates in arrde.h,
                     non-template definitions in arrde_utils.cpp)
```

Public interface after cleanup: construct an `ARRDE` with an objective,
bounds, optional guesses/data/callback/budget/seed/options, call
`optimize()`, receive a `Result`. Option keys: `population_size`,
`bound_strategy`.

## Repository layout

The full file tree is in the README. The structure relevant to the
translation-unit finding is:

- `algorithms/arrde.h` — public types, `ARRDE` class, utility declarations
  and templates;
- `algorithms/arrde.cpp` — optimizer implementation (one translation unit);
- `algorithms/arrde_utils.cpp` — non-template utility definitions
  (deliberately a separate translation unit, see above);
- `cec/`, `test_arrde_f24.cpp` — benchmark harness, not part of the library.

## Stage 12 notes

The final pass eliminated all compiler warnings (`-Wall`: constructor
initialization order, ignored `fscanf` return values now checked with
exceptions, sign-compare loop indices changed to unsigned, unused variables
removed, two theoretically uninitialized locals initialized) and completed
the documentation (Origin and Development sections in the README; this
report expanded). No floating-point expressions, RNG calls, evaluation
order, or translation-unit layout were touched; both regressions remained
bit-exact.

## Browsing the extraction history

Each stage was committed separately, so the evolution can be inspected with
plain git commands:

```bash
# chronological overview of the whole extraction
git log --oneline --graph --decorate

# what a single pass changed
git show <commit>

# compare any two stages, e.g. before/after the DE flattening
git diff <commit1> <commit2>
```

The archived prompts and analysis reports under
[`docs/extraction/`](extraction/) document the intent behind each commit.

## Archive notes

- `analysis_00_before_surgery_duplicate.md` is a byte-identical duplicate of
  `analysis_00_before_surgery.md`, retained during archiving.
- `NEXT_SESSION_session_notes.md` contains working-session notes from the
  early passes.
- `AGENTS_default.md` is the pre-customization agent instruction file kept
  for reference.
- Original numeric filenames (e.g. `prompt_history_N.md`) were renamed to
  descriptive names; the mapping above links each stage to its archived
  documents.
