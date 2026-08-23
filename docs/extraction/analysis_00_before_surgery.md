# ARRDE Dependency Inventory & Deletion Proposal

Analysis of the repository for the ARRDE-only cleanup.
Scope: trace every file, class, function and utility required to compile and
run ARRDE (`test_arrde_f24`), identify code belonging to other optimizers,
and propose a justified deletion list. No files were modified as part of this
analysis; this document is a proposal only.

## 1. Files required by ARRDE

| File | Role | Verdict |
|---|---|---|
| `algorithms/arrde.{h,cpp}` | ARRDE itself | required |
| `algorithms/de.{h,cpp}` | base class `Differential_Evolution` + optimize loop | required |
| `algorithms/minimizer_base.h` | base class + `MinionResult`, `Options`, `ConfigValue`, `TerminationStatus` | required (trimmable) |
| `algorithms/default_options.h` | default option presets (only ARRDE/DE entries read) | required (trimmable) |
| `utils/utility.{h,cpp}` | RNG, sampling, stats, bounds enforcement | required |
| `cec/cec.{h,cpp}`, `cec/cec2017.{h,cpp}` | benchmark harness used by `test_arrde_f24.cpp` | required |
| `utils/path_utils.h` | included only by `cec.cpp` | not required (see deletion list) |
| `test_arrde_f24.cpp`, `CMakeLists.txt`, `build.sh`, `run.sh`, `get_cec2017.sh`, `cec_input_data/` | driver/build/data | required |

## 2. Classes required

- `ARRDE` (arrde.h)
- `Differential_Evolution` (de.h) — provides population/fitness/archive state,
  `optimize()` loop, `mutate`, `_crossover_bin`, `init`, `doDE_operation`
- `MinimizerBase` (minimizer_base.h) — ctor validation, seeding, best-so-far
  tracking, callback handling
- `Options`, `MinionResult`, `ConfigValue`, `TerminationStatus`,
  `DefaultSettings`
- Harness side: `CEC2017Functions`, `CECBase`

## 3. Functions required by ARRDE (per file)

**From utility (all call sites verified):**

- RNG: `set_global_seed`, `get_rng`, `rand_gen(low,high)` (2-arg), `rand_int`,
  `rand_norm`, `rand_cauchy`
- Selection: `random_choice(v,n,replace)`, `random_choice(N,n,replace)`,
  `argsort`, `findArgMin`, `findArgMax`, `findMin`
- Sampling: `latin_hypercube_sampling` (`useLatin=true`), `random_sampling`
- Stats: `calcMean`, `calcStdDev`, and their helper `getMeanStd`
- Bounds: `enforce_bounds(vector<vector<double>>,...)` (de.cpp:240)
- Template: `clamp` (used by enforce_bounds "clip" branch)

**From MinimizerBase:** ctor (validation + seeding + `getMaxIterations`),
`resetBestSoFar`, `updateBestSoFar`, `finalizeBestSoFar`,
`shouldStopFromCallback`, `reachedMaxIterations`, virtuals
`optimize`/`initialize`.

**From Differential_Evolution:** `initialize` is **overridden** by ARRDE and
never invoked; everything else is live: `init`, `adaptParameters`
(overridden by ARRDE), `doDE_operation`, `mutate`, `crossover` →
`_crossover_bin` only, the selection loop in `optimize`, `onBestUpdated` hook.

## 4–5. CEC dependencies

`cec2017.cpp` needs: `dirPath` (= `CEC_DATA_ROOT` compile definition),
thread_local globals `OShift/M/y/z/x_bound/SS/ini_flag/n_flag/func_flag`,
`resetThreadLocalCECState`, instance counting in the `CECBase` destructor.
It does **not** need `getResourcePath` / `getLibraryPath` /
`getLibraryDirectory` at runtime — those are only reachable when
`CEC_DATA_ROOT` is undefined, which CMakeLists never allows.

## 6. Inherited dependencies actually consumed

- State: `population`, `fitness`, `archive`, `archive_fitness`,
  `trial_fitness`, `fitness_before`, `F`, `CR`, `p`, `mutation_strategy`,
  `sorted_indices`, `useLatin`, `support_tol` (false for ARRDE),
  `populationSize`, `Nevals`, `best`, `best_fitness`,
  `meanCR/meanF/stdCR/stdF`, `no_improve_counter` (write-only)
- Hooks: `onBestUpdated` (drives first-run archive), `postEvaluation` (no-op)

## 7. Code belonging exclusively to other optimizers

- CMA-ES: `safeSelfAdjointEigenDecomposition`, `ActiveCMAUpdate`,
  `buildActiveCMAUpdate`, `makeLogWeights` (utility.h/cpp) — zero call sites.
- Other DE variants' options: 20 of 22 `default_settings_*` maps and alias
  entries in default_options.h.
- Other optimizers' statuses/options plumbing: unused enum values,
  `x_tol/f_tol` machinery (ARRDE hard-codes its own tolerances).
- DE strategies unreachable for ARRDE: every `mutate()` branch except
  `current_to_pbest_A_1bin/_exp`, `_crossover_exp`, `Fw` scaling (AW variant).

## 8. Eigen dependencies

