# Cleanup Pass — Unreachable DE Code (ARRDE-only)

Analysis of the `Differential_Evolution` implementation to identify code that is
impossible to execute when ARRDE is the only optimizer remaining, as specified
in prompt.md. No commits or pushes were made. Net result: **−620 lines**.

## 1. Files deleted

None.

## 2. Functions / classes / members removed

### algorithms/de.cpp

| Item removed | Reason it is unreachable |
|---|---|
| Mutation branches: `best1bin/exp`, `rand1bin/rand1exp`, `current_to_best1bin/exp`, `current_to_pbest1bin/exp`, `current_to_pbest_AW_1bin/exp` | ARRDE::initialize hardcodes `mutation_strategy = "current_to_pbest_A_1bin"`; the base initialize that parsed strategy options never runs |
| `Differential_Evolution::initialize()` | ARRDE overrides it and is the only concrete class; the base body can never execute |
| Base `Differential_Evolution::adaptParameters()` | Virtual dispatch always resolves to `ARRDE::adaptParameters`; the base body only pushed to the dead stats vectors |
| `_crossover_exp()` | Only called by `crossover()` for `*exp*` strategies, which cannot occur |
| Strategy-dispatch `if/else` chain in `crossover()` (incl. throw) | Strategy always contains `"bin"`; now delegates directly to `_crossover_bin` |
| Dead prelude in `mutate()` (`sorted_indices = argsort(...)`, `best_idx`, `best`) | Only used by removed best-based strategies; consumed no RNG |
| `no_improve_counter` increment/reset in `optimize()` | Counter written but never read |
| `if (support_tol && check_convergence(...))` block in `optimize()` | `support_tol` was always false for ARRDE |

### algorithms/de.h

| Item removed | Reason it is unreachable |
|---|---|
| Member `double pA` | Never referenced anywhere after construction |
| Member `double Fw` | Only read by the removed AW-branch; ARRDE set it to 1.0 and nothing read it |
| Members `meanCR`, `meanF`, `stdCR`, `stdF` | push_back-only; never read |
| Member `size_t no_improve_counter` | Written in optimize(), never read |
| Member `bool support_tol` | Only read in the removed convergence guard |
| Decl: `_crossover_exp` | Method deleted |
| Decl: `initialize()` override | Definition deleted; class inherits throwing base default |
| Body of virtual `adaptParameters()` | Kept as an empty virtual hook (`{}`) to preserve the hook architecture; ARRDE still overrides |

### algorithms/minimizer_base.h

| Item removed | Reason it is unreachable |
|---|---|
| `getXTolerance()`, `getFTolerance()` | Only called by `configureConvergenceTolerances`, whose only call site was the deleted DE::initialize |
| `configureConvergenceTolerances()` | Call sites: deleted DE::initialize only |
| `maxCoordinateSpread()`, `relativeFitnessDiversity()` | Only called by `check_convergence` |
| `check_convergence()` | Only called under `support_tol &&` (always false) |
| Members `xTol`, `fTol` | Only written by removed tolerance config; only read by removed convergence check |
| `getBestSoFar()` | Zero callers anywhere in the repository |

### algorithms/arrde.h / arrde.cpp

| Item removed | Reason it is unreachable |
|---|---|
| Member `double memorySizeRatio=2.0` | Declared, never read or written |
| Member `int minPopSize` (+ assignment in initialize) | Assigned, never read |
| Member `size_t Neval_stratrefine=0` | Declared, never touched |
| Member `std::string reduction_strategy` (+ `"custom"` assignment) | Assigned, never read |
| Member `bool popreduce` | Declared, never touched |
| Member `bool population_converged` | Declared, never touched |
| Member `bool update_records` | Declared, never touched |
| Constructor statement `support_tol=false;` | Flag member deleted (was always false, gated only dead code) |

### algorithms/default_options.h

| Item removed | Reason it is unreachable |
|---|---|
| Default presets for 24 unused optimizers (LSHADE, JADE, j2020, NLSHADE_*, LSRTDE, RDEX, jSO, IMODE, AGSK, ABC, PSO*, CMAES*, DA, NelderMead, L_BFGS*) | Only `getDefaultSettings("ARRDE")` is referenced after DE::initialize removal |
| `normalizeName()`, `canonicalAlgoName()`, alias table, `algoToSettingsMap` | Served only the deleted presets |
| Includes `<any>`, `<algorithm>`, `<cctype>`, `<cmath>` | Obsolete after the above |

## 3. Files modified

- `algorithms/de.cpp`
- `algorithms/de.h`
- `algorithms/minimizer_base.h`
- `algorithms/arrde.h`
- `algorithms/arrde.cpp`
- `algorithms/default_options.h`

No other files touched. `utils/` and `cec/` left as-is (out of scope:
prompt scoped the analysis to the Differential_Evolution implementation).

## 4. Behavior-related changes

None intended. Preservation arguments:

| Guarantee | How preserved |
|---|---|
| Identical RNG sequence | Removed `argsort(fitness)` / `findArgMin` calls in `mutate()` consume no randomness. Draw order inside the surviving branch unchanged: pbest selection → r1 → r2. All removed branches drew different amounts of randomness but were never taken. |
| Identical floating-point operations | The kept mutation loop and `_crossover_bin` bodies are byte-identical to before; `crossover()` now calls `_crossover_bin` directly instead of via a string test that always matched. |
| Identical public API | `ARRDE` constructor signature, `optimize()`, `MinionResult`, `Options`, `ConfigValue`, `DefaultSettings::getDefaultSettings(algo)` signatures unchanged. `adaptParameters` remains virtual with an empty default. |
| Identical algorithm behavior | All deletions are provably non-executing for ARRDE (dead branches, write-only state, guards that always evaluate false). |

One intentional API narrowing (flagged, not a behavior change): the
`Differential_Evolution` class can no longer be instantiated as a standalone
generic DE optimizer, since its option-parsing `initialize()` was deleted and
it now inherits the throwing `MinimizerBase::initialize`. This matches the
repository constraint "ARRDE is the only optimizer".

## 5. Build result

`bash build.sh` succeeds. No errors; no new warnings from the edited files
(pre-existing `-Wreorder` warnings in minimizer_base.h ctor and sign-compare
warnings in de.cpp/arrde.cpp/utility.cpp are unchanged from baseline).

## 6. Test/run result

Two configurations compared against baselines captured **before** the edits:

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Full 32-line progress trajectory identical; final `f = 2.557416e+03`, nfev = 300008. Only difference: wall-clock time line. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Output bit-identical including all progress lines, final f = 2.827507e+03, nfev = 300005, and full 30-dim `xopt` vector. |

## 7. Uncertainties

- `first_run_archive_max_size` (arrde.h): it *is* read (in
  `addToFirstRunArchive`) but is never assigned anything except its default 0,
  which makes the trimming path dead. Left in place because it satisfies
  "read" per the stated criteria; removing it would also require touching
  live code paths.
- Options class helpers (`Options::get<T>(key)` single-arg overload,
  `getSilent`) retained even though some may have no remaining callers;
  they are small generic configuration infrastructure rather than
  optimizer-specific dead weight.
- Unused enum values (`Stagnated`, `NumericalError`, `InvalidInput`) retained:
  part of the public `TerminationStatus` vocabulary handled by
  `terminationStatusToString`.
- Stale comment in de.h ("these objects must be updated in init and adapt
  parameters") left untouched — cosmetic only.

No further changes made after verification. Nothing committed or pushed.
