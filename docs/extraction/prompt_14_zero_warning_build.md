# Final Pass — Zero-Warning Build and Documentation Polish

This is the final engineering pass.

The ARRDE extraction is considered complete.

The goal is to leave the repository in a professional release state.

DO NOT modify the optimization algorithm.

DO NOT change RNG behavior.

DO NOT change floating-point expressions.

DO NOT change evaluation order.

DO NOT change the translation-unit layout (arrde.h / arrde.cpp / arrde_utils.cpp).

Preserve the current bit-exact regression.

------------------------------------------------------------
1. Eliminate all compiler warnings
------------------------------------------------------------

Build with

    bash build.sh

Remove every warning that can be removed without changing optimizer
behavior.

Examples include:

- constructor initialization order (-Wreorder)
- ignored return values from fscanf()
- sign-compare warnings
- unused variables
- redundant includes
- any similar diagnostics

For fscanf():

Prefer proper error handling.

Example:

    if (fscanf(...) != expected)
        throw std::runtime_error(...);

Do not silence warnings with casts unless a real fix is impossible.

Do not suppress compiler warnings globally.

Do not add compiler-specific pragmas.

------------------------------------------------------------
2. Archive this final pass
------------------------------------------------------------

Move this prompt and its analysis into

    docs/extraction/

using the same naming convention as previous passes.

Keep the extraction archive consistent.

------------------------------------------------------------
3. Improve README.md
------------------------------------------------------------

Review the README from the perspective of a first-time GitHub visitor.

Improve wording where appropriate.

Add an "Origin" section.

Explain clearly that

- ARRDE was originally developed by
  Khoirul Faiq Muzakka
  as part of the Minion optimization framework.

- This repository is a standalone extraction and simplification of that
  implementation.

Do NOT imply that this repository is the original implementation.

Add a "Development" (or similarly named) section explaining that the
extraction was performed through a sequence of small,
behavior-preserving refactoring passes assisted by

- ChatGPT
- OpenCode
- Ollama
- local Qwen models

Explain that deterministic regression testing was performed after every
cleanup stage.

Do not overemphasize AI.
The original optimizer remains the work of its original author.

------------------------------------------------------------
4. Improve docs/EXTRACTION.md
------------------------------------------------------------

Expand the document into a concise engineering report.

Include:

- project origin
- extraction goals
- validation methodology
- stage summary
- translation-unit/codegen discovery
- final architecture
- repository layout

Add a short section:

"Browsing the extraction history"

containing useful git commands, for example

    git log --oneline --graph --decorate

    git show <commit>

    git diff <commit1> <commit2>

Do NOT include commit hashes.

Do NOT duplicate information already present in README.

------------------------------------------------------------
5. Repository cleanup
------------------------------------------------------------

Ensure the repository root contains only active project files.

Historical material should live under

    docs/
    docs/extraction/

Remove obsolete empty directories.

Check for stale comments mentioning Minion relocation.

Correct grammar or formatting where appropriate.

------------------------------------------------------------
6. Verification
------------------------------------------------------------

Run

    bash build.sh

Run

    bash run.sh

Verify that the historical deterministic regression is still bit-exact.

Only wall-clock time may differ.

------------------------------------------------------------
7. Produce analysis
------------------------------------------------------------

Summarize

- warnings fixed
- documentation improvements
- files moved
- repository cleanup
- build result
- regression result

Do NOT commit.

Do NOT push.

STOP after successful verification.