Only the four CMA-ES helpers above include/use `<Eigen/Dense>`. Nothing else
references Eigen. Removing them removes `find_package(Eigen3)`,
`/usr/include/eigen3`, and `Eigen3::Eigen` from CMakeLists entirely. This
contradicts AGENTS.md's note "Eigen is currently required because of legacy
utilities" — that note becomes obsolete after cleanup.

## 9. Suspicious or ambiguous code

1. `maxRestart` declared `double` but assigned ints; comparison
   `Nrestart < maxRestart` promotes to double — keep types as-is.
2. `archive_fitness.push_back(fitness_before[i])` (de.cpp:251) stores the
   *old* fitness, not trial fitness — looks odd but must be preserved.
3. `first_run_archive_max_size = 0` makes trimming in `addToFirstRunArchive`
   unreachable.
4. `meanCR/meanF/stdCR/stdF` grow unboundedly every generation, never read —
   vestigial but written on live paths; removal changes nothing observable
   except memory growth.
5. `Fw=1.0` set by ARRDE::initialize but only used by the AW strategy ARRDE
   never selects.
6. `pA`, `memorySizeRatio`, `minPopSize`, `Neval_stratrefine`, `popreduce`,
   `reduction_strategy`, `population_converged`, `update_records` —
   write-only members.
7. `std::clamp` (arrde.cpp:32) vs minion `clamp` template — same semantics,
   different implementations; don't conflate during merge.
8. `Options::get(key, default)` prints a warning when a key is missing; the
   defaults map currently suppresses it — keep behavior if merging Options.

## Proposed deletion list (with safety rationale)

| # | Deletion | Why safe |
|---|---|---|
| 1 | `utils/path_utils.h` + `getLibraryPath/getLibraryDirectory/getResourcePath` + dlfcn includes in cec.cpp | Only referenced under the `#else` of `#ifdef CEC_DATA_ROOT`; CMake always defines `CEC_DATA_ROOT`. Runtime path identical. |
| 2 | `algorithms/exception.h` | `MaxevalExceedError` has zero references anywhere. |
| 3 | `safeSelfAdjointEigenDecomposition`, `ActiveCMAUpdate`, `buildActiveCMAUpdate`, `makeLogWeights`, `<Eigen/Dense>` include | Zero call sites outside utility.h/cpp themselves; enables dropping Eigen from CMake. No RNG involvement. |
| 4 | Utility functions: `findMax`, `printVector`, `contains`, `normalize_vector`, `euclideanDistance`, `calculateCenter`, `averageEuclideanDistance`, `printVectorOfVectors` | Zero call sites; templates never instantiated; no side effects. |
| 5 | `rand_gen(low,high,N)` 3-arg overload | Never called. |
| 6 | Weighted `random_choice(v,n,probability)` | Never called. |
| 7 | Scalar `enforce_bounds(vector<double>&,...)` overload | Never called (only de.cpp:240 uses the vector-of-vectors one). |
| 8 | MinimizerBase 2nd constructor | Never instantiated; ARRDE uses the bounds ctor chain. |
| 9 | `findBestPoint` | Never called. |
| 10 | `getXTolerance`, `getFTolerance`, `configureConvergenceTolerances`, `maxCoordinateSpread`, `relativeFitnessDiversity`, `check_convergence`, `xTol/fTol` | Sole caller is `DE::initialize` (overridden away) and the `support_tol && check_convergence(...)` gate; ARRDE sets `support_tol=false` in its ctor, so the condition is constant-false. Deleting cannot change control flow. |
| 11 | `default_options.h`: all presets/aliases except `DE` and `ARRDE` | `canonicalAlgoName` is called only with "ARRDE" (arrde.cpp:9) and "DE" (dead after merge); lookup table reduction is invisible to callers. |
| 12 | Dead members: `pA`, `no_improve_counter`, `memorySizeRatio`, `minPopSize`, `Neval_stratrefine`, `popreduce`, `reduction_strategy`, `population_converged`, `update_records` | Write-only; no reads anywhere (verified by grep). Removing writes has no observable effect. |
| 13 | Unreachable `mutate()` branches (best1bin/best1exp/rand1bin/rand1exp/current_to_best1/current_to_pbest1/current_to_pbest_AW) and `_crossover_exp` | `mutation_strategy` is hard-coded `"current_to_pbest_A_1bin"` in ARRDE::initialize; string dispatch can never select these. Branches contain no unconditional RNG draws. |
| 14 | Unused enum values `Stagnated`, `NumericalError`, `InvalidInput` (+ `terminationStatusToString`, both `operator<<`) | Values never constructed; stream operators never used by any TU. |
| 15 | `Options::print`, `Options::set` | Never called. |
| 16 | `Fw` member and its initialization | Read only inside the deleted AW branch. |

### Not proposed for deletion (ambiguous, flagged instead)

Items 1–8 in §9; also `meanCR/meanF/stdCR/stdF` accumulation (live-path
writes; removing them is provably output-neutral but touches the hot loop,
so defer to a later reviewable step).

## Behavior-preservation notes

The critical invariant is **RNG draw order**: deleting code is only safe if
the removed path never executes; anything altering the sequence or count of
`get_rng()` draws shifts the random stream and changes results. All
deletions listed above lie on never-taken paths for this binary.

After any cleanup step, rebuild with unchanged flags (`-O3 -march=native`)
and compare against the baseline `arrde_real_F24.txt`.
