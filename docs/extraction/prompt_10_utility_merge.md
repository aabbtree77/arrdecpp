The utility audit is complete and has been committed.

Repository state:

ARRDE is a standalone class with no inheritance.
MinimizerBase is gone.
Differential_Evolution is gone.
utility.* has been audited and contains only utilities required by ARRDE or its public API.
CEC code and the test driver do not depend on utility symbols independently.
RNG behavior has been regression-tested throughout all previous passes.

Task: mechanically merge the surviving utility layer into ARRDE.

Move the contents of utils/utility.h and utils/utility.cpp into the ARRDE implementation:

utility type declarations and templates that are required by ARRDE → algorithms/arrde.h
non-template utility definitions → algorithms/arrde.cpp

Preserve the existing minion namespace.

Preserve all surviving utility function signatures exactly.

Preserve all utility function bodies exactly unless a namespace/class qualification must change.

Preserve:

RNG implementation
thread-local RNG state
RNG distributions
RNG seeding behavior
random-number call order
sampling behavior
bound-enforcement behavior
sorting behavior
statistics calculations

Do not redesign or simplify the utilities.

Do not rename utility functions.

Do not change algorithm code.

Do not modify CEC sources.

Do not modify the test driver except includes required because utility.h disappears.

Do not convert the whole implementation to header-only yet.

Do not merge default_options.h yet.

Keep the separation between declarations and non-template definitions:

arrde.h
    declarations/templates

arrde.cpp
    definitions

Remove utils/utility.h and utils/utility.cpp once all references have been migrated.

Update CMake/build files as required.

Before editing, inspect the utility include dependencies and make sure all required standard-library headers are explicitly available from the resulting files. Do not rely on accidental transitive includes.

After editing:

bash build.sh
bash run.sh
./build/test_arrde_f24
Compare both outputs against the established baselines.

Also run a repository-wide search to verify there are no remaining references to:

utility.h
utility.cpp
#include "utility.h"

Do not commit or push.

Finish with:

resulting files
deleted files
resulting line counts
all moved utilities
include/dependency changes
regression results
any remaining Minion-specific infrastructure you can identify, but do not modify it.
