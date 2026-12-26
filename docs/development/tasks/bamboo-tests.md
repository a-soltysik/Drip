# M2.1 · Testing Bamboo

[Plan](../PLAN.md) · [Bamboo feature contracts](shared-cmake.md)

**Design approved.** Implement this standalone CTest suite in the future Bamboo repository alongside each feature. Keep Drip and Panda out of the test suite. Their migrations in M2.2 and M2.3 provide separate integration evidence.

## What a test proves

Test C++ through its public API. CMake tests may exercise individual functions directly, including private `_bamboo_*` helpers. This permission does not require a separate test for every function or make internal commands public. Check observable results and diagnostics without duplicating implementation logic.

**Approved CMake unit tests.** Include the module under test directly. Run script-compatible cases with `cmake -P`. Use a minimal configure project when a function needs targets or directory scope. For expected fatal errors, invoke the failing script or configure step in a separate process so the runner can verify its exit status and diagnostic.

**Approved CMake integration tests.** Use a tiny consumer and the public Bamboo entry points. Observe what a developer can see after CMake configures the consumer, the build runs or a program executes.

**Approved CTest names.** Use `<kind>.<functionality>.<behavior>` for standalone Bamboo tests. Map `tests/unit/features/conflict-symmetry.cmake` to `unit.features.conflict-symmetry`. The first two segments match the directory names and corresponding labels. Keep consumer-generated test names under their own contracts.

Each CTest name describes one behavior. Keep steps that share state inside one test. For example, `integration.embed-resources.edit-one-input` builds twice, edits one resource, builds again and checks the result. It can run alone, in parallel or with `--rerun-failed`.

## Minimal layout

**Approved layout.** Group tests by kind first, then by functionality. Keep shared runner code under `tests/support/`.

```text
tests/
  CMakeLists.txt
  CMakePresets.json
  support/
    Steps.cmake
  unit/
    features/
      registration-name.cmake
      conflict-symmetry.cmake
  integration/
    features/
      unknown-name.cmake
      consumer/CMakeLists.txt
    embed-resources/
      edit-one-input.cmake
      consumer/CMakeLists.txt
      consumer/main.cpp
      consumer/payload.txt
    package/
      nested.cmake
      consumer/CMakeLists.txt
      consumer/child/CMakeLists.txt
```

Configure `tests/` as a standalone CMake 3.31+ project with `LANGUAGES NONE` and `enable_testing()`. Consumers fetching Bamboo must never register its own tests, create test options or discover test dependencies. Keep an explicit list of cases in `tests/CMakeLists.txt`. No file discovery, generated test list, custom test language or extra build target.

## Test registration

**Approved test-only helper.** Register each case with `bamboo_add_test(<relative-script> [LABELS ...])`. Define the helper only in the standalone suite. Never load it from the Bamboo package entry point.

```cmake
bamboo_add_test(integration/package/nested.cmake)
bamboo_add_test(unit/features/conflict-symmetry.cmake)
bamboo_add_test(integration/warnings/cuda.cmake LABELS cuda)
bamboo_add_test(integration/compute-sanitizer/memcheck.cmake LABELS cuda gpu compute-sanitizer)
```

Use environment labels and preset filters to select tests. All five shared presets exclude `env-gpu`. Run physical GPU diagnostics with the separate local preset and record device results for acceptance.

**Approved script paths.** Require exactly three components relative to `tests/` matching `<kind>/<functionality>/<behavior>.cmake`, with `unit` or `integration` as the first component. Reject shorter or deeper paths during suite configuration before calling `add_test()`. Report the supplied path and expected form. This rule applies only to registered scripts. Consumer projects, input data and support files may be nested at any depth.

**Approved script names.** Validate `<functionality>` and `<behavior>` separately against `^[a-z][a-z0-9]*(-[a-z0-9]+)*$`. Exclude the final `.cmake` extension from the check. Reject invalid names during suite configuration before registration. Identify the path, invalid component and expected spelling. Never normalize the input.

**Approved reserved functionality names.** Reject `unit`, `integration` and every name beginning with `env-` in the second path component, including names with no corresponding environment label yet. This restriction applies only to `<functionality>`. The same strings remain valid as `<behavior>` and do not generate labels.

**Approved registration checks.** Before calling `add_test()`, validate the path structure and spelling, verify that the script exists under `tests/` and reject directories. Remove the extension and join the three components with dots for the CTest name. Require that name to be unique across the suite, regardless of labels. On any violation stop suite configuration with `FATAL_ERROR`. Identify the supplied path, precise reason and correction. For duplicates include the derived test name.

