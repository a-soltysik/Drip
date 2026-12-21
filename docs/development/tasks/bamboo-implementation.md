# M2.1 · Bamboo task queue

[Plan](../PLAN.md) · [Feature reference](shared-cmake.md#feature-reference) · [Test design](bamboo-tests.md)

**Proposed order for owner review. No implementation authorized.** These tasks belong in the future Bamboo repository. M2.2 migrates Panda and M2.3 migrates Drip separately. Do not edit either consumer during M2.1. The M1.4 review in the main plan remains a prerequisite.

## Handoff to Luna

Take one approved row at a time. Read the linked contract and its acceptance cases before editing. The dependencies column lists completed prerequisites. Independent rows may be reviewed separately. Use the approved [layout](shared-cmake.md#repository-layout) and [failure policy](shared-cmake.md#approved-public-api). Keep a single source of feature names in module registrations.

Each row includes implementation, automated positive and negative tests in the same change, and the affected user documentation. Run the relevant CTest cases alone and in the suite. Record revision, tools, commands, observed outcomes and untested environments. Report build, runtime and GPU results separately. A skipped case remains open. Ask the owner about unresolved public behavior or dependencies before implementing the affected part. Do not silently relax validation to make a test pass.

## Foundation

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B01 | M1.4 review | Create the [package and test entry points](#b01-package-and-test-entry-points), MIT license and consumer smoke tests. |
| B02 | B01 | Implement [feature registration and selection](#b02-feature-registration-and-selection). Verify inheritance, diagnostics and isolation with test-only features. |
| B03 | B01 | Establish [CI](shared-cmake.md#continuous-integration) and test presets. Prove the intended compiler in each job, include a real compile/link smoke case in each CUDA job, and extend selections as later cases land. Run no GPU kernels in these jobs. |
| B04 | B01 | Implement [pre-project setup](shared-cmake.md#toolchain-setup). From plain PowerShell configure, build and rebuild C++ and mixed CUDA targets in separate processes. Preserve explicit compiler choices and initialized shells. Check Linux remains unaffected. |
| B05 | B02 | Implement [custom options](shared-cmake.md#custom-compiler-options) and [warnings](shared-cmake.md#compiler-warnings). Prove visibility, host/device routing and independent escalation. Keep candidate diagnostics separate from approved flags. Record Panda-specific investigations for M2.2. |
| B06 | B02 | Implement [cache visibility](shared-cmake.md#cache-visibility). Compare basic and advanced cache listings across reconfiguration. Preserve user values and isolate nested options. |

## Project checks

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B07 | B02 | Build the shared aggregate and [format check](shared-cmake.md#format-checks). Include late sources and header sets. Break a sibling's formatting and build a different participating target. Confirm failure, then repair and verify one invocation. No extra per-target checks. |
| B08 | B07 | Implement [text checks](shared-cmake.md#text-checks) with Python and Git in a temporary worktree. Exercise every rule, ignored files, binary exclusions and nested ownership. Reject both target lists. Never rewrite inputs. |
| B09 | B07 | Integrate [public header verification](shared-cmake.md#public-header-checks). Verify compiled and header-only libraries, default builds and isolated project aggregates. Fail on missing includes and private dependency leaks. |
| B10 | B07 | Add [compilation database publication](shared-cmake.md#compilation-database). Test links and copies, disabled and nested consumers, switching presets and protection of user-maintained files. |
| B11 | B07, B10 | Implement [C++ analysis](shared-cmake.md#static-analysis) in both modes. Test each tool and both together, generated inputs, partial rebuilds and actual parallel execution. Standalone must work with a build-tree database even when publication is off. |
| B12 | B04, B11 | Add [CUDA analysis](shared-cmake.md#static-analysis). Prove independent host/device diagnostics and a CUDA-only preset without C++ duplication. Verify ordinary NVCC builds need no Clang setup. |

## Compilation and diagnostics

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B13 | B02, B04 | Implement [CUDA properties and IPO](shared-cmake.md#boolean-target-properties). Inspect generated compiler and device-link commands with and without separable compilation. Test library and executable link placement. |
| B14 | B09, B11, B12 | Implement [Unity and PCH](shared-cmake.md#unity-builds-and-precompiled-headers). Run all four combinations, project isolation, mixed-language checks, analyzer conflicts and independent public-header checks. |
| B15 | B02, B04 | Implement [sanitizers](shared-cmake.md#sanitizers). Verify the platform matrix, allowed and rejected combinations, runtime propagation through two static libraries and executable behavior using controlled failure cases. |
| B16 | B14, B15 | Implement [STL hardening](shared-cmake.md#standard-library-hardening). Exercise Release, PCH and sanitizer combinations. Verify unsupported configurations fail and external targets remain unchanged. |
| B17 | B04, B02 | Register [Compute Sanitizer tests](shared-cmake.md#nvidia-compute-sanitizer). Verify label filters without hardware. Record a separate local GPU run with clean, failing and isolated retry cases. |
| B18 | B04, B14 | Implement [ccache](shared-cmake.md#compiler-cache). Test project defaults, local selection and exclusion preserving consumer launchers. Force recompilation, observe a real hit and invalidate it by editing an included header. Check MSVC launcher order and NVCC. |
| B19 | B02 | Implement [build profiling](shared-cmake.md#build-profiling-level-1-approved). Compare Ninja and CMake builds. Preserve reports on no-op builds. Reject unsupported CMake versions only when selected. |

## Generated files and adoption

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B20 | B02, B07 | Implement [configuration headers](shared-cmake.md#configuration-headers-api-proposal). Verify required output paths, visibility, extra dependencies, collision rejection and stable timestamps. |
| B21 | B14, B20 | Implement [resource embedding](shared-cmake.md#embedded-resources) with the approved signature. Check visibility, invalid inputs, exact bytes, named access, collisions, deterministic enumeration and recompilation of only the generated source. |
| B22 | B02, B07 | Implement [build and Git metadata](shared-cmake.md#version-metadata-and-scope-limits). Test without Git, with nested repositories, in source archives and across clean/dirty transitions. A failed Git query must never masquerade as clean. |
| B23 | B07, B20 | Implement [IDE organization](shared-cmake.md#ide-organization). Verify nested paths, existing folders, shared files and generated headers. Record generator limitations and test manual group conflicts. |
| B24 | B11, B12, B18 | Implement the [configuration summary](shared-cmake.md#configuration-summary). Verify caller isolation, tool versions, overrides and no output or version probes without an explicit request. |
| B25 | B01–B24 | Run the [adoption checks](bamboo-tests.md#acceptance-before-package-adoption), review feature documentation against module registrations and record the precise revision tested. Submit evidence and a proposed immutable pin to the owner. Do not publish a release or start M2.2 automatically. |

## B01 Package and test entry points

**Scope approved.** Work in the separate Bamboo repository after authorization. Follow the [layout](shared-cmake.md#repository-layout) and [test design](bamboo-tests.md). Place the [MIT license](https://opensource.org/license/mit) in the root `LICENSE` file. Omit the standalone copyright line for Bamboo, including year, holder and placeholders. Preserve the license terms and all existing third-party notices. Link to the file from the README.

1. Make the root `CMakeLists.txt` a CMake 3.28+ package entry point. Standalone configuration must work without enabling a compiler. Loading the package as a dependency must leave the caller in control of language selection. Do not fetch CPM from the package or register tests in the consumer.
2. Keep `tests/CMakeLists.txt` independently configurable. Add the smallest shared CTest runner needed for the cases below. Use the existing test design's isolated work directories and failure diagnostics. Keep CPM in the test consumer only. Use a verified local archive built from the current Bamboo sources. Do not depend on a public Bamboo release.
3. Document prerequisites, the local test commands, package loading order and license in `README.md`. Ignore build artifacts. Do not create empty feature modules, public API stubs, CI workflows, release automation or MSVC initialization in B01.

| Case | Expected evidence |
| --- | --- |
| `package.inert` | A minimal C++ consumer builds before and after adding Bamboo. Its own test list, compiler flags and launchers stay unchanged. No Bamboo check targets or optional tool probes appear. |
| `package.before-project` | CPM loads Bamboo before the top-level C++ project. No language is enabled by Bamboo. The consumer then selects its compiler, builds and runs. |
| `package.nested` | Parent and child request one pin in both orders. Two sibling consumers reuse the same resolved package directory. Each retains its project settings. |
| `package.paths` | Repeat with spaces in source and build paths, then a relocated copy in a fresh build tree. |
| `package.bad-checksum` | Change only the test archive's expected digest in an isolated fresh cache. Confirm resolution fails for that reason. Restore the digest and verify the control passes. |

Run the cases separately, together and in parallel on Windows/MSVC and Linux/GCC under WSL. Record the CMake versions actually exercised. Confirm no writes to the original consumer sources. B02 adds real feature registration and inheritance assertions to these tests.

## B02 Feature registration and selection

**Draft for owner review.** Start after B01 acceptance. Read the [registration rules](shared-cmake.md#internal-feature-registration), [API](shared-cmake.md#approved-public-api) and [scope table](shared-cmake.md#feature-reference). Implement the selection mechanism in Bamboo. Leave actual compiler options, tool discovery, checks and IDE grouping to their respective tasks. The package must remain inert when loaded.

### Responsibilities

- `cmake/Features.cmake` provides the internal registry and validation. Each module declares its own features. Require a unique name, a supported scope and an existing apply command. Loading a package from a second consumer reuses definitions. A second declaration of the same name is a configuration error.
- `cmake/Targets.cmake` provides `bamboo_configure_project()` and `bamboo_configure_target()`. Share definitions across the build. Isolate selections, parameter values and registered targets by owning project, including same-named sibling projects in different directories. Preserve inheritance in subdirectories belonging to the same project.
- Support all four public scopes in the reference. A project-only feature is never a target override. A target-only feature cannot be inherited. A top-level feature rejects nested selection. A feature available at both scopes can be inherited or added locally.
- Validate names and scope in both lists before applying any feature for that call. Resolve defaults, additions and exclusions before checking required parameters and conflicts. Keep local changes local. Apply each effective feature once. Do not look up tools for excluded features. Reuse the normal project finalization mechanism once per participating project, including when its last target lives in a subdirectory.
- Use a fixture-only module to record applications and simulate required configuration, a conflict and a missing tool. Keep fixture registrations outside the shipped package. Exercise the public calls from a real test consumer. Never expose a public registration API or ship placeholder implementations for later rows.

### Proposed rules for owner approval

| Input | Expected result |
| --- | --- |
| Same feature repeated within one list, or inherited and also added locally | Apply once. |
| A known inheritable feature excluded while disabled in the current preset | Accept the exclusion without enabling anything. |
| The same name in both local lists | Fail configuration and report the contradictory request. |
| A second project configuration in the same project, or a second registration of the same target | Fail even for identical arguments. Identify the first and repeated call sites where available. |
| Target registration with no prior project defaults | Allow local choices. Reject later attempts to change project defaults after registration begins. |
| A preset expands to an empty feature list | Allow an empty selection. Still validate required arguments of explicit feature configuration calls. |

### Acceptance cases

| CTest case | Input and observable result |
| --- | --- |
| `features.registry` | Accept valid declarations. Reject a duplicate, bad scope and unknown apply command in independent configurations. Package reuse alone succeeds. |
| `features.inheritance` | Give the project defaults A and B. One target inherits both. Another adds A and C and excludes B. Observe A and C exactly once there. An unregistered target receives nothing. |
| `features.scopes` | Exercise both legal and illegal entry points for every scope. Include project-only exclusions, a target-only project default and a top-level feature in a child. |
| `features.unknown-name` | Misspell a name in each list separately. Include a valid feature before the typo. No application of that valid feature may occur for the rejected call. Verify the diagnostic identifies the project, affected target, typo and valid choices. |
| `features.parameters` | Missing required configuration fails only when effective. Excluding the feature from the only registered target succeeds. Configuring a feature alone performs no lookup. A parent's parameters cannot satisfy a child. |
| `features.conflicts` | Fail when incompatible features meet on one target. Pass when an exclusion removes the inherited conflict or the two selections are on unrelated targets. |
| `features.order` | Exercise each approved rule above with separate controls. Check missing target diagnostics. Verify target order does not change sibling outcomes. |
| `features.isolation` | Reuse B01's nested fixture. Verify same-project subdirectories inherit, nested projects start independently and two sibling projects with the same name do not share defaults. Observe exactly one finalization per participating project. |

Run the cases independently and together on Windows/MSVC and Linux/GCC under WSL. Record expected and actual failure reasons. Update the public usage guide with one example combining inheritance and exclusion. Production features added later must reuse these contracts.

## Decisions before implementation

- **B25.** Review the release contents before pinning. Keep deferred capabilities out of the public registry. Verify the MIT license is present in the release archive.

The order is a proposal. It does not change the main plan's approval gates or settle feature combinations that still require evidence.

## M2.4 Bamboo release

**Approved policy.** Follow Panda's Release Please model on `master`. Keep release automation separate from the test workflow. Release Please prepares a release PR with version and changelog updates. The owner reviews and decides whether to merge it. Never auto-merge the release PR. Planning approval does not authorize publication.

1. Use the same reviewed full Bamboo commit SHA in CPM during M2.2 and M2.3. Keep the first release pending until both integration reviews pass. If integration fixes change Bamboo, update both candidate pins and repeat the affected tests.
2. Prepare `v1.0.0` only after both integrations. Verify the proposed version, changelog, public feature reference and CI results before asking the owner to approve the release PR.
3. After the authorized release, resolve the tag to its full commit SHA. If that differs from the integration candidate, retest both consumers on the exact released revision. Record the released SHA and both consumer revisions. Keep the tag as a readable reference next to each immutable CPM pin. Verify Panda standalone and Drip with Panda resolve the same Bamboo revision.
4. Close M2.4 only after the owner reviews this evidence. Stop on any mismatch or failing consumer. Never move a published tag to repair a failed integration.

For subsequent releases use PATCH for fixes, MINOR for backward-compatible additions and MAJOR for incompatible public API changes. Record the release PR, tag, full SHA and verification results for each adoption.
