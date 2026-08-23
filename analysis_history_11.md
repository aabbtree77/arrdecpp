# Pass — Public API Audit and Minion Remnant Inventory (Analysis Only)

External-user view of the standalone ARRDE library as exposed by
`algorithms/arrde.h`, plus an inventory of every remaining Minion-derived
identifier or comment. No code modified; no build/run required.

## 1. Public API surface (`namespace minion`)

### Types

| Name | Essence |
|---|---|
| `ConfigValue` | `std::variant<bool, int, double, std::string>` alias |
| `TerminationStatus` | enum class: `Running`, `MaxEvaluationsReached`, `CallbackStopped`, `RuntimeError` |
| `MinionResult` | `{x, fun, nit, nfev, status, message}`; default ctor gives `fun = inf`, `status = RuntimeError`; parameterized ctor; copy assignment |
| `Options` | map-backed configuration; sole method `template<T> T get(key, default)` — on missing key or type mismatch it prints to stderr and returns the default instead of throwing |
| `MinionFunction` | `std::function<std::vector<double>(const std::vector<std::vector<double>>&, void*)>` — a *batch* (population) objective |

### Free functions exported by the header

Full utility surface is de-facto public API:

- RNG: `set_global_seed(unsigned)`, `get_rng() -> std::mt19937&`,
  `rand_gen(low=0, high=1)`, `rand_int(n)`, `rand_norm(mu, s)`,
  `rand_cauchy(location, scale)`
- Selection/sorting: `random_choice<T>(v, n, replace)` template,
  `random_choice(Ninput, N, replace)`, `argsort(v, ascending=true)`,
  `findMin<T>`, `findArgMin<T>`, `findArgMax<T>`, `clamp<T>`
- Sampling: `latin_hypercube_sampling(bounds, n)`, `random_sampling(bounds, n)`
- Statistics: `getMeanStd(arr, weight)`, `calcMean(v)`, `calcStdDev(v)`
- Bounds: `enforce_bounds(candidates, bounds, strategy)`

### `class ARRDE`

Constructor:

```cpp
ARRDE(MinionFunction func,
      const std::vector<std::pair<double,double>>& bounds,
      const std::vector<std::vector<double>>& x0 = {},
      void* data = nullptr,
      std::function<bool(MinionResult*)> callback = nullptr,
      size_t maxevals = 100000,
      int seed = -1,
      std::map<std::string, ConfigValue> options = {});
```

Throws `invalid_argument` on invalid bounds or x0 dimensionality; seeds the
global RNG when `seed != -1`.

Public methods:
- `MinionResult optimize()` — the entry point.
- `void initialize()` and `void adaptParameters()` — internal lifecycle
  steps exposed as callable API.
- `protected void onBestUpdated(candidate, fitnessValue, improved)` —
  subclass extension hook; no subclasses exist.

Public mutable data members (~30): the entire DE engine state is
user-writable — `func`, `bounds`, `x0`, `maxevals`, `minionResult`,
`best_so_far`, `boundStrategy`, `seed`, `callback`, `population`, `fitness`,
`best`, `best_fitness`, `archive`, `archive_fitness`, `populationSize`,
`Nevals`, `F`, `CR`, `p`, `mutation_strategy`, `useLatin`, `M_CR`, `M_F`,
`memorySize`, `population_records`, `archive_records`, `fitness_records`,
`archive_fitness_records`, `MCR_records`, `MF_records`,
`first_run_archive`, `first_run_archive_fitness`,
`archiveRecordMaxSize` (static constexpr), `first_run_archive_max_size`.

## 2. Minion-derived identifiers

| Identifier | Location | Note |
|---|---|---|
| `namespace minion` | arrde.h/.cpp/arrde_utils.cpp/default_options.h + all cec files | The library's only namespace carries the old project name; CEC benchmark classes share it, so including `arrde.h` alone pulls the user into a namespace cohabited by benchmark code |
| `MinionResult` | type in arrde.h; used in optimize() return, callback signature, ARRDE members | Core result type named after the framework |
| `minionResult` | public member of ARRDE | Framework-named state slot |
| `MinionFunction` | typedef in arrde.h | Objective signature named after the framework |
| `DefaultSettings` | default_options.h | Doc comment: "Default option presets for **Minion** optimizers" — plural framework wording for a single-algorithm library; member `default_settings_ARRDE`; runtime string-keyed dispatch (`getDefaultSettings("ARRDE")`) that throws `"Unknown algorithm name"` although only one algorithm exists |

## 3. Comments referencing the old framework

| Location | Comment |
|---|---|
| arrde.h:421 | `// Optimizer problem/budget/callback state (relocated from MinimizerBase).` |
| arrde.h:432 | `// Differential evolution engine state (relocated from Differential_Evolution).` |
| arrde.h:459 | `// Optimizer plumbing (relocated from MinimizerBase).` |
| arrde.h:464 | `// Differential evolution internals (relocated from Differential_Evolution).` |
| arrde.h:505 | `// Best-so-far lifecycle and callback stop handling (relocated from MinimizerBase).` |
| arrde.h:604 | ctor doc: *"Note that Minion assumes multiple initial guesses, thus, x0 is …"* |
| test_arrde_f24.cpp:1 | `#include "algorithms/arrde.h" // real Minion ARRDE` |
| test_arrde_f24.cpp:31 | `// Minion-style batch objective` |

## 4. Framework assumptions inherited by the API shape

Not named "Minion", but shaped by the old framework:

1. Multi-start initialization convention: `x0` is
   `std::vector<std::vector<double>>` (multiple guesses).
2. Batch population objective (`MinionFunction` evaluates many points per
   call) rather than a pointwise objective.
3. `void* data` opaque pass-through to the objective.
4. `Options::get` reports problems on stderr and returns defaults rather
   than throwing — framework-tolerant behavior.
5. Fully public mutable engine state: an external user can corrupt running
   optimizer state; nothing enforces invariants.
6. `initialize()` / `adaptParameters()` callable externally although the
   intended lifecycle is construct → optimize().
7. `onBestUpdated` protected hook exists solely as a leftover extension
   point.

## 5. Status

Analysis-only pass: zero code changes, build untouched, baselines
untouched, nothing committed or pushed.
