# Pass — Flatten MinimizerBase into ARRDE

Final inheritance-flattening pass per prompt.md. ARRDE is now a standalone
class with no base class; the framework header is gone. Mechanical relocation
only — no redesign was required, so the STOP condition never triggered.
Nothing committed or pushed.

## 1. Files changed (4)

| File | Change |
|---|---|
| `algorithms/minimizer_base.h` | **Deleted** (316 lines). Nothing outside ARRDE referenced `MinimizerBase` or the header. |
| `algorithms/arrde.h` | 223 → 416 lines: absorbed the preserved types verbatim, all base-class state and method declarations; `class ARRDE` no longer inherits from anything |
| `algorithms/arrde.cpp` | 720 → 788 lines: added `#include "default_options.h"`; received 4 relocated helper definitions |
| `algorithms/default_options.h` | include switched from `"minimizer_base.h"` to `"arrde.h"` |

## 2. Preserved independent types (relocated verbatim into arrde.h)

Per prompt requirement, these remain free-standing types in namespace
`minion`, unchanged in definition:

- `ConfigValue` — `std::variant<bool, int, double, std::string>` alias
- `TerminationStatus` — enum class with the four live values
  (`Running`, `MaxEvaluationsReached`, `CallbackStopped`, `RuntimeError`)
- `MinionResult` — result struct (both constructors, dtor, copy assignment)
- `Options` — typed key-value configuration access (`get<T>(key, default)`)

## 3. Members moved from MinimizerBase into ARRDE

### Public state (verbatim)

`func`, `bounds`, `x0`, `maxevals`, `minionResult`, `best_so_far`,
`boundStrategy`, `seed`, `callback`

### Private state

`optionMap`, `hasInitialized = false`, `data = nullptr`,
`has_best_so_far = false`

Relative declaration order was preserved to keep compiler warning parity
(the pre-existing `-Wreorder` diagnostics in the constructor are identical).

## 4. Functions moved / eliminated

### Moved into ARRDE (bodies byte-identical)

| Function | Destination | Notes |
|---|---|---|
| Constructor validation/initialization logic | inlined into `ARRDE` ctor body | bounds-order check, x0-dimension check, `set_global_seed(seed)` when `seed != -1`, `optionMap = options`; member initializer list `func, bounds, x0, data, callback, maxevals, seed` preserved exactly. Parameter/member name shadowing inside the body is behavior-neutral (parameters hold identical values at that point), same as before flattening. |
| `resetBestSoFar()` | arrde.cpp | |
| `updateBestSoFar(const MinionResult&)` | arrde.cpp | includes the equal-fitness tie-break logic |
| `finalizeBestSoFar(status, message, nfev, nit=0)` | arrde.cpp | default argument moved to the header declaration only |
| `shouldStopFromCallback(MinionResult&)` | arrde.cpp | callback invocation and CallbackStopped stamping unchanged |

### Eliminated with the base class

| Item | Why safe |
|---|---|
| Virtual destructor (`virtual ~MinimizerBase() = default`) | No polymorphism remains; ARRDE has an implicit destructor as before |
| Throwing fallback body of virtual `optimize()` | Unreachable: ARRDE always overrode it |
| Throwing fallback body of virtual `initialize()` | Unreachable: ARRDE always overrode it |
| `override` keywords on `ARRDE::initialize` / `ARRDE::optimize` | No base virtuals left |

## 5. Resulting structure

```
algorithms/
├── arrde.h            ConfigValue · TerminationStatus · MinionResult · Options
│                      └── class ARRDE { … }        ← standalone, no inheritance
├── arrde.cpp          all ARRDE method definitions (788 lines)
├── default_options.h  DefaultSettings (ARRDE preset) → includes arrde.h
utils/utility.h/.cpp   RNG + sampling + vector math (MinionFunction lives here)
cec/…                  benchmark harness (unchanged)
test_arrde_f24.cpp     driver → includes algorithms/arrde.h
```

Include graph (acyclic):

```
test_arrde_f24.cpp ──► arrde.h ──► utility.h
default_options.h ───► arrde.h
arrde.cpp ───────────► {arrde.h, default_options.h}
```

Repository totals after this pass: 4 source files under `algorithms/`
(1 cpp implementation file for the optimizer), down from the original
multi-file Minion extraction.

## 6. Behavior preservation

| Guarantee | How preserved |
|---|---|
| Constructor signature | Identical parameter list and defaults |
| `optimize()` behavior | Body untouched; virtual dispatch removed but there was only ever one override |
| RNG calls and order | Constructor seeding logic copied verbatim; nothing else touches seeding |
| FP expressions | All relocated bodies byte-identical |
| Evaluation order / budget accounting | Untouched |
| Callback behavior | `shouldStopFromCallback` copied verbatim; call sites unchanged |
| Result values / exception behavior | Same throw sites (`invalid_argument` on bad input, `runtime_error` in best-so-far helpers) reachable exactly as before |

## 7. Build result

`bash build.sh` succeeds with no errors; warnings identical to baseline
(pre-existing `-Wreorder` in the ARRDE constructor and sign-compare notes).

## 8. Test/run result

Compared against pre-edit baselines:

| Configuration | Result |
|---|---|
| `bash run.sh` (F24, D=20, 300000 evals, seed 20260817) | Trajectory identical line-for-line; final f = 2.557416e+03, nfev = 300008. Only wall-clock time differs. |
| `./build/test_arrde_f24` defaults (F24, D=30, 300000 evals, seed 42) | Output bit-identical including final xopt; final f = 2.827507e+03, nfev = 300005. |

## 9. Notes

- The optimizer layer is now exactly: one standalone class (`ARRDE`) plus
  three value/config types. No framework infrastructure remains.
- Remaining known non-mechanical cleanup candidates for later passes:
  write-only `mutation_strategy`, constant-true `useLatin`, unused helpers
  in `utility.*`. All deliberately untouched here per constraints.

Nothing committed or pushed.
