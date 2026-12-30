# B15 Sanitizers

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Approved sanitizer contract and support matrix](../design.md#sanitizers) - [B04 toolchain setup](B04-setup.md)

**Planning in progress.** Execution depends on B02 and B04 acceptance and implementation authorization.

## Deliverable

Register `asan`, `ubsan`, `tsan`, `msan` and `lsan` as independently selectable features. Use B02 project defaults and local selections or exclusions. Implement the supported platform/compiler matrix and forbidden pairs from the feature reference. Probe the effective selection with the actual compiler and executable linker. Keep instrumentation private to the selected target and carry its runtime link requirements through libraries to the executable.

Use Panda's `cmake/Sanitizers.cmake` as the implementation reference for compiler probes, compile and link options and the MSVC ASan runtime. Apply the approved MSVC incompatibility diagnostics and keep presets under consumer control. Document the requirement for an instrumented C++ standard library and dependencies for MSan. Keep Compute Sanitizer in B17.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Support matrix | For each supported platform/compiler and sanitizer, compile, link and run a clean control. Verify a separate controlled failure yields the expected sanitizer diagnostic. Check rejection on an unsupported compiler independently of sanitizer conflicts. |
| Combinations | Test the approved forbidden pairs on Linux/Clang, an allowed `asan + lsan + ubsan` triple and a larger set containing a forbidden pair. Verify diagnostics name the conflicting features. |
| Runtime propagation | Link an instrumented static library through a second static library into an executable that excludes the feature. Run a controlled failure in the original library. Verify the executable gets the required runtime while the unrelated executable gets no flags. |
| Linked conflicts | Bring incompatible requirements into one executable from two libraries and require configuration failure. Build a control linking the libraries into separate executables. |
| MSVC ASan | Test `/RTC`, `/ZI` and enabled `/INCREMENTAL` separately. Verify valid settings using `/Zi` and `/INCREMENTAL:NO`. Build and run with the required ASan runtime beside the executable. |
| Mixed compilation and Release | Inspect host flags on a mixed C++/CUDA target and verify they do not leak into NVCC. Add the previously planned Release checks for optimization-sensitive behavior. |
| MSan environment | Run the Linux/Clang case with instrumented dependencies and record the actual environment. A compile/link probe by itself does not establish that the dependencies are instrumented. |

Record command lines, compiler and runtime versions, exit status and diagnostics. Distinguish probe results from execution evidence.
