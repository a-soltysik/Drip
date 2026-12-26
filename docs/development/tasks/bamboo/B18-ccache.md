# B18 Compiler cache

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#compiler-cache) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B04 and B14 and implementation authorization.

Register `ccache` with project defaults and local additions or exclusions. Discover ccache only when selected. Compose existing compiler launchers, keep the MSVC environment wrapper before ccache, and preserve the original chain on exclusion. Cover C, C++ and CUDA separately.

- Exercise inherited and local selection, redundant selection and exclusion, including a consumer-supplied ccache launcher and a nested consumer.
- With an isolated cache, force recompilation of unchanged inputs and verify a measured hit. Edit an included header and verify invalidation. An unchanged build with no compiler invocation gives no cache-hit evidence.
- Inspect MSVC, GCC and NVCC launcher commands. Exercise missing ccache and conflicting cache launchers using the approved diagnostics.

Record the tool versions, commands and observed results with the acceptance evidence.
