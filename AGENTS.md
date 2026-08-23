# AGENTS.md

# ARRDE Optimizer

## Purpose

This repository contains a standalone implementation of the ARRDE
(Adaptive Restart-Refine Differential Evolution) optimizer extracted from
the Minion library.

The primary goal is to simplify, modernize and clean the codebase while
preserving numerical behaviour.

Current size: ~5 KLOC.

---

# Objectives

Priority order:

1. Preserve optimizer behaviour.
2. Reduce complexity.
3. Remove dead code.
4. Improve readability.
5. Reduce the number of files.
6. Remove historical remnants from the Minion extraction.

Do not introduce new functionality unless explicitly requested.

---

# Build

Prerequisites

- C++17
- libeigen3-dev
- cec_input_data/ downloaded via get_cec2017.sh

Build

```bash
bash get_cec2017.sh
bash build.sh
```

Run

```bash
bash run.sh
```

---

# Verification

There are no unit tests.

Verification consists of

1. successful compilation
2. successful execution of run.sh
3. preserving optimizer behaviour

If a change could alter optimization results, explicitly point it out.

---

# Architecture

algorithms/

- MinimizerBase
- Differential_Evolution
- ARRDE

cec/

- CEC-2017 wrapper
- contains thread_local global state

utils/

- RNG
- sampling
- math helpers
- Eigen utilities
- some utilities are historical leftovers

Executable

- test_arrde_f24.cpp

---

# Cleanup goals

Actively look for

- unused variables
- unused functions
- obsolete helper code
- duplicate utilities
- unnecessary namespaces
- unnecessary abstractions
- dead files
- historical Minion remnants
- inconsistent naming
- overly fragmented files

When safe, suggest merging tiny files.

Assume reducing file count is desirable.

---

# Constraints

Never

- intentionally change optimizer behaviour
- introduce unnecessary dependencies
- rewrite working algorithms for style alone
- make speculative performance optimizations
- remove code unless reasonably confident it is unused

Prefer small, reviewable edits.

---

# Git policy

Never execute

- git commit
- git push
- git reset
- git checkout

without explicit user approval.

Never delete files without confirmation.

After every significant edit, summarize

- files changed
- why they changed
- possible risks

---

## Git and Change Control

- The user controls all Git operations.
- Do not commit or push changes.
- Do not run git reset, git revert, git checkout, git switch, or other commands that modify Git history or discard changes.
- Do not discard uncommitted changes.
- The user will inspect changes with git diff and git status and decide when to commit.

# Known technical notes

- build.sh recreates the build directory.
- cec_input_data must exist before compiling.
- Eigen is currently required because of legacy utilities.
- Only sources listed in CMakeLists.txt are actually built.
- The repository originated from a much larger project.

---

# Coding style

Prefer

- modern C++17
- simple code
- descriptive names
- fewer files
- fewer abstractions
- minimal inheritance
- removing code over adding code

Avoid cosmetic refactoring with little practical benefit.

When uncertain, ask before making architectural changes.

## Development Rules

- ARRDE is the only optimizer that matters in this repository.
- Preserve ARRDE's algorithmic behavior unless explicitly asked to change it.
- Prefer simple C++17 and the standard library.
- Do not introduce new abstraction layers without a concrete need.
- Do not reintroduce unused Minion algorithms or framework infrastructure.
- Do not add Eigen or other third-party dependencies to ARRDE unless required.
- Keep CEC-2017 benchmark code separate from the ARRDE implementation.
- Before making structural changes, inspect dependencies and identify what is actually required.
- Make the smallest change that satisfies the task.
- If something is uncertain, do not delete it silently. Explain the uncertainty.
- After every meaningful change, build the project and run the ARRDE test.
- Do not modify benchmark parameters or objective-function behavior during architectural cleanup.
