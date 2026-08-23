# Pass — Flatten Differential_Evolution into ARRDE

First architectural simplification of the ARRDE cleanup, per prompt.md.
Mechanical relocation only: algorithm, order of operations, RNG calls,
and floating-point expressions unchanged. Nothing committed or pushed.

## 1. Files deleted (2)

| File | Reason |
|---|---|
| `algorithms/de.h` | `Differential_Evolution` class declaration; nothing outside ARRDE referenced it |
| `algorithms/de.cpp` | `Differential_Evolution` method definitions; all relocated |

`Differential_Evolution` no longer exists in the repository.

## 2. Files modified (3)

| File | Change |
|---|---|
| `algorithms/arrde.h` | `ARRDE : MinimizerBase` (was `ARRDE : Differential_Evolution`); constructor forwards directly to `MinimizerBase`; inherited DE state and machinery declared in place; includes switched from `"de.h"` to `"minimizer_base.h"`, `"default_options.h"`, `"utility.h"` |
| `algorithms/arrde.cpp` | Received the relocated DE machinery verbatim (qualifier changed from `Differential_Evolution::` to `ARRDE::`) |
| `CMakeLists.txt` | Removed `algorithms/de.cpp` from the executable sources |

## 3. Members relocated into ARRDE (16)

Bodies and declarations byte-identical; only access context changed
(`public` DE members stayed public; formerly `protected` internals are now `private`).

| Member | Kind | Was | Now |
|---|---|---|---|
| `population`, `fitness`, `best`, `archive`, `archive_fitness`, `F`, `CR`, `p` | state | public | public |
| `best_fitness`, `populationSize`, `Nevals=0` | state | public | public |
| `mutation_strategy`, `useLatin=false` | state | public | public |
| `trial_fitness`, `fitness_before`, `sorted_indices` | state | protected | private |

Kept verbatim per "mechanical, not cleanup": `mutation_strategy`
(write-only since strategy dispatch was removed) and `useLatin`
(read once in relocated `init()`).

## 4. Functions relocated (6)

Definitions moved to `arrde.cpp` unchanged except the class qualifier.

| Function | Signature | Notes |
|---|---|---|
| `mutate(size_t idx)` | → `vector<double>` | archive-augmented current-to-pbest mutation; pbest→r1→r2 draw order untouched |
| `_crossover_bin(target, mutant, C)` | → `vector<double>` | binomial crossover |
| `crossover(target, mutant, C)` | → `vector<double>` | delegates to `_crossover_bin` |
| `init()` | void | population initialization (LHS/random + x0 injection) |
| `doDE_operation(trials)` | void | sorted-indices refresh + mutate/crossover loop |
| `optimize()` | `MinionResult`, still `override` of `MinimizerBase::optimize()` | full generation loop: greedy selection, archive push, NaN guard, callback stops, budget checks |

## 5. Virtual hooks eliminated (5)

The hook architecture is gone; every former hook had exactly one live implementation.

| Hook | Disposition |
|---|---|
| `adaptParameters()` | Sole implementation (ARRDE's) → plain non-virtual method, called directly from `optimize()` |
| `onBestUpdated(candidate, fitnessValue, improved)` | Sole implementation (ARRDE's first-run-archive gate) → plain protected method; call site unchanged |
| `init()` | Base had sole implementation → plain private method |
| `doDE_operation(trials)` | Base had sole implementation → plain private method |
| `postEvaluation(trials, trial_fitness)` | Empty no-op hook with no other implementation → call site and declaration removed |

Remaining virtuals are exactly the two required by `MinimizerBase`:
`initialize()` and `optimize()`.

## 6. Behavior preservation

| Guarantee | How preserved |
|---|---|
| Identical RNG sequence | Pure relocation; no RNG call added, removed, or reordered. Member-declaration reordering has no effect (no constructor side effects among moved members). |
| Identical floating-point operations | All moved expressions byte-identical. The only removed statement is the empty `postEvaluation(...)` call — no FP or state effect. |
| Identical public API | `ARRDE` constructor signature, `optimize()`, `MinionResult`, `Options` unchanged. Formerly-public DE members remain public on ARRDE. |
| Identical order of operations | `optimize()` loop structure untouched; virtual dispatch replaced by direct calls to the same functions. |

No algorithmic change was required at any point, so the STOP condition did not trigger.

## 7. Build result

`bash build.sh` succeeds with no errors.

## 8. Test/run result

Both configurations compared against pre-edit baselines:

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Trajectory identical line-for-line; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Output identical including final xopt; final f = 2.827507e+03, nfev = 300005. |

## 9. Uncertainties / notes

- `useLatin` is now constant-true in practice (`true` set in `initialize()`,
  read in `init()`); left intact as its branch is genuinely executed logic.
- `mutation_strategy` remains write-only; a future cleanup pass may remove it,
  deliberately not done here since this pass was constrained to relocation.
- Protected-vs-private placement inside ARRDE follows the previous layout
  conventions rather than strict minimalism; behavior-neutral either way.

Nothing committed or pushed.
