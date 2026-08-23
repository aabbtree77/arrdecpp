Implement ONLY the first cleanup pass from cleanup-analysis.md.

Remove only the unquestionably dead, standalone code identified in the report.

Specifically:
- remove algorithms/exception.h if confirmed unused
- remove utils/path_utils.h and the unreachable dynamic-library path code if CEC_DATA_ROOT is always defined by the build
- remove the unused CMA-ES/Eigen utility functions and their Eigen dependency
- remove the listed utility functions and overloads with zero call sites
- remove the unused MinimizerBase constructor
- remove findBestPoint
- remove Options::print and Options::set if still confirmed unused

Do NOT:
- flatten the inheritance hierarchy yet
- modify ARRDE algorithm logic
- modify RNG behavior or RNG call order
- remove live-path state
- remove mutation branches yet
- modify benchmark parameters
- change public ARRDE behavior
- modify Git history
- commit or push

Before deleting anything, verify the relevant zero-call-site claims against the current source.

After the changes:
1. run git diff
2. build with the existing build process
3. run the existing ARRDE test
4. report every file/function removed
5. report any deletion that could not be verified
