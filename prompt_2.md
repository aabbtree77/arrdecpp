Remove only code that is provably unrelated to ARRDE.

Do not redesign ARRDE.
Do not change ARRDE algorithmic behavior.
Do not rename ARRDE APIs yet.
Do not change random number generation.
Do not change population initialization.
Do not change mutation, crossover, selection, restart, or refinement logic.

Remove unused optimizer implementations, declarations, headers, and dependencies.

After the cleanup:
1. build the project
2. run the existing ARRDE test
3. report exactly which files were deleted and why.

If something is ambiguous, leave it alone and report it instead of guessing.
