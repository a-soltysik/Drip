# B04 Pre-project toolchain setup

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Toolchain contract and feasibility evidence](../design.md#toolchain-setup)

**Specification approved.** Execution depends on B01. No implementation authorized.

## Agreed scope

Provide the optional, idempotent `bamboo_setup()` call before the consuming project's language enablement. Support Windows x64 MSVC and Ninja from ordinary PowerShell. Preserve explicitly selected compilers and toolchain files. Loading Bamboo remains inert. Leave other platforms and generators unaffected.

## Panda reference

**Approved adaptation.** Reuse Panda's environment discovery and launcher mechanism. Extend it to CUDA compilation, honor explicit toolchain and compiler selection, and ensure repeated calls are idempotent. Use the existing implementation for routine details within the approved contract.

The local Panda revision `dd0a97c86e7b23c7a342160ab721f506c34976c8` provides `cmake/MsvcEnvironment.cmake` and `cmake/MsvcRun.cmake`. The first locates the Visual Studio installation, captures the developer environment into the build tree and prefixes compile and link launchers. The second restores that environment in separate build processes and forwards arguments and failure status.

The earlier recorded feasibility trial established that the CUDA compiler launcher also needs the environment for separate NVCC builds. The existing Panda script only wraps C and CXX. The approved Bamboo compiler selection contract additionally requires respecting explicit toolchain files and compiler overrides. These deltas must be accounted for when adapting Panda.

## Environment lifetime

**Approved refresh policy.** During each configure run, prepare or capture the selected MSVC environment once and refresh the environment file in the consumer build directory. Repeated setup calls during the same configure run reuse the prepared environment. Separate build processes restore that file through the launchers. Preserve the active compiler and toolchain selection on reconfiguration. A failed refresh must fail configuration.

## Handoff to Luna

Implement the public function and its private helpers in `cmake/Setup.cmake`, with the adapted build-time launcher under `scripts/`. Include the module from the root package entry point. Keep environment files in the consumer build directory. Extend the standalone CTest suite under `tests/unit/setup/` and `tests/integration/setup/` and document the pre-project call in README. Use the B03 setup action and presets for CI where applicable.

## CI test environments

Use B03's Windows presets to select the cases. For the plain-shell cases, start configure and build in separate PowerShell processes from an environment captured before MSVC activation or explicitly isolated from it. Retain the provisioned CMake, Ninja and, for CUDA cases, NVCC. Before each command, verify that `cl.exe` is absent from PATH and `VCToolsInstallDir` is unset. Launching another PowerShell from a developer shell inherits its environment and is insufficient evidence. Use the existing B03 developer environment for the initialized-shell control. The isolation mechanism is an implementation choice.

## Acceptance scope

| Case | Expected result |
| --- | --- |
| Package loading alone | No compiler discovery, environment mutation or launcher installation. |
| Plain PowerShell | Configure with CPM loading Bamboo before the top-level `project()`, then build, reconfigure, clean rebuild and perform a no-op build. Start each command in its own plain PowerShell process. Run the C++ control and verify its output. |
| Mixed CUDA | Configure and build in separate plain PowerShell processes. Compile C++ and CUDA sources with cross-file device references. Verify the device-link step and final executable link in the command log. This case requires NVCC and no physical GPU. |
| Initialized developer shell | Preserve the selected MSVC installation and avoid redundant initialization. |
| Explicit compiler | Exercise command-line, preset, cache, CC and CXX selections in fresh trees, including GNU and an explicit MSVC path. |
| Explicit toolchain file | Leave compiler selection to the file. Verify its chosen compiler remains effective. |
| Missing MSVC | Require an actionable failure without substituting a compiler. Exercise in an isolated fixture, preserving the host installation. |
| Repeated calls and nested loading | Observe one environment preparation and one launcher chain per language, with independent project settings preserved. |
| Environment refresh | Reconfigure the same build tree with a controlled change to the selected developer environment. Verify the refreshed file and subsequent separate build process use the updated values. Verify repeated setup calls within one configure run do not repeat initialization. |
| Existing launchers | Preserve consumer launcher order and arguments. Cover paths with spaces and semicolon-containing arguments. Check actual ccache behavior with B18. |
| Non-Windows or other generator | Compare against a control without setup. Preserve compiler selection and launchers. |

Use the [approved test design](../bamboo-tests.md) and record the shell state, generator, resolved compiler paths, tool versions, executed commands and results. Keep MSVC environment detection and argument handling checks in unit fixtures where practical. Exercise separate process boundaries with real consumer integration cases. B04 verifies launcher composition with a forwarding test launcher and with ccache where available. B18 provides the real compiler-cache exercise. Remote CPM adoption remains covered by the package adoption checks.
