# B03 CI and test presets

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Test design](../bamboo-tests.md)

**Specification approved.** Execution depends on B01. No implementation authorized.

## Agreed scope

Follow the [approved workflow triggers, concurrency rules and six-job matrix](../design.md#continuous-integration). GitHub Actions provisions the environment and calls presets. CMake and CTest own [case selection](../bamboo-tests.md#ctest-labels) and consumer assertions. Preserve the standalone suite under `tests/`.

Require CMake and CTest 3.31 or newer for all jobs. Verify the actual compiler in every job. Each NVCC job must compile and link a real mixed-language example without executing GPU kernels. CPU jobs must work without CUDA. Extend coverage as the corresponding Bamboo tasks deliver their tests.

## CMake versions

**Approved matrix.** Run each of the five shared presets with the latest stable CMake and matching CTest. The sixth job runs CMake and CTest 3.31.x on Linux with GCC. Both Linux/GCC CPU jobs use `cmake --preset linux-gcc` and `ctest --preset linux-gcc --parallel` from `tests/` in their respective workspaces. Provision the version in the environment. Keep the same test selection and vary the expected outcome inside version-sensitive cases. Keep package loading and default configuration working at the minimum. Verify that explicitly requesting a feature requiring newer CMake produces its documented diagnostic. For example, B19 must reject `build-profiling` on 3.31.x and leave ordinary builds unaffected.

## Runner images

**Approved policy.** Use explicit Ubuntu and Windows generation labels for GitHub-hosted runners across the six jobs. Avoid moving `-latest` aliases. The image contents can still change within a generation. Verify the actual host compilers against the pinned toolkit during each NVCC job.

**Approved Linux runner.** Use `runs-on: ubuntu-26.04` for both `linux-gcc` jobs, `linux-clang` and `linux-gcc-cuda`. This image choice applies to CI only.

**Approved Windows runner.** Use `runs-on: windows-2025` for `windows-msvc` and `windows-msvc-cuda`. Verify the installed MSVC version on the runner before accepting the CUDA toolchain.

## Tool versions

**Approved mixed policy.** Use the CMake and CTest versions above. Use the runner's installed Ninja and its default version of the compiler family selected by the preset (MSVC, GCC or Clang). Pin [CUDA Toolkit 13.5.1](https://developer.nvidia.com/cuda-13-5-1-download-archive) in both NVCC jobs. This CI pin does not set a minimum CUDA version for consumers. Decide diagnostic tool versions with their respective feature tasks.

Each job must log the versions actually used for configuration, compilation and testing, including Ninja, the selected host compiler, NVCC and toolkit where applicable, and diagnostic tools exercised by that job. Check compiler identities in the consumer. Keep CPU jobs independent of CUDA.

## Panda reference

**Approved reuse policy.** Adapt Panda's existing `.github/workflows/tests.yml` and `.github/actions/setup/action.yml` at revision `dd0a97c86e7b23c7a342160ab721f506c34976c8`. Follow its matrix, composite action, tool provisioning, caching, environment export and logging patterns. Use the same action revisions as the reference where compatible. Follow the Bamboo contracts in this card for the intentional differences. Routine YAML structure, shell commands and helper details are implementation choices.

| Area | Bamboo-specific adaptation |
| --- | --- |
| Triggers | All six entries on PRs, master pushes and manual dispatch, with approved concurrency rules. |
| Matrix | Five shared presets plus the CMake 3.31.x Linux/GCC job. |
| Execution | Configure and invoke CTest from `tests/`. Individual cases configure and build their own consumers. |
| Tool provisioning | Approved compiler families and CMake versions, CUDA 13.5.1 and minimal components. |
| Caches | CPM downloads and CUDA Toolkit, isolated case work trees and ordinary builds without ccache. |
| Product dependencies | Only Bamboo test dependencies. Panda's Vulkan, display, benchmark, documentation and coverage infrastructure is outside B03. |

## Workflow layout

**Approved composite action.** Keep environment provisioning in `.github/actions/setup/action.yml` and the test workflow in `.github/workflows/tests.yml`. The workflow owns triggers, concurrency, matrix entries, preset invocation and job results. The local composite action prepares the requested tools and MSVC environment, installs CUDA when requested and reports the resulting tool versions. Keep test selection in CTest presets and test assertions in the suite.

## Host environment provisioning

**Approved setup-cpp usage.** Use [aminya/setup-cpp](https://github.com/aminya/setup-cpp) to prepare the C++ toolchain and build tools, following Panda's `.github/actions/setup/action.yml` at revision `dd0a97c86e7b23c7a342160ab721f506c34976c8`. Preserve the approved mixed version policy above. Set `vcvarsall: true` for ordinary Windows jobs in B03 so they can build before B04 exists. B04 exercises `bamboo_setup()` from an uninitialized PowerShell environment and also verifies compatibility with an initialized environment. CUDA installation follows the separate contract below.

## CUDA installation

**Approved method.** In `linux-gcc-cuda`, install the pinned toolkit using APT and the [official NVIDIA repository for Ubuntu 26.04](https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2604/x86_64/). In `windows-msvc-cuda`, run the [official NVIDIA installer](https://docs.nvidia.com/cuda/cuda-installation-guide-microsoft-windows/index.html) for the pinned release in silent mode (`-s`). Keep installation in CI provisioning. Do not install CUDA in CPU jobs.

**Approved minimal installation.** Request only the following components and their required dependencies. Keep profiling tools, GPU diagnostics and unrelated numerical libraries outside the default installation.

| Job | Requested components | Version evidence |
| --- | --- | --- |
| `linux-gcc-cuda` | `cuda-minimal-build-13-5=13.5.1-1` | Record the installed APT package version and resolved NVCC version. |
| `windows-msvc-cuda` | Run the 13.5.1 installer with `-s nvcc_13.5 cudart_13.5 cccl_13.5` | Record the installer release and resolved NVCC version. |

B03 verifies mixed compilation and final linking on each runner. When B13 lands, repeat with separable compilation, device linking and IPO using the same minimal installation. Inspect actual commands. If a component is missing, record the failing command and evidence for the specific addition before expanding the installation.

## Mixed CUDA smoke test

**Approved scope.** Register a [consumer integration case](../bamboo-tests.md#test-registration) with `LABELS cuda` and no GPU requirement. Both CUDA presets must select it. Use a minimal consumer of the B01 package with these files.

| File | Responsibility |
| --- | --- |
| `CMakeLists.txt` | Enable CXX and CUDA. Apply the [test consumer language standards](../bamboo-tests.md#test-consumer-language-standards). Build one executable from both translation units and select `CUDA_RUNTIME_LIBRARY Static` following the [test default](../bamboo-tests.md#cuda-runtime-linkage). |
| `main.cpp` | Include `Kernel.cuh` and call the host function so the linker must resolve it from the CUDA object. |
| `Kernel.cuh` | Keep the host declaration valid in both C++23 and CUDA C++20. |
| `Kernel.cu` | Include the shared declaration and CUDA runtime headers. Define a real kernel and its host launch function. |

**Exit check.** Configure and build only. Capture the C++ and NVCC compilation commands and final link evidence on both runners. Check the target properties and compiler commands for C++23 on `main.cpp` and CUDA C++20 on `Kernel.cu`. Verify MSVC on Windows or GNU on Linux, NVIDIA CUDA with the intended host compiler, architecture 89, static CUDA Runtime linkage and a linked executable. A missing case, compiler mismatch, failed compilation or unresolved symbol fails the job. Do not execute the binary. Reserve cross-file device calls, separable compilation, device linking and IPO for B13.

## Shared local and CI presets

**Approved.** For each matrix entry, use the same named configure and test presets locally and in GitHub Actions. Keep provisioning and runner resource allocation in the environment. Do not duplicate presets under CI-specific names or override test selection in the workflow.

**Approved configure preset inheritance.** Define the generator and binary directory once in a hidden `base` configure preset. Each host preset inherits `base`. Each CUDA variant inherits its matching host preset and adds NVCC requirements. Keep CUDA requirements out of the parent presets.

**Approved test preset inheritance.** In `testPresets`, put shared reporting and execution settings in a hidden `base`. Derive two hidden presets directly from it. `cpu` excludes labels matching `^env-(cuda|gpu)$`. `cuda` requires `^env-cuda$` and excludes `^env-gpu$`. Each visible test preset references its same-named configure preset. Platform and compiler restrictions must preserve these selections.

**Approved platform and compiler filtering.** Register the same full suite in every environment. Enforce [label constraints](../bamboo-tests.md#test-registration) uniformly in `bamboo_add_test()`. Never condition registration on the current platform or compiler. Each visible CTest preset excludes incompatible `env-windows`, `env-linux`, `env-msvc`, `env-gcc` and `env-clang` labels while preserving the CPU or CUDA rules. Cases without a platform or compiler restriction remain eligible for that dimension.

| Configure and test preset | Configure preset inherits | Test preset inherits | Environment |
| --- | --- | --- | --- |
| `windows-msvc` | `base` | `cpu` | Windows with MSVC |
| `windows-msvc-cuda` | `windows-msvc` | `cuda` | Windows with MSVC and NVCC |
| `linux-gcc` | `base` | `cpu` | Linux with GCC |
| `linux-gcc-cuda` | `linux-gcc` | `cuda` | Linux with GCC and NVCC |
| `linux-clang` | `base` | `cpu` | Linux with Clang |

**Approved compiler selection.** Set `CMAKE_CXX_COMPILER` explicitly in the host configure presets and `CMAKE_CUDA_COMPILER=nvcc` in the CUDA variants.

| Preset | CXX compiler | CUDA compiler |
| --- | --- | --- |
| `windows-msvc` | `cl` | unset |
| `windows-msvc-cuda` | inherit `cl` | `nvcc` |
| `linux-gcc` | `g++` | unset |
| `linux-gcc-cuda` | inherit `g++` | `nvcc` |
| `linux-clang` | `clang++` | unset |

Forward the explicit compiler selections to the nested consumer configure commands before language enablement. Check the actual compiler IDs and resolved paths in the consumers. Verify the host compiler used by NVCC in the mixed smoke test.

**Approved CUDA host compiler.** Set `CMAKE_CUDA_HOST_COMPILER=cl` in `windows-msvc-cuda` and `CMAKE_CUDA_HOST_COMPILER=g++` in `linux-gcc-cuda`. Forward the selection before enabling CUDA in the consumer. Verify from the compiler invocation that NVCC uses the same host toolchain as the C++ translation unit. Keep this setting in the test infrastructure.

**Approved CUDA architectures.** Set `CMAKE_CUDA_ARCHITECTURES=89` in both `windows-msvc-cuda` and `linux-gcc-cuda` for local and CI compilation. Use `native` in the separate local GPU diagnostics preset outside the matrix. Forward each value to CUDA test consumers before they enable CUDA. Keep CPU presets free of CUDA settings. The Bamboo package must leave architecture selection to its consumers.

**Approved preset location.** Keep one shared file, `tests/CMakePresets.json`, next to `tests/CMakeLists.txt`. Run preset commands from `tests/` locally and set `working-directory: tests` for the corresponding GitHub Actions steps. Keep the root package entry point independent of the test suite. Preserve [direct commands from the repository root](../bamboo-tests.md#running-the-suite).

**Approved generator.** Set `"generator": "Ninja"` for every configure preset, including CUDA and local GPU presets. Pass the suite generator to each consumer by default. A dedicated generator-specific case may explicitly select another generator for its own consumer without changing the suite preset.

**Approved build directories.** Set `binaryDir` to `${sourceDir}/../build/${presetName}` for each configure preset. With `tests/` as the source directory, each preset owns `build/<presetName>/` at the Bamboo repository root, including its cache and case work directories. Ignore `/build/` in Bamboo's root `.gitignore`. Keep `build/tests/` for the direct B01 commands.

**Approved build configuration.** Default single-configuration test consumers to `Debug`. Let individual cases select another configuration. Run dedicated `Release` cases inside the applicable jobs for IPO (B13), optimization-sensitive sanitizer behavior (B15) and STL hardening (B16). The suite uses `LANGUAGES NONE`. The production package leaves the build type under consumer control.

## Parallel execution

**Approved strategy.** Use [parallel CTest cases with one Ninja job per consumer build](../bamboo-tests.md#parallel-execution) locally and in CI. Default CTest concurrency to the number of logical processors available to the job. Apply no fixed ceiling or separate CUDA cap. Use `ctest --preset <name> --parallel` for native automatic scheduling. Outside a job server, CTest uses at least two slots even on a single processor. Omit the numeric value for automatic scheduling. Retain explicit user overrides. Introduce lower defaults only if actual runs demonstrate a resource problem. Record the available processor count and effective parallelism with the results.

## CI caches

**Approved cache scope.** Cache downloaded CPM sources and the pinned CUDA Toolkit installation with GitHub Actions cache. Preserve the [isolated package tests](../bamboo-tests.md#execution-contract), including fresh-cache and checksum cases. Keep ordinary test builds free of compiler caching and leave ccache verification to B18. Do not cache configured build trees, object files or test work directories.

Use Panda's CPM cache key pattern based on the dependency declarations and bootstrap used by the suite. For CUDA, reuse Panda's exact-hit cache pattern with the selected runner image, x64, pinned toolkit version and component set in the key. Increment the key when the installation layout changes. Follow Panda's post-restore steps for exposing the toolkit path in the environment and validating the installed compiler and required files.

Verify both an installation or download on a cache miss and reuse on a cache hit. The restored CUDA environment must pass the same version checks and mixed smoke test as a fresh installation.

## Scope of CI verification

Check each job's selection and results independently. Omit automated comparisons of the union of preset selections against the full test inventory. No aggregate coverage job or cross-job artifact exchange is required for this purpose.

## Handoff to Luna

**Deliverable.** After B01 acceptance and implementation authorization, create `tests/CMakePresets.json`, `.github/workflows/tests.yml` and `.github/actions/setup/action.yml` in the Bamboo repository. Extend the B01 runner and test registration for explicit compiler forwarding, preset selection and the mixed CUDA smoke case. Update the README with matching local commands and prerequisites. Keep all test work under the selected build directory. Use B01 package cases to establish the C++ compiler identity in each CPU job. Use the mixed smoke case for both CUDA jobs. Report all six job results and any unavailable local device evidence separately.

Use the approved Panda reference for routine implementation details. Further design review is required only if an implementation exposes a material conflict with the approved contracts.

## Acceptance evidence

Inspect the CUDA consumer cache and actual NVCC commands on both runners. Verify architecture 89 and a successful mixed build without GPU detection or execution. Separately verify `native` on a local GPU host and record the detected architecture and device results. Check that loading the package preserves a consumer-supplied architecture and leaves an unset value unset before CUDA language enablement.

For both NVCC jobs, verify the installed toolkit release is 13.5.1 and the consumer uses its compiler. Record the resolved compiler path and version separately. NVIDIA's [13.5.1 component manifest](https://developer.download.nvidia.com/compute/cuda/redist/redistrib_13.5.1.json) lists NVCC 13.5.79. Require successful mixed C++/CUDA compilation and linking on both images before reporting compatibility.

Record the actual CMake and CTest versions for each job. Verify the compatibility job uses 3.31.x for suite and consumer configuration and reports GNU as the C++ compiler. Verify both Linux/GCC CPU jobs select the same test names at the same revision. Record their results separately, including the expected outcome of each version-sensitive case.

On a worker with capacity for multiple cases, record overlapping execution of two independent CTest cases and the single-job build commands for their consumers. Run each case alone and verify the same outcomes.

Compare unfiltered `ctest --test-dir build/<presetName> -N` inventories from the repository root across all six builds at one revision. Require identical test names. Then check each preset against platform-only, compiler-only and combined controls. A Windows/MSVC CPU case runs only under `windows-msvc`. Its counterpart requiring CUDA runs only under `windows-msvc-cuda`. Verify Linux GCC and Clang cases stay separate.

Inspect all five test preset selections. Verify the three bases stay hidden. Include controls for a plain case, a `cuda` functionality label without toolkit requirements, a toolkit-only case, a GPU-only case and a case requiring both. CPU presets select the first two controls. CUDA presets select only the toolkit-only control. Neither group selects a physical GPU case.

Verify `base` stays hidden. Compare each host preset with its CUDA variant. Require the same host compiler family and distinct build trees. Confirm only the CUDA variant needs NVCC.

Inspect the consumer cache for `CMAKE_BUILD_TYPE=Debug` on a default Ninja case. Configure an isolated consumer with an explicit `Release` override and verify its cache reports `Release`. Confirm the override leaves the default case unchanged.

Verify `CMAKE_GENERATOR` is `Ninja` in the suite and ordinary consumer caches for each preset. Record the Ninja version. For generator-specific exceptions record the expected and observed consumer generator.

Configure two available presets successively in the same checkout. Check each cache and case work directory resides under its own preset name. Return to the first preset and verify its original toolchain and test selection remain intact.

From `tests/`, verify `cmake --list-presets` and `ctest --list-presets` expose the matching preset for each supported environment. Confirm the direct B01 commands still work from the root.

For each job record the preset name and commands needed to reproduce it. Compare `ctest --preset <name> -N` case lists locally and in CI at the same revision with matching tools. Record discrepancies or unavailable local environments.

Record the selected cases and duration for each of the six jobs. Verify nonempty selections, failure isolation and cancellation of superseded runs. Keep local device evidence separate from CI compile and link results.
