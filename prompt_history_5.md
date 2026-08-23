We are beginning the first architectural simplification of the ARRDE cleanup.

Current state:

ARRDE is the only concrete optimizer in the repository.
Differential_Evolution exists only as the base implementation used by ARRDE.
All other optimizer-specific code has already been removed.
Pass 3 was committed and pushed.
Build and benchmark output are currently identical to baseline.

Goal: flatten Differential_Evolution into ARRDE.

Move the remaining genuinely required Differential_Evolution implementation into ARRDE so that ARRDE no longer inherits from Differential_Evolution.

Specifically:

Change ARRDE so it directly inherits from MinimizerBase, or otherwise use the simplest appropriate relationship.
Move the DE machinery that ARRDE actually uses into ARRDE:
population initialization
mutation
binomial crossover
bound enforcement
DE generation loop
greedy selection
archive handling
any other state/helper required by those operations
Replace the old virtual hook architecture with direct calls where there is only one implementation.
Remove Differential_Evolution entirely if nothing still requires it.
Update includes and CMake/build references as necessary.

Very important constraints:

Do NOT change the algorithm.
Do NOT change the order of operations.
Do NOT change RNG calls or RNG implementation.
Do NOT change floating-point expressions unnecessarily.
Do NOT optimize or rewrite loops.
Do NOT rename algorithm variables merely for style.
Do NOT clean utility.* yet.
Do NOT merge files into arrde.h/arrde.cpp yet.
Do NOT convert to header-only yet.
Do NOT modify the CEC benchmark code.
Do NOT change the public behavior of ARRDE::optimize(), its constructor, MinionResult, or Options.

Treat this as a mechanical refactoring, not a cleanup pass.

Before editing, inspect the complete inheritance and call structure and determine exactly which members/functions from Differential_Evolution are required by ARRDE.

After editing:

Build with bash build.sh.
Run with bash run.sh.
Run ./build/test_arrde_f24.
Compare both outputs against the existing baselines.
Report every function/member moved, every virtual hook eliminated, and every file deleted.
Do not commit or push.

If flattening would require changing algorithmic behavior rather than merely relocating code, STOP and report the issue instead of improvising.
