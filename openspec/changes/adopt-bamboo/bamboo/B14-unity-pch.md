# B14 Unity builds and precompiled headers

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Unity and PCH contract](../design.md#unity-builds-and-precompiled-headers) - [B09 public header verification](B09-public-headers.md)

**Ready for specification review.** Execution depends on B09, B11 and B12 acceptance and implementation authorization.

## Deliverable

Register both features through B02. Apply them only to the effective selection on each target.

| Feature | Behavior |
| --- | --- |
| `unity-build` | Set native `UNITY_BUILD ON`. Keep the consumer's batch size and `SKIP_UNITY_BUILD_INCLUSION` source settings. No configuration call. |
| `pch` | Read the owning project's ordered nonempty list from `bamboo_configure_pch(HEADERS ...)`. Generate a private, C++-only PCH with each selected target's own compile definitions and include paths. The configuration call alone enables nothing. |

Use the B02 reciprocal conflict declarations between Unity and `clang-tidy`, `cppcheck` and `cuda-clang-tidy`. Apply conflicts to effective target selections in both C++ analysis modes. Unity and PCH may be selected together. Use Panda's `cmake/Targets.cmake` as a reference for preserving its mock source exclusions during migration. The adopting project owns the PCH list and the CI control without PCH.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Build combinations | Build a fixture with neither feature, each feature alone and both. Inspect CMake properties and compile commands. Verify the default Unity batch size and an explicit consumer batch size in separate runs. |
| Private PCH and project isolation | Use two libraries with different definitions, an excluded sibling, a linking consumer and a nested project with a different header list. Check header order, separate PCH artifacts and absence of PCH flags on consumers that did not opt in. |
| Languages and source exclusions | In the mixed fixture confirm only C++ invocations use PCH. Check that C and CUDA invocations remain unaffected by PCH, and sources marked `SKIP_UNITY_BUILD_INCLUSION` are compiled separately. |
| Required PCH configuration | Require a configure-time diagnostic for missing or empty configuration when `pch` is selected. Verify an unselected feature and a local exclusion need no PCH configuration. |
| Analyzer conflicts | Exercise each Unity/analyzer pair independently, including both C++ modes. Verify a Unity sibling and an analyzed target that excludes inherited Unity coexist. Repeat with the analyzer excluded from the Unity target. |
| Public header independence | With Unity and PCH enabled on the original library, verify the native B09 check still compiles each selected public header on its own. Introduce a missing include masked by PCH and require the no-PCH control and public header verification to catch it. |

Use the B03 presets for supported configurations. Record the observed commands and diagnostic outcomes. Rerun Panda's mock replacement tests and verify its ordinary build without PCH during M2.2.
