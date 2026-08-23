# Final Pass — Public API and Identity Cleanup

This is the final cleanup pass before considering the extraction complete.

GOAL

Transform the extracted ARRDE code into a clean standalone library whose
public interface looks intentionally designed rather than inherited from
the old Minion framework.

This is an API cleanup and naming pass, NOT an algorithm refactor.

The optimization algorithm, RNG sequence, floating-point expressions,
evaluation order, and optimization behavior MUST remain unchanged.

If preserving bit-exact regression requires leaving an implementation detail
unchanged, preserve behavior over aesthetics.

------------------------------------------------------------
1. Simplify the public API
------------------------------------------------------------

The public API should expose only what an external user actually needs.

Keep public:

- ARRDE constructor
- optimize()
- Result/configuration types
- utility functions that genuinely belong in the public API

Move to private (or remove if possible):

- initialize()
- adaptParameters()
- onBestUpdated()
- internal helper methods
- DE implementation helpers
- mutable optimization state

Reduce public mutable data members as much as possible.

The optimizer should not expose its internal population, archive,
parameter memories, counters, etc., unless required for correctness.

------------------------------------------------------------
2. Remove Minion identity
------------------------------------------------------------

Rename remaining Minion-specific identifiers.

Examples:

namespace minion
    -> namespace arrde

MinionResult
    -> Result

MinionFunction
    -> ObjectiveFunction

Rename members whose names unnecessarily reference Minion.

Update all comments accordingly.

------------------------------------------------------------
3. Simplify default settings
------------------------------------------------------------

There is only one optimizer.

Remove unnecessary framework-style indirection where appropriate.

If DefaultSettings exists only to return ARRDE defaults,
replace it with a much simpler mechanism while preserving behavior.

Do not redesign option semantics.

------------------------------------------------------------
4. Remove historical comments
------------------------------------------------------------

Delete comments such as

"relocated from MinimizerBase"
"relocated from Differential_Evolution"

Rewrite documentation so it describes the library as if it had always
been ARRDE.

Remove references to Minion from comments unless they are historically
necessary.

------------------------------------------------------------
5. Preserve behavior
------------------------------------------------------------

Do NOT

- change formulas
- change RNG
- reorder random draws
- reorder floating-point operations
- change evaluation order
- redesign APIs beyond visibility/naming cleanup
- inline utility translation units if that risks regression

Preserve the current translation-unit layout that gives bit-exact
historical regression.

------------------------------------------------------------
6. Verification
------------------------------------------------------------

Run:

bash build.sh

bash run.sh

Compare against the historical baseline.

If regression occurs,
STOP and explain exactly which cleanup caused it.

Do not continue modifying code after the first behavioral change.

------------------------------------------------------------
7. Produce analysis

Report:

- renamed identifiers
- methods moved from public/protected to private
- members hidden from the public API
- removed comments
- simplified APIs
- any compatibility-breaking changes
- build result
- regression result

Do not commit.
Do not push.
