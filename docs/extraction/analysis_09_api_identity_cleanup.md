# Final Pass — Public API and Identity Cleanup

API cleanup and naming pass per prompt.md. No algorithm, RNG, FP, or
evaluation-order changes; the translation-unit layout that produces
bit-exact historical regression was preserved. All edits are compile-time
only (visibility, names, comments). Nothing committed or pushed.

## 1. Renamed identifiers

| Before | After | Scope |
|---|---|---|
| `namespace minion` | `namespace arrde` | arrde.h, arrde.cpp, arrde_utils.cpp, default_options.h, cec/cec.h, cec/cec.cpp, cec/cec2017.h, cec/cec2017.cpp, test driver |
| `MinionResult` | `Result` | type, docs, all uses in arrde.cpp and driver |
| `minionResult` (ARRDE member) | `result` | declaration + 3 use sites |
| `MinionFunction` | `ObjectiveFunction` | typedef + ctor parameter + member type |
| `DefaultSettings` / `getDefaultSettings("ARRDE")` | free inline function `arrde::defaultOptions()` | default_options.h rewritten (34 → 23 lines); returns the identical map `{population_size: 0, bound_strategy: "reflect-random"}` |

A repo-wide sweep confirms zero remaining occurrences of "Minion"/"minion".

## 2. Methods moved out of the public API

| Method | Before | After |
|---|---|---|
| `initialize()` | public | private |
| `adaptParameters()` | public | private |
| `onBestUpdated(...)` | protected | private |

The intended lifecycle is now construct → `optimize()`.

## 3. Members hidden from the public API

All ~35 previously public mutable data members are now private:

`func`, `bounds`, `x0`, `maxevals`, `result`, `best_so_far`,
`boundStrategy`, `seed`, `callback`, `population`, `fitness`, `best`,
`best_fitness`, `archive`, `archive_fitness`, `populationSize`, `Nevals`,
`F`, `CR`, `p`, `mutation_strategy`, `useLatin`, `M_CR`, `M_F`,
`memorySize`, `population_records`, `archive_records`, `fitness_records`,
`archive_fitness_records`, `MCR_records`, `MF_records`,
`first_run_archive`, `first_run_archive_fitness`,
`archiveRecordMaxSize` (static constexpr), `first_run_archive_max_size`.

The public interface of `class ARRDE` is now exactly:

- the constructor (`ObjectiveFunction func, bounds, x0={}, void* data=nullptr,
  callback=nullptr, maxevals=100000, seed=-1, options={}`)
- `Result optimize()`

Declaration order inside the class was not altered — only access-specifier
labels moved — so member layout and constructor initialization order are
unchanged.

Free functions remain namespace-level utilities in `namespace arrde`
(`set_global_seed`, `get_rng`, rand_* family, random_choice, find*/clamp,
argsort, sampling, statistics, enforce_bounds).

## 4. Removed / rewritten comments

Deleted all five historical relocation markers:

- "// Optimizer problem/budget/callback state (relocated from MinimizerBase)."
- "// Differential evolution engine state (relocated from Differential_Evolution)."
- "// Optimizer plumbing (relocated from MinimizerBase)."
- "// Differential evolution internals (relocated from Differential_Evolution)."
- "(relocated from MinimizerBase)" prefix on best-so-far helper comment

Rewritten without framework references:

- ctor `@param x0` doc: now describes multi-guess initialization as an ARRDE
  feature ("Optional initial guesses. Multiple guesses are supported…").
- default_options.h doc: "Default option values for ARRDE."
- test driver: removed `// real Minion ARRDE`; "Minion-style batch objective"
  → "Batch objective"; "CEC-2017 object (already working with your data path)"
  → "CEC-2017 objective".

## 5. Simplified APIs

- `DefaultSettings` class with string-keyed algorithm dispatch replaced by a
  single inline function returning the defaults map — identical contents,
  identical iteration order in `initialize()`.
- No other API redesigns; option semantics untouched.

## 6. Compatibility-breaking changes

Any external code written against the previous header must mechanically
migrate: namespace qualification (`minion::` → `arrde::`), type names
(`MinionResult` → `Result`, `MinionFunction` → `ObjectiveFunction`), and
loss of direct member access / external calls to `initialize()` /
`adaptParameters()`. The optimization behavior for migrated code is
unchanged.

## 7. Build result

`bash build.sh`: clean, zero errors, warnings unchanged from baseline.

## 8. Regression result

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Bit-exact through all checkpoints; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Bit-exact including final xopt; final f = 2.827507e+03, nfev = 300005. |

Translation-unit layout preserved: declarations/templates in `arrde.h`;
non-template utility definitions still compiled separately in
`arrde_utils.cpp`.

Nothing committed or pushed.
