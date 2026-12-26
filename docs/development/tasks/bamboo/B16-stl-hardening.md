# B16 STL hardening

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#standard-library-hardening) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B14 and B15 and implementation authorization.

Register `stl-hardening` with project scope and apply it to registered C++ targets in that project. Detect the actual standard library. Use `_GLIBCXX_ASSERTIONS` for libstdc++ and `_MSVC_STL_HARDENING=1` for MSVC STL. Retain the approved checks for unsupported or conflicting configurations. Keep Panda's existing implementation until migration verifies parity.

- In Release inspect definitions on two registered siblings, an external dependency and a nested project. Repeat with PCH and with sanitizers.
- Reject both target-level list uses. Verify ordinary builds with the feature disabled add no hardening definition.
- Run a valid vector access control and an isolated out-of-bounds diagnostic case with hardening enabled.
- Record actual standard library and toolchain, and the evidence for libc++, NVCC host compatibility and external dependencies. Treat unverified combinations as pending.

Record the tool versions, commands and observed results with the acceptance evidence.
