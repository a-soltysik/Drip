# B11 C++ static analysis

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Static analysis contract](../design.md#static-analysis) - [B10 compilation database](B10-compile-commands.md)

**Scope settled.** Execution depends on B07 and B10 acceptance and implementation authorization.

## Deliverable

Register the independently selectable `clang-tidy` and `cppcheck` features through B02. Implement the existing project-level mode API. Default to `INTEGRATED` and validate an explicit `bamboo_configure_static_analysis(MODE ...)` call before feature selection. Keep the chosen mode local to each project.

| Mode | Implementation |
| --- | --- |
| `INTEGRATED` | Attach each selected tool through `CXX_CLANG_TIDY` or `CXX_CPPCHECK`. Let the native build determine which translation units need recompilation. |
| `STANDALONE` | Read the build-tree compilation database directly. Run the selected C++ analysis in parallel through the existing project checks aggregate. Schedule generated inputs ahead of analysis. Keep the aggregate buildable without compiling or linking application binaries. |

Build on Panda's `cmake/StaticAnalysis.cmake` for tool invocation, the Windows MSVC driver environment and generated inputs. Use the existing checks dependency model and keep case selection scoped to opted-in C++ targets of the owning project. Keep ordinary C++ analysis usable when source-root publication is disabled. Preserve Panda's dedicated quality command until migration proves the replacement. CUDA-specific work belongs to B12.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Mode and tool selection | Test each tool alone and both together, configuration alone, omitted mode and invalid mode. Missing tools fail only when selected. |
| Integrated incremental build | Build a fixture, build it again unchanged, then edit one private C++ source. Log analyzer invocations and require no invocation on the unchanged build and only the affected translation unit after the edit. |
| Standalone default build | Build without an explicit target, first with analysis alone and then with formatting and text checks. Run once per project even on a no-op rebuild. Observe overlapping analysis of independent translation units within one build. Confirm integrated hooks stay inactive. |
| Standalone aggregate | Build the project checks target with source-root publication disabled. Verify that generated headers are ready, the database used is in the build tree and no application objects or binaries are required. |
| Diagnostic and recovery | Run a deliberate diagnostic for each tool, require the build to fail, then fix the source and verify the same build command passes. |
| Target and project isolation | Check selected and excluded targets, separate C++ and CUDA inputs, and a parent and child using different modes. Repeat without CUDA enabled. |

Run the C++ cases on Windows/MSVC and Linux/GCC. Record tool versions, actual command lines, generated dependencies and analysis invocations. Keep analyzer caching and Panda migration out of the B11 implementation.
