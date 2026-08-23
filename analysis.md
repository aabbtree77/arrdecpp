# Pass — Audit and Minimize utils/utility.h / utility.cpp

Strict dead-code removal pass on the utility layer per prompt.md, preceded by
a repository-wide reference analysis (algorithms/, test_arrde_f24.cpp, cec/,
build sources). Result: **1 deleted symbol, 464 → 463 lines** — the utility
layer was already almost exactly the set ARRDE requires. Nothing committed
or pushed.

## 1. Method

Every function, type, constant, and global declared in `utility.h` was
grepped across all `*.cpp`/`*.h` outside `utils/utility.*`. CEC code and the
test driver were explicitly included in the sweep per instructions; neither
references any utility symbol. Each candidate was classified as required by
ARRDE, required by the public API, required by CEC, or unused.

## 2. Deleted symbols (1)

| Symbol | Evidence |
|---|---|
| `extern thread_local unsigned int global_seed;` — header declaration only | Repo-wide grep: zero references anywhere outside `utility.cpp`. The variable itself remains alive internally: read by the `static thread_local std::mt19937 rng(global_seed)` initializer and written by `set_global_seed()`. Only its visibility narrowed (declaration removed from the public header); definition and all behavior unchanged. RNG implementation, state semantics, and distributions untouched. |

## 3. Kept despite zero external callers (deliberate)

| Symbol | Reason |
|---|---|
| `getMeanStd()` | Sole caller is internal (`calcMean`, `calcStdDev`) — live helper |
| `minion::clamp<T>` | Sole caller is internal (`enforce_bounds` "clip" branch). Note arrde.cpp's `std::clamp` usage at line 32 is the standard-library algorithm, not this template. |

## 4. Surviving utilities and their callers

| Utility | Caller(s) |
|---|---|
| `MinionFunction` typedef | ARRDE constructor parameter + `func` member |
| `set_global_seed(unsigned)` | ARRDE constructor (seeding) |
| `get_rng()` | `sample_outside_local_bounds`; all distribution draws below |
| `rand_gen(low, high)` | `_crossover_bin`; `random_sampling` |
| `rand_int(n)` | `mutate` (r1/r2 draws); `adjustArchiveSize`; `_crossover_bin` |
| `rand_norm(mu, s)` | `resampleControlParameters` (CR resampling) |
| `rand_cauchy(loc, scale)` | `resampleControlParameters` (F resampling) |
| `random_choice<T>(v, n, replace)` template | pbest selection in `mutate`; M_CR/M_F memory resampling |
| `random_choice(size_t Ninput, size_t N, bool)` | record/index shuffling in `executeRefine`; control-parameter index selection |
| `findMin(vec)` | `processRestartCycle` (bestOverall tracking) |
| `findArgMin(vec)` | `init`, `optimize` selection, restart/refine best tracking (5 sites) |
| `findArgMax(vec)` | `addToFirstRunArchive` trimming |
| `argsort(v, ascending)` | population trim, archive ordering, refine pools, DE sort (5 sites) |
| `latin_hypercube_sampling(bounds, n)` | `init()` (useLatin branch) |
| `random_sampling(bounds, n)` | `init()` fallback branch; `executeRestart` |
| `getMeanStd(arr, weight)` | `calcMean` / `calcStdDev` |
| `calcMean(v)` | spread computation; `update_locals` |
| `calcStdDev(v)` | spread computation; `update_locals` |
| `enforce_bounds(candidates, bounds, strategy)` | generation loop (optimize) |
| `clamp<T>` | `enforce_bounds` clip branch |

The six bound-enforcement strategies inside `enforce_bounds`
(clip/reflect/random/reflect-random/periodic/none) are runtime string-
dispatched from the configurable `boundStrategy` option and therefore are
not dead code; the function is called every iteration.

## 5. Line counts

| File | Before | After |
|---|---|---|
| `utils/utility.h` | 272 | 271 |
| `utils/utility.cpp` | 192 | 192 |
| **Total** | **464** | **463** |

## 6. Build result

`bash build.sh` succeeds with no errors; warnings unchanged from baseline.

## 7. Test/run result

Compared against established baselines:

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Trajectory identical line-for-line; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Output bit-identical including final xopt; final f = 2.827507e+03, nfev = 300005. |

## 8. Merge-readiness verdict for a following architectural pass

**Yes — utility.* is small enough to merge into ARRDE.**

Supporting facts:
- Single consumer: only `algorithms/*` includes `"utility.h"`; CEC and the
  driver reference none of it.
- Same namespace (`minion`), no static/global state beyond the thread-local
  RNG pair (`global_seed` now file-local, `rng` already static).
- ~463 lines to relocate into arrde.h/.cpp (which would grow from
  ~1250 to ~1700 lines combined).

Tradeoff to settle in that pass: file-count reduction (AGENTS.md goal)
versus larger single files. If merged, the mechanical recipe is:
move declarations into arrde.h, move non-template definitions into
arrde.cpp, keep all bodies byte-identical. Nothing here blocks it.
Nothing committed or pushed.
