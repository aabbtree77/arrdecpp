# AGENTS.md

## What this repo is

Single-binary C++ project implementing the ARRDE (Adaptive Restart-Refine Differential Evolution) optimizer, extracted from the [Minion](https://github.com/khoirulmuzakka/Minion) library. ~5 KLOC. All code lives in the `minion` namespace.

## Prerequisites

- C++17 compiler (via CMake)
- `libeigen3-dev` system package
- `cec_input_data/` directory (gitignored) — fetched by `get_cec2017.sh`

## Build & Run

```bash
bash get_cec2017.sh   # one-time: downloads CEC-2017 test data into cec_input_data/
bash build.sh          # clean build: rm -rf build && mkdir build && cmake .. && cmake --build . -j
bash run.sh            # runs: ./build/test_arrde_f24 24 20 300000 20260817 10000
```

`run.sh` args: `func_num D max_evals seed report_every`

## No automated verification

There are no tests, linter, formatter, or typecheck commands. The only verification is building and running the optimizer against CEC-2017 benchmarks.

## Architecture

- **`algorithms/`** — Core optimizers. Class hierarchy: `MinimizerBase` → `Differential_Evolution` → `ARRDE`.
- **`cec/`** — CEC-2017 test function wrappers. Uses `thread_local` global state (CEC code is C-style).
- **`utils/`** — RNG, bounds enforcement, sampling, math helpers. Includes Eigen-dependent eigendecomposition utilities (used by CMA-ES variants, not ARRDE).
- **`test_arrde_f24.cpp`** — The sole executable / driver program.

## Gotchas

- **`cec_input_data/` must exist before build.** CMake bakes its path in at compile time via `CEC_DATA_ROOT` define.
- **Eigen3 is a build dependency but ARRDE itself doesn't need it.** It's used by `utils/utility.h` for CMA-ES helpers. The TODO lists removing it.
- **CEC globals are `thread_local`** (`cec.h:21-23`). The CEC code modifies static state internally — not reentrant across threads in a simple way.
- **`build.sh` deletes the entire `build/` directory** on every invocation (no incremental builds preserved).
- The codebase was extracted from a larger library. Many algorithms beyond ARRDE are declared in headers (`default_options.h`) but not compiled — only the sources listed in `CMakeLists.txt` are built.
