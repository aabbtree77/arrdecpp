Analyze this repository for a cleanup whose goal is to extract only ARRDE.

Do not modify any files.

Trace the complete dependency graph required to compile and run ARRDE:
- ARRDE class
- its base classes
- utilities
- RNG
- bounds handling
- CEC wrappers
- headers
- source files
- CMake dependencies

Identify every file, class, function, namespace, include, and dependency that is NOT required by ARRDE.

Pay particular attention to:
- inherited Minion abstractions
- other differential evolution algorithms
- CMA-ES code
- Eigen
- unused declarations in default_options.h
- generic utilities that ARRDE does not actually use.

Report:
1. the minimum source files needed for ARRDE
2. the dependency chain
3. what can be deleted
4. what can be merged into ARRDE.h
5. what can be merged into ARRDE.cpp
6. anything that must remain separate
7. any behavior that could accidentally change during cleanup.

Do not edit files.
