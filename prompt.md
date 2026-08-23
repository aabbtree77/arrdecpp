The previous cleanup pass is complete and committed.

Current architecture:

MinimizerBase
    ↑
   ARRDE

Repository-wide analysis has established that every remaining MinimizerBase member and method has exactly one consumer: ARRDE.

MinionResult, Options, ConfigValue, and the remaining TerminationStatus values are still useful independently and must remain independent types.

Task: flatten MinimizerBase into ARRDE.

Make ARRDE a standalone class with no inheritance from MinimizerBase.

Move the remaining required optimizer state and implementation from MinimizerBase directly into ARRDE:

constructor validation and initialization logic
bounds / x0 / function / data storage
maxevals
seed handling
callback handling
best-so-far state
resetBestSoFar
updateBestSoFar
finalizeBestSoFar
callback stop handling
initialization state
any other state actually required by ARRDE

Preserve these as independent types:

ConfigValue
Options
MinionResult
TerminationStatus

ARRDE should no longer inherit from anything.

Important: this is a mechanical flattening, not a redesign.

Preserve:

ARRDE constructor signature
ARRDE::optimize() behavior
RNG calls and their order
floating-point expressions
evaluation order
callback behavior
budget accounting
result values
exception/error behavior where currently reachable

Do not:

merge arrde.h and arrde.cpp
convert to header-only
rename variables for style
redesign Options
redesign MinionResult
clean utility.h/utility.cpp
modify CEC code
change the algorithm
introduce new abstractions

Remove minimizer_base.h if nothing outside ARRDE still needs it. If Options, ConfigValue, MinionResult, or TerminationStatus currently live there, move those type definitions to the most appropriate ARRDE-facing location rather than leaving a framework-named header solely to hold them.

Prefer the simplest resulting structure.

Before editing, inspect all remaining references to MinimizerBase and determine exactly what must move.

After editing:

bash build.sh
bash run.sh
./build/test_arrde_f24
Compare both outputs against the existing baselines.
Report all moved members/functions.
Report whether minimizer_base.h was deleted.
Report the resulting class/type structure.

Do not commit or push.

If preserving the current behavior requires a non-mechanical redesign, STOP and report the issue rather than improvising.
