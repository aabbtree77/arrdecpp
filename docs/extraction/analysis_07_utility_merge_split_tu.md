# Pass — Merge Utility Layer into ARRDE (Split-TU Resolution)

Mechanical merge of `utils/utility.{h,cpp}` into the ARRDE implementation per
prompt.md. The prompt's letter ("non-template definitions → arrde.cpp")
conflicted with its own bit-exact regression requirement; after a full root-
cause investigation, the user approved keeping declarations/templates in
`arrde.h` and placing non-template definitions in a separate
`algorithms/arrde_utils.cpp`. Historical baselines preserved exactly.
Nothing committed or pushed.

## 1. Result

**Regression: BIT-EXACT on both configs.**

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Identical through all checkpoints; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Fully identical incl. final xopt; final f = 2.827507e+03, nfev = 300005. |

## 2. Files changed / deleted / created

| File | Change |
|---|---|
| `algorithms/arrde.h` | 429 → 671 lines: absorbed Windows NOMINMAX guard, all utility declarations and templates (`random_choice<T>`, `findMin`, `findArgMin`, `findArgMax`, `clamp<T>`), doc comments verbatim; added explicit `<random>`, `<numeric>`, `<tuple>` includes; removed `#include "utility.h"` |
| `algorithms/arrde.cpp` | 788 → 787 lines: ARRDE implementation only |
| `algorithms/arrde_utils.cpp` | **New, 195 lines**: thread-local RNG state (`global_seed`, static `rng`), `set_global_seed`, `get_rng`, `rand_gen`, `random_choice(size_t,size_t,bool)`, `rand_int`, `rand_norm`, `rand_cauchy`, `argsort`, `latin_hypercube_sampling`, `random_sampling`, `getMeanStd`, `calcMean`, `calcStdDev`, `enforce_bounds` — all bodies byte-identical to the former utility.cpp |
| `utils/utility.h` | **Deleted** (271 lines) |
| `utils/utility.cpp` | **Deleted** (192 lines); empty `utils/` directory removed |
| `CMakeLists.txt` | sources +`algorithms/arrde_utils.cpp`, −`utils/utility.cpp`; include dir `utils` dropped |

Repository-wide sweep confirms zero remaining references to `utility.h`,
`utility.cpp`, or `utils/`. The test driver needed no changes.

## 3. The TU-layout investigation (why definitions are not in arrde.cpp)

Sequence of evidence:

1. First attempt followed the prompt literally: all non-template utility
   definitions placed at the top of `arrde.cpp`. Transcription was verified
   byte-identical against git HEAD.
2. **Regression appeared**: run.sh output diverged only at the end
   (final f 2.557416e+03 → 2.803111e+03). Trajectories matched through
   nfev = 290018; default-args config remained bit-exact throughout.
3. Instrumented bisect (per-generation traces of Nevals, population size,
   best, spread, phase flags + FNV bit-checksums of fitness vectors):
   - RNG streams and control flow proven identical for ~96% of the run;
   - fitness vectors bit-identical at generation 1, differing from
     generation 2 onward at ulp level while every printed observable stayed
     equal for 200k+ evaluations;
   - an endgame restart/refine threshold decision flipped (generation count
     differs by 2), producing the visibly different final result.
4. Root cause: under `-O3 -march=native`, compiling relocated floating-point
   utilities in the **same translation unit** as their callers enables
   inlining/vectorization across former call boundaries, which changes
   codegen for FP arithmetic. Verified not fixed by `-ffp-contract=off`;
   adding instrumentation itself shifted the pattern (extreme context
   sensitivity). This is compiler-artifact chaos, not algorithmic change.
5. Decisive experiment: moving only the non-template definitions into a
   second translation unit (`arrde_utils.cpp`) restored bit-exact baseline
   reproduction immediately.

Conclusion: preserving the historical translation-unit boundary is required
to preserve the historical numeric trajectory under this build configuration.

## 4. Behavior preservation

- All surviving signatures unchanged; `minion` namespace unchanged.
- All function bodies byte-identical relocations (verified by diff against
  `git show HEAD:utils/utility.*`).
- RNG implementation, state semantics, distributions, seeding, call order:
  untouched.
- Only structural change vs pre-pass layout: declarations moved from
  `utility.h` into `arrde.h`; definitions kept out-of-line in their own TU.

## 5. Build result

`bash build.sh` succeeds with no errors; warnings unchanged from baseline
(pre-existing `-Wreorder` in the ARRDE constructor, sign-compare notes,
CEC warnings).

## 6. Remaining Minion-specific infrastructure (identified, NOT modified)

- The global `minion` namespace itself.
- `MinionFunction` / `MinionResult` naming.
- `Options` / `ConfigValue` variant machinery with verbose `get<T>`
  diagnostics.
- `DefaultSettings` indirection serving a single algorithm.
- `void* data` callback convention on the optimizer API.
- Thread-local RNG globals living in `arrde_utils.cpp`.
- Doc comment stating "Minion assumes multiple initial guesses".

Nothing committed or pushed.
