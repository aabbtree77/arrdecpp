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

---

# Post-Cleanup Inventory — Remaining Files, Classes, and Responsibilities

State of the repository after the unreachable-DE-code removal pass. No code
was modified for this section.

## 1. Remaining files

| File | Lines | Role |
|---|---|---|
| `algorithms/minimizer_base.h` | 445 | Header-only foundation: result types, options, optimizer base class |
| `algorithms/default_options.h` | 34 | ARRDE-only option presets |
| `algorithms/de.h` + `de.cpp` | 127 + 153 | Generic differential-evolution engine (base of ARRDE) |
| `algorithms/arrde.h` + `arrde.cpp` | 155 + 587 | The ARRDE algorithm itself (restart/refine DE) |
| `utils/utility.h` + `utility.cpp` | 272 + 192 | RNG, sampling, and small vector/math helpers |
| `cec/cec.h` + `cec.cpp` | 68 + 109 | CEC benchmark base class + thread-local benchmark state |
| `cec/cec2017.h` + `cec2017.cpp` | 95 + 1609 | CEC-2017 benchmark functions (unmodified competition code) |
| `test_arrde_f24.cpp` | 111 | Executable entry point: runs ARRDE on a chosen CEC-2017 function |
| `CMakeLists.txt`, `build.sh`, `run.sh`, `get_cec2017.sh` | — | Build/run/data-download scripts |

Documentation/meta files: `AGENTS.md`, `analysis.md`, `prompt.md`,
`NEXT_SESSION.md`, `prompt_history_2.md` (untracked).

## 2. Remaining classes and types (namespace `minion`)

| Class / type | Defined in | Responsibility |
|---|---|---|
| `MinionFunction` (typedef) | `utility.h` | Batch objective signature: `(const vector<vector<double>>&, void*) -> vector<double>` |
| `ConfigValue` (variant alias) | `minimizer_base.h` | Option value type: `bool / int / double / string` |
| `TerminationStatus` (enum) + `terminationStatusToString` | `minimizer_base.h` | Why an optimization stopped; stream/print support |
| `MinionResult` (struct) | `minimizer_base.h` | Optimization outcome: `x`, `fun`, `nit`, `nfev`, status, message |
| `Options` | `minimizer_base.h` | Typed key-value configuration access (`get<T>`, `getSilent`) |
| `MinimizerBase` | `minimizer_base.h` | Common optimizer plumbing: argument validation, seeding, `maxevals`/`maxiters` accounting, best-so-far tracking, callback stop handling, virtual `optimize()`/`initialize()` |
| `Differential_Evolution : MinimizerBase` | `de.h/.cpp` | Reusable DE engine: population init (LHS or random), one fixed mutation strategy (`current_to_pbest_A_1bin`) with archive, binomial crossover, bound enforcement, generational loop with greedy selection, archive maintenance, hook points (`init`, `adaptParameters`, `doDE_operation`, `postEvaluation`, `onBestUpdated`) |
| `ARRDE : Differential_Evolution` | `arrde.h/.cpp` | The product: adaptive restart/refine logic on top of the DE engine — population-size schedule and trimming, archive-size control, restart vs. refine cycles, record pools (population/archive/first-run), parameter memory (`M_CR`/`M_F` Lehmer-mean update, resampling), local-bounds estimation and constraint sampling |
| `DefaultSettings` | `default_options.h` | Returns the single ARRDE default preset; rejects other names |
| `CECBase` | `cec.h/.cpp` | Benchmark wrapper base: stores function number/dimension, dispatches to the C test-function entry point, batch-evaluation `operator()` |
| `CEC2017Functions : CECBase` | `cec2017.h/.cpp` | Concrete CEC-2017 suite (30 functions incl. hybrid/composition); the raw benchmark kernels live in namespace `CEC2017` |
| Free utilities | `utility.h/.cpp` | Thread-local RNG (`global_seed`, `get_rng`, `set_global_seed`), `rand_gen/rand_int/rand_norm/rand_cauchy`, `random_choice` (both overloads), `argsort`, `findMin/findArgMin/findArgMax`, `clamp`, `latin_hypercube_sampling`, `random_sampling`, `calcMean/calcStdDev` (via `getMeanStd`), `enforce_bounds` (6 strategies) |

## 3. Major responsibilities / architecture

```
test_arrde_f24.cpp          entry point, CLI args, progress callback
        │
        ▼
minion::ARRDE               restart/refine strategy layer
  inherits ▲
minion::Differential_Evolution   generation loop: mutate → crossover →
  inherits ▲                     evaluate → select; archive; hooks
minion::MinimizerBase       config, budget, best-so-far, callbacks
        │
        ▼
minion:: (utils)            RNG + sampling + vector math + bounds handling

CEC2017Functions ──► CEC2017 C kernels   objective evaluations only
```

Separation of concerns:

1. **Optimization core** (`algorithms/`): all optimizer state and logic.
   After cleanup there is exactly one concrete algorithm (ARRDE), one
   strategy variant in `mutate()`, and one crossover operator.
2. **Benchmark harness** (`cec/`): isolated from the optimizer; communicates
   only through the `MinionFunction` batch interface and a `void*` data
   pointer. Keeps its own `thread_local` global state.
3. **Driver** (`test_arrde_f24.cpp`): wires everything together, reports
   progress via callback, writes `arrde_real_F<func>.txt`.

## 4. Observations relevant to future passes (no action taken)

- No Eigen references remain anywhere in sources or build files;
  AGENTS.md's "Eigen is currently required" note is outdated.
- `utils/utility.h/.cpp` still contains helpers with no remaining callers
  (e.g. some `random_choice`/sampling/statistics overloads) — candidate
  material for a later dead-code pass, not touched here per instructions.
- `Differential_Evolution::optimize()` is the only driver of the generation
  loop; ARRDE customizes behavior exclusively through the five virtual hooks.
- Public API surface is now minimal: `ARRDE` constructor + `optimize()`,
  `MinionResult`, `Options`/`ConfigValue`, `DefaultSettings::getDefaultSettings`.
