# B12 CUDA static analysis

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Static analysis contract](../design.md#static-analysis) - [B11 C++ analysis](B11-cxx-analysis.md)

**Scope settled.** Execution depends on B04 and B11 acceptance and implementation authorization.

## Deliverable

Register `cuda-clang-tidy` as an independent project default or local target feature with the usual exclusions. Use B11's standalone checks path and the consumer's Clang CUDA build-tree compilation database. Route each selected CUDA translation unit through separate `--cuda-host-only` and `--cuda-device-only` passes. Resolve generated prerequisites before analysis. The C++ analysis mode continues to control only C++.

Adapt Panda's `panda_enable_cuda_static_analysis()` and its Linux and Windows Clang CUDA presets for the test fixtures. Preserve the compiler target and options from the consumer's compilation database. Confirm the effective CUDA pass even when the database command contains a host-only default. The project checks aggregate can be built independently of application binaries. The consumer controls its Clang CUDA toolchain.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| CUDA-only selection | Select `cuda-clang-tidy` without a C++ mode call. An ordinary default build runs both analysis passes once per selected CUDA unit. Inspect logs to verify C++ analyzers stay inactive. |
| Mixed sources and exclusions | Use C++ and CUDA units, with one eligible sibling excluded. Verify each analyzer sees only its selected language and targets. |
| Host and device diagnostics | In separate runs introduce a host-only and a device-only diagnostic. Require the corresponding pass to fail. Fix both and verify a clean run. Run the device case with the host-only default from Panda's preset. |
| Prerequisites | Reject NVCC, missing CUDA language, a disabled database and missing clang-tidy when the feature is effective. In an ordinary NVCC build with the feature off verify that no Clang CUDA setup is required. |
| Build independence | Build the project checks target and verify that generated analysis inputs are ready and that application binaries are unnecessary. |

Record the observed compiler and toolkit versions, both effective analysis commands and the associated diagnostics on Windows and Linux. These cases are compile-time checks and require no physical GPU. Verify Panda's production CUDA-only presets separately during M2.2.
