# M2.1 · Testing Bamboo

[Plan](../PLAN.md) · [Bamboo feature contracts](shared-cmake.md)

**Design approved.** Implement this standalone CTest suite in the future Bamboo repository alongside each feature. Keep Drip and Panda out of the test suite. Their migrations in M2.2 and M2.3 provide separate integration evidence.

## What a test proves

Treat a tiny consuming project as the input. Observe what a developer can see after CMake configures it, the build runs or a program executes. Use the public Bamboo entry points. Never call private Bamboo helpers or duplicate their decision logic in the test.

Each CTest name describes one behavior. Keep steps that share state inside one test. For example, `embed-resources.edit-one-input` builds twice, edits one resource, builds again and checks the result. It can run alone, in parallel or with `--rerun-failed`.

## Minimal layout

```text
tests/
  CMakeLists.txt
  support/
    Steps.cmake
  cases/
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

Configure `tests/` as a standalone CMake project with `LANGUAGES NONE` and `enable_testing()`. Consumers fetching Bamboo must never register its own tests, create test options or discover test dependencies. Register cases explicitly with `add_test()`. If registrations repeat, use one local helper accepting the case name and script path. No custom test language, generated test list or extra build target.

Each test runs `cmake -P` in a fresh process. Pass the absolute package source, case work directory, generator and selected toolchain inputs as separate arguments. The script includes `Steps.cmake` and calls ordinary CMake commands. Keep feature-specific observations in the case. Limit shared code to preparing the work directory, running commands and reporting unexpected outcomes. Add Python only for a demonstrated need such as structured trace analysis. Use its standard library.

## Running the suite

From the future Bamboo root, with the compiler environment selected, the baseline workflow is:

```sh
cmake -S tests -B build/tests -G Ninja
ctest --test-dir build/tests --output-on-failure --no-tests=error
ctest --test-dir build/tests -R '^features[.]unknown-name$' --output-on-failure --no-tests=error
ctest --test-dir build/tests --rerun-failed --output-on-failure
```

Allow future presets to wrap these commands. The suite itself has no compilation step. Each test configures its own consumer using the intended generator and compiler. Verify the actual compiler ID in the consumer so a Windows job cannot silently test MinGW in place of MSVC. Test `bamboo_setup()` separately from an ordinary shell.

## Execution contract

1. Allocate `<suite-build>/work/<case-name>/` exclusively to the case. Validate that the path is inside the suite work root before resetting it. Copy the small consumer there. Use separate source and build directories. Modify only the copy. Start each invocation clean and retain its commands, logs and artifacts for inspection until the next run.
2. Load the local Bamboo checkout through its public package entry point for routine cases. Reserve actual CPM resolution for package tests. Use a local archive with a verified checksum and isolated cache for repeatable resolution. Before adoption also test the reviewed remote revision against a fresh cache.
3. Configure first. Build only if the behavior requires it. Run a tiny executable or consumer CTest suite only when observable behavior requires execution. Stop at the first unexpected step. Bound each test with a timeout. No dependence on ordering, global environment changes or another case's outputs.
4. On failure report case name, phase, command, working directory, expected and actual outcome, stdout and stderr. Keep successful output quiet. Make it possible to rerun the failing command directly.
5. A negative case passes only when the intended step fails with a numeric nonzero result and the expected diagnostic. Require stable fragments identifying the subject and reason. Ignore incidental wrapping, paths and compiler wording. A missing executable, timeout, unrelated compiler error or unexpected success fails the test. Avoid using `WILL_FAIL` alone. Pair the failing input with a known-good control.

## First vertical slice

Build the smallest working suite before expanding it. Start with the following cases. Use the actual API under development and add each feature's tests in the same change.

| Case | Arrange and act | Acceptance |
| --- | --- | --- |
| `package.inert` | Load Bamboo from a consumer with its own tests and no selected features. | Configure and build succeed. Original tests, compiler settings and check targets are unchanged. No optional tool is needed. |
| `features.unknown-name` | Configure target `worker` with `warnings` as a control. In a separate build directory pass `warnigns`. | Only the second configuration fails. Its output names `worker`, the misspelling and a supported feature. |
| `features.isolation` | Enable a default, exclude a sibling and leave a third target unregistered. Add a nested consumer with independent settings. | Inspect compiler commands or exercise a controlled diagnostic. Only the intended targets change. Reverse parent and child choices. |
| `features.conflict` | Request Unity and clang-tidy on one target with required tools installed. Repeat with the features on separate targets. | Conflict fails at configure time naming the target and both features. Separate targets build successfully. |
| `embed-resources.edit-one-input` | Build a consumer and unrelated object target. Rebuild unchanged, then edit only the copied payload. | The unchanged build does no compilation or linking. The edit refreshes embedded bytes, recompiles the generated unit and relinks the consumer. Its unrelated objects remain untouched. |
| `package.nested` | Fetch the same Bamboo pin via CPM from a parent and child. Repeat with the child requesting it first. | One package resolution per build tree. Both projects can use the API with isolated options. No duplicate package tests or target collisions. |
| `package.paths` | Copy the consumer to a new source path containing spaces and configure a fresh build tree in a different location. | Both locations build and run. Generated paths reference the current tree. Never move a configured CMake cache. |

### Measuring incremental work

Use the same build tree within one case. Select a deterministic toolchain and disable compiler caching for the basic rebuild check. Cache behavior has its own cases. For Ninja, compare actual compile and link outputs before and after each step. A fixture can expose object paths with `file(GENERATE)` and `$<TARGET_OBJECTS:...>`. Track file existence and high-resolution modification times. If the filesystem lacks sufficient resolution, use a test-only command recorder or a bounded wait for the filesystem clock to advance before editing. Avoid fixed sleeps and timing thresholds. Verify the new program output too. An always-run formatting check is allowed during a no-op build.

### Extending coverage

Use the feature-specific acceptance criteria in [shared-cmake.md](shared-cmake.md) as the checklist. Cover each supported behavior and each documented rejection. Exercise pairs that interact. Avoid a full Cartesian product of unrelated options. Keep optional tool, compiler, CUDA compilation and physical GPU requirements explicit in CTest labels. Select appropriate groups in each environment. A required group with no tests, a missing required dependency or a skipped required GPU run cannot count as passing evidence.

## Acceptance before package adoption

- Run the basic suite on Windows/MSVC and Linux/GCC under WSL. Run it twice, including a parallel run. Run one case independently. Confirm no writes to tracked sources.
- Deliberately change an expected diagnostic to the wrong reason and verify that CTest fails. Restore it and verify an isolated retry. Exercise an intentionally broken dependency edge to prove the incremental check detects stale output.
- Record tool versions, commands, results, excluded groups and remaining gaps. Follow the [approved GitHub Actions matrix](shared-cmake.md#continuous-integration) and record local GPU results separately.

**Design probe only.** A temporary Windows CMake 4.4.2 / Ninja / GCC fixture in a path containing spaces ran two CTest cases concurrently. One verified unchanged object timestamps on a no-op build and exactly one changed object after editing one of two sources. The other matched a deliberate configuration failure. Changing the expected reason made the negative test fail as intended. This tested the approach with synthetic inputs. Bamboo, MSVC, WSL and CPM integration remain to be tested as a suite.
