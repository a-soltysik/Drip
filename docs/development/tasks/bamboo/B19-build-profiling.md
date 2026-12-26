# B19 Build profiling

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#build-profiling-level-1-approved) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B02 and implementation authorization.

Register `build-profiling` with top-level scope. Use CMake 4.3+ instrumentation with the approved hooks. Produce `bamboo/profiling/build-trace.json` and `bamboo/profiling/build-report.txt` in the build tree. Compare wall time and accumulated worker time separately, along with counts, slow units and link time by target.

- Exercise both direct Ninja and `cmake --build` with a clean build, a no-op rebuild and a one-source edit. Compare reported results with trace events.
- Keep both outputs from the last build that compiled or linked when a build does no such work. Verify the next source edit refreshes both.
- With CMake 3.31.x, verify ordinary configurations and the documented failure for explicit profiling. An ordinary build with the feature disabled produces no reports.

Record the tool versions, commands and observed results with the acceptance evidence.