**Approved environment label registry.** Keep a single closed list, `_BAMBOO_TEST_ENVIRONMENT_LABELS`, in the standalone test infrastructure. Start with `windows`, `linux`, `msvc`, `gcc`, `clang`, `cuda` and `gpu`. Validate every explicit `LABELS` argument against this list before registration. An unknown label causes `FATAL_ERROR` during suite configuration. Report the script path, invalid label and registered choices. Derive kind and functionality from the path independently of this registry.

**Approved environment constraints.** Accept at most one distinct platform (`windows` or `linux`) and one distinct host compiler (`msvc`, `gcc` or `clang`) per case. Omission leaves that category unrestricted. Allow any number of registered tool requirements. Before `add_test()`, reject conflicting values within either category with `FATAL_ERROR` naming the script, category and conflicting values. Validate the declaration independently of the current machine.

Call `add_test()` once with that name and the existing runner command. Set the test's `LABELS` to the first two components plus each validated environment label prefixed automatically with `env-`. Keep the registry and `LABELS` inputs unprefixed. The last example registers `integration.warnings.cuda` with `integration;warnings;env-cuda`. Only explicitly listed test scripts become cases.

Each test runs `cmake -P` in a fresh process. Pass the absolute package source, case work directory, generator and selected toolchain inputs as separate arguments. The script includes `Steps.cmake` and calls ordinary CMake commands. Keep feature-specific observations in the case. Limit shared runner code to preparing the work directory, running commands and reporting unexpected outcomes. Add Python only for a demonstrated need such as structured trace analysis. Use its standard library.

## CTest labels

**Approved for Bamboo's standalone suite.** Give each case a kind (`unit` or `integration`), its functionality and any environment requirements. Match the kind and functionality to the [test layout](#minimal-layout). Add compiler or tool labels when a case requires them. Use `env-cuda` for CUDA toolkit requirements and `env-gpu` for physical device execution. A compile-only CUDA case has no `env-gpu` label. Use anchored patterns because CTest label filters match substrings.

**Approved independent requirements.** Accept `LABELS cuda`, `LABELS gpu` and `LABELS cuda gpu`. Neither implies the other. Emit only the requested environment labels. A test requiring both must declare both.

**Approved external tools.** Add each tool to the shared environment registry when the first module introduces a test requiring it. Pass its unprefixed name via `LABELS` alongside other requirements. For example, B07 adds `clang-format` for real formatter runs and B17 uses `LABELS cuda gpu compute-sanitizer` for a device run. A case that only checks registration without the executable omits the tool requirement.

**Approved tool discovery.** CTest labels select cases only. The shared runner isolates each case, runs commands and reports results. In integration tests, let the production Bamboo module discover and validate its own tools during consumer configuration. Neither the runner nor the test script may preflight those tools or substitute a separately discovered executable. The case script checks dependencies used exclusively by the test and reports any missing test dependency separately from a consumer failure.

**Approved missing-tool behavior.** Register and list tests without probing for case-specific tools. Locally and in CI, if a selected test requires an unavailable tool, fail that test and the CTest run. Name the case, missing executable and remedy. Never skip it automatically. Cases excluded from the run impose no tool requirements.

A negative case that deliberately tests missing-tool handling must control the tool's absence independently of the host installation. Require the expected consumer diagnostic and a passing control. An accidental failure to launch a runner dependency cannot satisfy this check.

| Case | Example LABELS |
| --- | --- |
| Registry validation | `unit;features` |
| Nested package loading | `integration;package` |
| CUDA configuration logic without the toolkit | `unit;cuda` |
| CUDA warning flags without device execution | `integration;warnings;env-cuda` |
| Physical GPU without CUDA Toolkit (filter example) | `integration;device;env-gpu` |
| Compute Sanitizer registration without the tool | `unit;compute-sanitizer` |
| Local Compute Sanitizer device run | `integration;compute-sanitizer;env-cuda;env-gpu;env-compute-sanitizer` |

