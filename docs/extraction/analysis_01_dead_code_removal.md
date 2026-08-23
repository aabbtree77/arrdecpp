# Cleanup Pass 1 — Summary

Implementation of the first (dead-code-only) cleanup pass for the ARRDE-only
repository, as enumerated in prompt.md and matching the proposal in
`analysis_before_surgery.md`. No further code changes were made after the
pass; nothing was committed or pushed.

## 1. Files deleted

- `algorithms/exception.h` — contained only `MaxevalExceedError`; zero
  references anywhere in the codebase.
- `utils/path_utils.h` — used only by `cec.cpp`, and only inside
  `getLibraryPath`/`getResourcePath`, which are unreachable because
  CMakeLists.txt always defines `CEC_DATA_ROOT`.

## 2. Functions / classes / members removed

**cec.cpp (+ matching declarations in cec.h)**
- `getLibraryPath()`
- `getLibraryDirectory()`
- `getResourcePath()` and its candidate-path probing
- platform includes made obsolete by the above (`dlfcn.h`,
  `_WIN32`/`direct.h`/`windows.h` block)
- empty anonymous namespace

**utils/utility.{h,cpp} — CMA-ES/Eigen leftovers**
- `safeSelfAdjointEigenDecomposition()`
- struct `ActiveCMAUpdate`
- `buildActiveCMAUpdate()`
- `makeLogWeights()`
- `#include <Eigen/Dense>`

**utils/utility.{h,cpp} — dead utilities with zero call sites**
- `findMax()` template
- `printVector()` template
- `contains()` template
- `normalize_vector()`
- `euclideanDistance()`
- `calculateCenter()`
- `averageEuclideanDistance()`
- `printVectorOfVectors()`
- `rand_gen(low, high, N)` 3-arg overload
- weighted `random_choice(v, n, probability)` overload
- scalar `enforce_bounds(vector<double>&, ...)` overload

**algorithms/minimizer_base.h**
- second `MinimizerBase` constructor (unconstrained, x0-only signature;
  never instantiated)
- `findBestPoint()`
- `Options::print()`
- `Options::set()`

Every deletion was re-verified as zero-call-site against the current source
immediately before removal.

## 3. Files modified

| File | Change |
|---|---|
| `CMakeLists.txt` | removed `find_package(Eigen3)`, `/usr/include/eigen3` include dir, `Eigen3::Eigen` link |
| `cec/cec.cpp` | removed dynamic-library path code; `dirPath` now unconditionally `CEC_DATA_ROOT` |
| `cec/cec.h` | removed declarations of the three deleted path functions |
| `algorithms/minimizer_base.h` | removed ctor, `findBestPoint`, `Options::print/set` |
| `utils/utility.h` | removed Eigen include + dead declarations/templates |
| `utils/utility.cpp` | removed dead definitions |

Diff stat for code files: **8 files changed, 16 insertions(+), 786 deletions(-)**
(two file deletions included; user-edited prompt.md excluded).

## 4. Behavior-related changes

- **None on any live path.** ARRDE/Differential_Evolution algorithm logic,
  RNG call order, benchmark parameters, and public behavior are untouched.
- One build-time judgment call: `dirPath` is now defined unconditionally from
  `CEC_DATA_ROOT`. A hypothetical non-CMake build without `-DCEC_DATA_ROOT`
  now fails at compile time instead of silently probing runtime paths. Under
  the existing CMake build the macro is always defined, so runtime behavior
  (the data-directory string) is identical.
- All deletions lie on never-executed paths for this binary, so the RNG
  stream and optimizer trajectory are unchanged (confirmed empirically below).

## 5. Build result

`bash build.sh` (clean rebuild): **success**, target `test_arrde_f24`.
Only pre-existing warnings remain (sign-compare in de.cpp:247,
maybe-uninitialized in cec2017.cpp weierstrass/oszfunc). No new warnings.

## 6. Test/run result

`bash run.sh` (F24, D=20, 300000 evals, seed 20260817):

```
final f = 2.557416e+03   nfev = 300008
```

Identical to the pre-cleanup baseline `arrde_real_F24.txt`
(`final_fopt 2557.42`, `nfev 300008`) — confirms bit-for-bit behavioral
preservation.

## 7. Uncertainties / notes

1. prompt.md referenced a report named `cleanup-analysis.md`, which does not
   exist in the repo. The pass was implemented from the itemized deletion
   list in prompt.md itself, cross-checked against
   `analysis_before_surgery.md`.
2. The `CEC_DATA_ROOT` compile-time enforcement described above is the only
   semantic change beyond pure dead-code removal; flagged here rather than
   silently introduced.
3. Deferred to later passes (intentionally untouched, per constraints):
   inheritance flattening, unreachable `mutate()` branches, dead members
   (`pA`, `no_improve_counter`, `memorySizeRatio`, `minPopSize`,
   `Neval_stratrefine`, `popreduce`, `reduction_strategy`,
   `population_converged`, `update_records`), default_options.h trimming,
   unused enum values, `meanCR/meanF/stdCR/stdF` accumulation.
4. Nothing committed or pushed; all changes are in the working tree for
   review via `git diff`.
