The Differential_Evolution flattening pass is complete and has been committed.

Current architecture:

MinionBase
    ↑
   ARRDE

Differential_Evolution no longer exists.

Build and both F24 regression runs remain identical to baseline.

Next task: reduce MinimizerBase to only the functionality actually required by ARRDE.

This is another conservative cleanup pass. Do not flatten MinimizerBase into ARRDE yet.

Analyze every member, method, type, and piece of state in algorithms/minimizer_base.h.

Determine which items are:

directly required by ARRDE,
required by MinionResult / Options / configuration,
required by the current callback and evaluation flow,
legacy Minion framework infrastructure no longer needed now that ARRDE is the only optimizer.

Remove only items that can be proven unnecessary from repository-wide call/reference analysis.

Pay particular attention to:

unused virtual/framework methods
unused constructors
unused tolerance/convergence machinery
unused best-so-far infrastructure
unused callback infrastructure
unused validation paths
unused state
generic optimizer lifecycle machinery that no longer has multiple implementations
helper functions with zero remaining callers

Do NOT:

flatten MinimizerBase into ARRDE
merge files
change the public ARRDE constructor
change optimization behavior
change RNG behavior
change floating-point expressions
change evaluation order
modify utility.*
modify CEC code
convert to header-only
rename things for style

Preserve MinionResult, Options, and ConfigValue unless they are demonstrably unnecessary to the current ARRDE public API.

For every deletion, report the exact callers/references that prove it is unreachable or unused.

After editing:

bash build.sh
bash run.sh
./build/test_arrde_f24
Compare both outputs against the existing baselines.

Do not commit or push.

Finish with:

files changed
lines removed
every removed symbol and why it is provably unnecessary
remaining responsibilities of MinimizerBase
whether MinimizerBase now appears small enough to flatten into ARRDE in the following pass.