These labels belong to the outer Bamboo tests. Preserve the separate [consumer Compute Sanitizer contract](shared-cmake.md#nvidia-compute-sanitizer) inside test projects.

For direct builds from the repository root, inspect membership with `ctest --test-dir build/tests -N` and the filters below. Verify each required selection is nonempty and contains only eligible cases. Apply any additional compiler and tool constraints for the selected environment.

```sh
ctest --test-dir build/tests -N -L '^unit$' -L '^features$'
ctest --test-dir build/tests -N -L '^integration$' -L '^package$'
ctest --test-dir build/tests -N -L '^cuda$'
ctest --test-dir build/tests -N -LE '^env-(cuda|gpu)$'
ctest --test-dir build/tests -N -L '^env-cuda$' -LE '^env-gpu$'
ctest --test-dir build/tests -N -L '^env-gpu$' -LE '^env-cuda$'
ctest --test-dir build/tests -N -L '^env-gpu$' -L '^env-cuda$'
ctest --test-dir build/tests -N -L '^env-gpu$'
ctest --test-dir build/tests -N -L '^env-compute-sanitizer$'
```

Check CUDA and GPU selections as their cases land. Listing tests establishes membership only. Run selected tests without `-N` and with `--output-on-failure --no-tests=error` for execution evidence.

## Running the suite

B03 adds [shared presets](bamboo/B03-ci.md#shared-local-and-ci-presets) in `tests/CMakePresets.json`. For example, from the Bamboo root with GCC selected on Linux, run

```sh
cd tests
cmake --preset linux-gcc
ctest --preset linux-gcc --parallel
```

All environments register the same tests. Unfiltered CTest runs include incompatible platform, compiler and hardware cases. Use a matching preset or explicit filters for local execution.

The example above uses `build/linux-gcc/` at the repository root. For direct execution without presets, start at the Bamboo root with the compiler environment selected and use the separate `build/tests/` directory.

```sh
cmake -S tests -B build/tests -G Ninja
ctest --test-dir build/tests -N
ctest --test-dir build/tests -R '^unit[.]features[.]unknown-name$' --output-on-failure --no-tests=error
ctest --test-dir build/tests --rerun-failed --output-on-failure
```

For CUDA cases, forward the [architecture selected by the preset](bamboo/B03-ci.md#shared-local-and-ci-presets) to the consumer configure command via `-DCMAKE_CUDA_ARCHITECTURES=<value>`. The standalone suite uses `LANGUAGES NONE` and does not detect a GPU itself.

For single-configuration consumers, pass `-DCMAKE_BUILD_TYPE=Debug` to the consumer configure command unless the case specifies another build type. Pass only the chosen value. A dedicated Release case must explicitly select `Release`. Setting a cache entry only on the outer suite does not configure its child projects.

The suite itself has no compilation step. For preset runs, forward the explicit CXX and applicable CUDA and CUDA host compiler selections from the suite to each consumer before language enablement. Each consumer test uses the selected compiler and inherits the suite generator by default (Ninja for all presets). A case testing another generator may override it for that consumer alone. Verify the actual compiler ID in the consumer so a Windows job cannot silently test MinGW in place of MSVC. Test `bamboo_setup()` separately from an ordinary shell.

## Test consumer language standards

**Approved defaults.** Set these properties on compiled test targets for each language they use. A dedicated case may override the defaults. Keep the settings in the test consumers. The production Bamboo package must preserve each consumer's language choices.

| Translation unit | Standard | Required | Extensions |
| --- | --- | --- | --- |
| C++ | `CXX_STANDARD 23` | `CXX_STANDARD_REQUIRED ON` | `CXX_EXTENSIONS OFF` |
| CUDA | `CUDA_STANDARD 20` | `CUDA_STANDARD_REQUIRED ON` | `CUDA_EXTENSIONS OFF` |

## CUDA Runtime linkage

**Approved test default.** Set `CUDA_RUNTIME_LIBRARY Static` on CUDA test executables. B13 also exercises `CUDA_RUNTIME_LIBRARY Shared`, including separable compilation, device linking and IPO. Individual fixtures may override the test default. Preserve consumer-selected runtime linkage in the production package.

## Parallel execution

**Approved default.** Run independent CTest cases concurrently, using all available logical processors by default. Limit each consumer Ninja build to one job, for example with `cmake --build <consumer-build> --parallel 1`. Apply this limit to test builds only. A case that verifies parallel work inside one build may override the inner limit for that case alone. For B11, demonstrate concurrent analyzer work within the same consumer, independently of other running CTest cases.

## Execution contract

1. Allocate `<suite-build>/work/<case-name>/` exclusively to the case. Validate that the path is inside the suite work root before resetting it. For cases with a consumer, copy it there. Use separate source and build directories. Modify only the copy. Start each invocation clean and retain its commands, logs and artifacts for inspection until the next run.
2. CMake unit tests may include the module under test directly. Load the local Bamboo checkout through its public package entry point for consumer integration cases. Reserve actual CPM resolution for package tests. Use a local archive with a verified checksum and isolated cache for repeatable resolution. Before adoption also test the reviewed remote revision against a fresh cache.
3. For project-based cases, configure first. Build only if the behavior requires it. Run a tiny executable or consumer CTest suite only when observable behavior requires execution. Stop at the first unexpected step. Bound each test with a timeout. No dependence on ordering, global environment changes or another case's outputs.
4. On failure report case name, phase, command, working directory, expected and actual outcome, stdout and stderr. Keep successful output quiet. Make it possible to rerun the failing command directly.
5. A negative case passes only when the intended step fails with a numeric nonzero result and the expected diagnostic. Require stable fragments identifying the subject and reason. Ignore incidental wrapping, paths and compiler wording. A missing executable, timeout, unrelated compiler error or unexpected success fails the test. Avoid using `WILL_FAIL` alone. Pair the failing input with a known-good control.

## First vertical slice

Build the smallest working suite before expanding it. Start with B01 package cases. In B02 follow the [feature test split](bamboo/B02-features.md#b02-test-coverage) and use synthetic features only in unit tests. Add the public consumer scenarios below as their production features arrive. Exercise real warnings in B05, Unity with clang-tidy in B14 and resource embedding in B21.

| Case | Arrange and act | Acceptance |
| --- | --- | --- |
| `integration.package.inert` | Load Bamboo from a consumer with its own tests and no selected features. | Configure and build succeed. Original tests, compiler settings and check targets are unchanged. No optional tool is needed. |
| `integration.features.unknown-name` | Configure target `worker` with `warnings` as a control. In a separate build directory pass `warnigns`. | Only the second configuration fails. Its output names `worker`, the misspelling and a supported feature. |
| `integration.features.isolation` | Enable a default, exclude a sibling and leave a third target unregistered. Add a nested consumer with independent settings. | Inspect compiler commands or exercise a controlled diagnostic. Only the intended targets change. Reverse parent and child choices. |
| `integration.features.conflict` | Request Unity and clang-tidy on one target with required tools installed. Repeat with the features on separate targets. | Conflict fails at configure time naming the target and both features. Separate targets build successfully. |
| `integration.embed-resources.edit-one-input` | Build a consumer and unrelated object target. Rebuild unchanged, then edit only the copied payload. | The unchanged build does no compilation or linking. The edit refreshes embedded bytes, recompiles the generated unit and relinks the consumer. Its unrelated objects remain untouched. |
| `integration.package.nested` | Fetch the same Bamboo pin via CPM from a parent and child. Repeat with the child requesting it first. | One package resolution per build tree. Both projects can use the API with isolated options. No duplicate package tests or target collisions. |
| `integration.package.paths` | Copy the consumer to a new source path containing spaces and configure a fresh build tree in a different location. | Both locations build and run. Generated paths reference the current tree. Never move a configured CMake cache. |

### Measuring incremental work

Use the same build tree within one case. Select a deterministic toolchain and disable compiler caching for the basic rebuild check. Cache behavior has its own cases. For Ninja, compare actual compile and link outputs before and after each step. A fixture can expose object paths with `file(GENERATE)` and `$<TARGET_OBJECTS:...>`. Track file existence and high-resolution modification times. If the filesystem lacks sufficient resolution, use a test-only command recorder or a bounded wait for the filesystem clock to advance before editing. Avoid fixed sleeps and timing thresholds. Verify the new program output too. An always-run formatting check is allowed during a no-op build.

### Extending coverage

Use the feature-specific acceptance criteria in [shared-cmake.md](shared-cmake.md) as the checklist. Cover each supported behavior and each documented rejection. Exercise pairs that interact. Avoid a full Cartesian product of unrelated options. Keep optional tool, compiler, CUDA compilation and physical GPU requirements explicit in CTest labels. Select appropriate groups in each environment. A required group with no tests, a missing required dependency or a skipped required GPU run cannot count as passing evidence.

## Acceptance before package adoption

- Run the basic suite on Windows/MSVC and Linux/GCC under WSL. Run it twice, including a parallel run. Run one case independently. Confirm no writes to tracked sources.
- Deliberately change an expected diagnostic to the wrong reason and verify that CTest fails. Restore it and verify an isolated retry. Exercise an intentionally broken dependency edge to prove the incremental check detects stale output.
- Record tool versions, commands, results, excluded groups and remaining gaps. Follow the [approved GitHub Actions matrix](shared-cmake.md#continuous-integration) and record local GPU results separately.

**Design probe only.** A temporary Windows CMake 4.4.2 / Ninja / GCC fixture in a path containing spaces ran two CTest cases concurrently. One verified unchanged object timestamps on a no-op build and exactly one changed object after editing one of two sources. The other matched a deliberate configuration failure. Changing the expected reason made the negative test fail as intended. This tested the approach with synthetic inputs. Bamboo, MSVC, WSL and CPM integration remain to be tested as a suite.
