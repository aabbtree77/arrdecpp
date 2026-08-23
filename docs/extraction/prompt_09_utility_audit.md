The inheritance flattening is complete and committed.

Current architecture:

ARRDE
  ↓
utility.*

CEC benchmark code is separate and must not be modified.

The optimizer is now a single standalone ARRDE class. There are no remaining optimizer framework/base classes.

Next task: audit and minimize utils/utility.h and utils/utility.cpp.

Goal: retain only utilities genuinely required by ARRDE and the remaining public optimizer API.

First perform a repository-wide reference analysis across:

algorithms/
test_arrde_f24.cpp
cec/
build/source files

For every function, type, constant, and global in utility.h/.cpp, classify it as:

required by ARRDE,
required by the public ARRDE API,
required by the CEC benchmark subsystem,
genuinely unused.

Pay particular attention to:

random_choice overloads
sampling functions
statistics functions
argsort
findMin
findArgMin
findArgMax
bound enforcement variants
RNG functions
thread-local RNG state
MinionFunction

Remove only code that is provably unused by the repository.

Important:

Do not assume something is unused merely because ARRDE does not call it. The CEC subsystem and test driver must be checked too.

Do not rewrite surviving utilities.

Do not change RNG implementation or RNG state semantics.

Do not change random-number distributions.

Do not change function signatures that are still publicly required.

Do not modify CEC benchmark implementation.

Do not move utilities into ARRDE yet.

Do not convert anything to header-only yet.

This is strictly a dead-code removal pass.

For every deleted utility, provide its complete repository-wide reference evidence.

After editing:

bash build.sh
bash run.sh
./build/test_arrde_f24
Compare both outputs against the established baselines.

Do not commit or push.

Finish with:

original utility line counts
final utility line counts
every deleted symbol and why it is safe
every surviving utility and its caller(s)
whether utility.* is now small enough to consider merging into ARRDE in the following architectural pass.
