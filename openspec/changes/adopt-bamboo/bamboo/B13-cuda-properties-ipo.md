# B13 CUDA properties and IPO

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Boolean properties contract](../design.md#boolean-target-properties) - [B03 CUDA runners](B03-ci.md#cuda-installation)

**Scope settled.** Execution depends on B02 and B04 acceptance and implementation authorization.

## Deliverable

Register three independent features through B02. Use native target properties and the project's completed source lists. Add the configuration diagnostics and build fixtures to the Bamboo suite.

| Feature | Behavior |
| --- | --- |
| `cuda-separable-compilation` | Set `CUDA_SEPARABLE_COMPILATION ON` on selected CUDA-compiling targets, including mixed targets and CUDA sources added after registration. Inherited selection leaves C++-only targets alone. |
| `cuda-resolve-device-symbols` | Set `CUDA_RESOLVE_DEVICE_SYMBOLS ON` on explicitly selected targets. Verify device linking can consume CUDA objects from dependencies. Reject project defaults and object library selection. |
| `ipo` | Probe relevant languages through `check_ipo_supported()`. On success set `INTERPROCEDURAL_OPTIMIZATION ON`. On failure report the affected request and probe diagnostic. |

Preserve consumer values for absent or excluded features. Keep CUDA runtime linkage, architecture and build type in the consumer. IPO follows native CMake behavior. Selecting it leaves separable compilation and device symbol resolution under independent control.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Library and executable device link | Compile a static library containing a cross-file device call and link it into an executable. With separable compilation alone, locate device linking on the executable. Select symbol resolution on the library and locate its device-link step. Inspect actual compile and link commands. |
| Source and project boundaries | Inherit separable compilation on a mixed target with CUDA added late. Check a C++-only sibling, excluded sibling and independent nested project. Verify unselected consumer properties stay unchanged. |
| Invalid CUDA requests | Exercise missing CUDA support, project selection of the target-only feature and selection on an object library. Require configure-time diagnostics identifying the failed request. |
| IPO for C++ | In Release, compare an explicitly selected target with excluded and unselected controls. Confirm IPO flags and final linkage on the selected target. Report the native probe diagnostic for an unsupported request. |
| IPO for CUDA | In Release, compare a self-contained CUDA unit with IPO alone against a mixed executable using separable compilation and a cross-file device call. Verify both compile and link. Inspect native LTO flags in compile and device-link commands and check that IPO alone leaves separable compilation unchanged. |
| Runtime linkage | Exercise static and shared CUDA Runtime linkage on both CUDA runners, including IPO and a device-link step. Verify the expected runtime on the final link command. |

Use the minimal CUDA 13.5.1 installation and architecture 89 from B03. Record compiler, CMake and toolkit versions and the actual commands separately for each platform. These are build checks. Device execution and performance measurements are outside the acceptance scope.
