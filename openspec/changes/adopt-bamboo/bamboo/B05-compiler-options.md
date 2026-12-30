# B05 Compiler options and warnings

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Custom options](../design.md#custom-compiler-options) - [Warning baselines](../design.md#compiler-warnings)

**Specification approved.** Execution depends on B02 acceptance and implementation authorization.

## Agreed scope

Implement `bamboo_compile_options()` with explicit `PRIVATE`, `PUBLIC` or `INTERFACE` visibility and compiler-specific routing. Validate the call structure and preserve the original options for the compiler to diagnose. Keep raw options separate from the independently selectable `warnings` and `warnings-as-errors` features. Warning features apply privately. Cover C++ and CUDA compilation in the first release. Leave C compilation flags under consumer control.

## NVCC host options

The first release accepts `NVCC_HOST_MSVC` and `NVCC_HOST_GCC`. Reject unsupported selectors during call validation. Use CMake 3.31+ and read `CMAKE_CUDA_HOST_COMPILER_ID` after enabling CUDA. Match `MSVC` to `NVCC_HOST_MSVC` and `GNU` to `NVCC_HOST_GCC`. Use the host identity reported by CMake even if it differs from `CMAKE_CXX_COMPILER_ID`. In the mixed C++/CUDA fixture pass distinct marker options through the direct C++ compiler, NVCC and NVCC host selectors. Inspect the compile commands to verify that each marker reaches its intended compiler path and that the host marker is forwarded via `-Xcompiler`. Repeat with MSVC and GCC hosts on the approved CUDA runners.

## Panda reference

Use Panda's `cmake/CompilerWarnings.cmake` at revision `dd0a97c86e7b23c7a342160ab721f506c34976c8` for the established warning patterns. The Bamboo contract adds independent escalation and separate C++ and CUDA routes. Use the approved MSVC, GCC and Clang lists in the feature reference. Keep conformance flags such as `/permissive-` under consumer control. Candidate warnings and full-project Panda findings remain subject to review.

## CUDA warning validation

Use the [approved CUDA baseline](../design.md#compiler-warnings). Run the cases with CUDA Toolkit 13.5.1 on both B03 CUDA runners. Use separate fixtures for a missing explicit kernel launch stream and an unused host parameter. In each fixture verify the expected diagnostic origin and successful compilation with `warnings`, then enable `warnings-as-errors` and require that diagnostic to fail the build. Compile corrected controls with both features. Inspect both command routes. Also check escalation selected alone against a warning already enabled by the consumer. These checks require no device execution.

## Handoff to Luna

Implement the public options command and both warning features in the Bamboo repository, using the approved module layout and B02 registry. Keep compiler and language routing in the shared CMake implementation. Register the cases with the B01 CTest runner. Document the visibility argument, available selectors and independent warning features in the public reference and include a minimal mixed-language example. Use the B03 presets for test evidence. Keep candidate warning investigations in the M2.2 migration scope as specified in the warning reference.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Compile option visibility | Use a compiled library, a linking executable and an unrelated target. With `PRIVATE`, only the library gets the marker. With `PUBLIC`, the library and linking consumer get it. With `INTERFACE`, only the linking consumer gets it. |
| Invalid options API | In separate configurations reject missing, invalid and multiple visibility arguments, an unknown selector and a nonexistent target. Check the target and relevant input in each diagnostic. |
| Invalid raw flag | Forward an invalid raw flag through a valid selector. It reaches the selected compiler, which rejects it at compile time. Supply a valid flag as a passing control. |
| Compiler and language routing | Compare actual commands for C++, CUDA and an ordinary C source in a mixed test target. Each marker reaches the intended route only. Repeat without CUDA enabled in a CPU preset. |
| Warning selection | Check warnings alone, escalation alone, both and neither. With escalation alone, verify a consumer-enabled warning fails the build without adding the Bamboo default warning set. Verify warning flags stay private. |
| Feature inheritance | Extend the B02 integration cases with real warnings. Check inherited defaults, a target excluding only escalation, an unregistered sibling and an independent nested project. Request a misspelled warning feature and require a configuration error. |
| CUDA warning diagnostics | Run the NVCC and host fixtures described above on both CUDA runners and record the actual diagnostic source and outcome. |

Record the toolchain versions, relevant compile commands and expected versus observed diagnostics. Keep results from full-project Panda warning investigations separate from synthetic B05 fixtures.
