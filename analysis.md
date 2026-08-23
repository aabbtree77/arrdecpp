# Pass — Reduce MinimizerBase to ARRDE-Required Functionality

Conservative cleanup of `algorithms/minimizer_base.h` per prompt.md.
Not a flatten pass. Repository-wide reference analysis preceded every deletion.
Result: **143 lines removed, 0 inserted**. Both regression runs bit-identical
to baseline. Nothing committed or pushed.

## 1. Files changed (2)

| File | Before → After | Delta |
|---|---|---|
| `algorithms/minimizer_base.h` | 407 → 316 lines | 129 lines deleted |
| `algorithms/arrde.cpp` | 734 → 720 lines | 14 lines deleted |

## 2. Removed symbols and proofs

Each deletion is backed by repository-wide call/reference analysis
(`grep` over all `*.cpp`/`*.h`, build tree excluded).

### Max-iterations machinery (the core finding)

| Symbol | Proof unnecessary |
|---|---|
| `MinimizerBase::maxiters` (member) | Sole reads via `hasMaxIterations()`. `ARRDE::initialize()` unconditionally writes `maxiters = -1`, and `optimize()` guarantees `initialize()` ran first (the `hasInitialized` gate), so `maxiters ≡ -1` at every read → `hasMaxIterations()` always false. Additionally no caller ever supplies a `"maxiters"` option: the ARRDE preset contains only `{population_size, bound_strategy}` and the test driver passes an empty options map, so even the constructor computation always yielded `-1`. |
| `getMaxIterations()` | Only caller was the removed constructor line `maxiters = getMaxIterations(Options(optionMap));`. |
| `hasMaxIterations()` | Only caller: `reachedMaxIterations()`. |
| `reachedMaxIterations()` | Two call sites in `ARRDE::optimize()` — the post-init early-return block and the mid-loop break — both in branches proven never taken; both blocks deleted along with the now-dead local `completedIter`. |
| `TerminationStatus::MaxIterationsReached` | Reachable only through the two deleted maxiters branches. |

### Dead status vocabulary and stream helpers

| Symbol | Proof unnecessary |
|---|---|
| `TerminationStatus::Converged` | Last behavioral use was the convergence-check block removed in an earlier pass; remaining references only inside `terminationStatusToString`. |
| `TerminationStatus::Stagnated`, `::NumericalError`, `::InvalidInput` | Zero references repo-wide outside the deleted string-conversion switch. |
| `terminationStatusToString()` | Sole caller was `operator<<(ostream&, TerminationStatus)`. |
| `operator<<(std::ostream&, TerminationStatus)` | Zero call sites repo-wide. |
| `operator<<(std::ostream&, MinionResult)` | Zero call sites repo-wide; the test driver prints result fields individually (`res.fun`, `res.nfev`, ...). ⚠ flagged as API narrowing for hypothetical external consumers. |

### Options internals with zero callers

| Symbol | Proof unnecessary |
|---|---|
| `Options::Options()` default ctor | Zero callers; sole construction is `Options options(defaults)` (param ctor) at arrde.cpp:13. |
| `Options::get<T>(key)` (single-arg overload) | Zero callers; ARRDE uses the two-arg overload twice (arrde.cpp:15, 32). |
| `Options::getSilent<T>(key, default)` | Sole caller was `getMaxIterations`. |
| `#include <ostream>` | Only users were the deleted stream operators. |

### Kept despite zero direct callers (deliberate)

| Item | Reason kept |
|---|---|
| Throwing default bodies of virtual `optimize()` / `initialize()` | Framework contract; both overridden by ARRDE. Converting to pure virtual would change the class contract beyond deletion. |
| `TerminationStatus::{Running, MaxEvaluationsReached, CallbackStopped, RuntimeError}` | All live: Running/MaxEvaluationsReached in the result flow, CallbackStopped via callback stop, RuntimeError in `MinionResult`'s default ctor. |

## 3. arrde.cpp deletions (14 lines)

1. `maxiters = -1;` in `initialize()` (the unconditional overwrite that proved the machinery dead)
2. Early-return block `if (reachedMaxIterations(0)) { return finalizeBestSoFar(MaxIterationsReached...); }`
3. Mid-loop block `if (reachedMaxIterations(completedIter)) { finalStatus = ...; finalMessage = ...; break; }`
4. Local `const size_t completedIter = iter;` (only reader was item 3)

`finalStatus` / `finalMessage` remain declared once and consumed by
`finalizeBestSoFar` at loop exit — unchanged behavior.

## 4. Behavior preservation

All deleted code paths were provably non-executing for ARRDE:
conditions always false, callers nonexistent, or values never constructed.
No RNG call, floating-point expression, or evaluation-order change.
The public ARRDE constructor, `optimize()`, `MinionResult`, `Options`, and
`ConfigValue` are preserved as types and signatures (minus the dead internals
listed above).

## 5. Build result

`bash build.sh` succeeds; no new warnings (pre-existing `-Wreorder` in the
MinimizerBase ctor and sign-compare warnings unchanged).

## 6. Test/run result

Compared against pre-edit baselines:

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Trajectory identical line-for-line; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Output bit-identical including final xopt; final f = 2.827507e+03, nfev = 300005. |

## 7. Remaining responsibilities of MinimizerBase (~316-line header)

1. **Types**: `ConfigValue`, trimmed `TerminationStatus` (4 values), `MinionResult`, `Options`
2. **Construction/validation**: bounds-order check, x0-dimension check, seeding, member storage
3. **Best-so-far lifecycle**: `resetBestSoFar` / `updateBestSoFar` / `finalizeBestSoFar`
4. **Callback stop**: `shouldStopFromCallback`
5. **State**: protected `optionMap`, `hasInitialized`, `data`, `has_best_so_far`; public problem/budget fields (`func`, `bounds`, `x0`, `maxevals`, `minionResult`, `best_so_far`, `boundStrategy`, `seed`, `callback`)
6. Virtual entry points `optimize()` / `initialize()` + virtual dtor

## 8. Flatten-readiness verdict

**Yes** — MinimizerBase is now small enough to flatten into ARRDE in the next
pass. Every remaining member/method has exactly one consumer (ARRDE); the only
non-trivial logic is the best-so-far trio plus callback handling (~90 lines),
which would relocate exactly like the DE engine did in the previous pass.
Recommendation for that pass: keep the free-standing types (`MinionResult`,
`Options`, `ConfigValue`) independent of whatever happens to the base class,
since they are part of the public API surface used by the driver and
default-options code.

Nothing committed or pushed.
