# M2.1 - Bamboo task queue

[Plan](../../../docs/development/PLAN.md) - [Feature reference](design.md#feature-reference) - [Test design](bamboo-tests.md)

**Proposed order for owner review. No implementation authorized.** These tasks belong in the future Bamboo repository. M2.2 migrates Panda and M2.3 migrates Drip separately. Do not edit either consumer during M2.1. Bamboo development and the OpenCL experiment follow separate tracks.

## Handoff to Luna

Take one approved row at a time. Read the linked contract and its acceptance cases before editing. The dependencies column lists completed prerequisites. Independent rows may be reviewed separately. Use the approved [layout](design.md#repository-layout) and [failure policy](design.md#approved-public-api). Keep a single source of feature names in module registrations.

Each row includes implementation, automated positive and negative tests in the same change, and the affected user documentation. Assign [CTest labels](bamboo-tests.md#ctest-labels) for kind, functionality and applicable environment requirements. Extend the shared environment registry in the first task requiring each external tool. Verify filter membership, then run the relevant CTest cases alone and in the suite. Record revision, tools, commands, observed outcomes and untested environments. Report build, runtime and GPU results separately. A skipped case remains open. Ask the owner about unresolved public behavior or dependencies before implementing the affected part. Do not silently relax validation to make a test pass.

## Foundation

**B01 through B09 specifications approved. B10 through B13 scopes settled. B14 and B15 in specification review. B16-B19 and B21-B25 handoffs drafted. B20 API approved.** Keep one detailed card per main task under `tasks/bamboo/`. Read the [B02 common requirements](bamboo/B02-features.md#responsibilities) before any B02 subtask. Downstream dependencies on B02 require acceptance of B02.1 through B02.7.

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B01 | None | Create the [package and test entry points](bamboo/B01-package.md), MIT license and consumer smoke tests. |
| B02.1 | B01 | [B02.1 - Registry and declarations](bamboo/B02-features.md#b021-registry-and-declarations). Register metadata without activating features. Reject malformed declarations. |
| B02.2 | B02.1 | [B02.2 - Conflict declarations](bamboo/B02-features.md#b022-conflict-declarations). Validate all conflict references and reciprocal entries after module loading. |
| B02.3 | B02.2 | [B02.3 - Project and target state](bamboo/B02-features.md#b023-project-and-target-state). Isolate project and target state across directories and configure runs. |
| B02.4 | B02.3 | [B02.4 - Public registration and ownership](bamboo/B02-features.md#b024-public-registration-and-ownership). Validate public calls, registration limits and target ownership. |
| B02.5 | B02.4 | [B02.5 - Effective feature selection](bamboo/B02-features.md#b025-effective-feature-selection). Resolve scopes, inheritance, exclusions and type compatibility. |
| B02.6 | B02.5 | [B02.6 - Validation and application](bamboo/B02-features.md#b026-validation-and-application). Validate the complete selection before applying it in registry order. |
| B02.7 | B02.6 | [B02.7 - Finalization and integration](bamboo/B02-features.md#b027-finalization-and-integration). Finalize each participating project once and verify the assembled package. |
| B03 | B01 | Establish [CI and test presets](bamboo/B03-ci.md). Prove the intended compiler in each job, run the [mixed CUDA smoke test](bamboo/B03-ci.md#mixed-cuda-smoke-test) in both NVCC jobs, and extend selections as later cases land. Run no GPU kernels in these jobs. |
| B04 | B01 | Implement [pre-project setup](bamboo/B04-setup.md). From plain PowerShell configure, build and rebuild C++ and mixed CUDA targets in separate processes. Preserve explicit compiler choices and initialized shells. Check Linux remains unaffected. |
| B05 | B02 | Implement [custom options and warnings](bamboo/B05-compiler-options.md). Prove visibility, host/device routing and independent escalation. Keep candidate diagnostics separate from approved flags. Record Panda-specific investigations for M2.2. |
| B06 | B02 | Implement [cache visibility](bamboo/B06-cache-visibility.md). Compare basic and advanced cache listings across reconfiguration. Preserve user values and reject selection below the top level. |

## Project checks

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B07 | B02 | Build the [shared aggregate and format check](bamboo/B07-format-checks.md). Include late sources and header sets. Break a sibling's formatting and build a different participating target. Confirm failure, then repair and verify one invocation. No extra per-target checks. Verify [missing-tool behavior](bamboo-tests.md#ctest-labels) with an isolated environment hiding clang-format. Suite configuration and listing succeed. Selecting the real formatter case reaches consumer configuration. Require the production format module to report missing clang-format there and CTest to fail the case. A runner or script preflight failure is invalid evidence. Restore the tool and rerun the same case successfully. |
| B08 | B07 | Implement [text checks](bamboo/B08-text-checks.md) with Python and Git in a temporary worktree. Exercise every rule, ignored files, binary exclusions and nested ownership. Reject both target lists. Never rewrite inputs. |
| B09 | B07 | Integrate [public header verification](bamboo/B09-public-headers.md). Verify compiled and header-only libraries, default builds and isolated project aggregates. Fail on missing includes and private dependency leaks. |
| B10 | B07 | Add [compilation database publication](bamboo/B10-compile-commands.md). Test links and copies, disabled and nested consumers, and switching presets. |
| B11 | B07, B10 | Implement [C++ analysis](bamboo/B11-cxx-analysis.md) in both modes. Test each tool and both together, generated inputs, partial rebuilds and actual parallel execution. Standalone must work with a build-tree database even when publication is off. |
| B12 | B04, B11 | Add [CUDA analysis](bamboo/B12-cuda-analysis.md). Prove independent host/device diagnostics and a CUDA-only preset without C++ duplication. Verify ordinary NVCC builds need no Clang setup. |

## Compilation and diagnostics

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B13 | B02, B04 | Implement [CUDA properties and IPO](bamboo/B13-cuda-properties-ipo.md). Use the [B03 minimal CUDA installation](bamboo/B03-ci.md#cuda-installation) on both runners. Inspect generated compiler and device-link commands with and without separable compilation. Test library and executable link placement. Exercise static and shared CUDA Runtime linkage, including device linking and IPO, on both CUDA runners. In dedicated Release cases compare explicit IPO selection with an unselected control. |
| B14 | B09, B11, B12 | Implement [Unity and PCH](bamboo/B14-unity-pch.md). Run all four combinations, project isolation, mixed-language checks, analyzer conflicts and independent public-header checks. |
| B15 | B02, B04 | Implement [sanitizers](bamboo/B15-sanitizers.md). Verify the platform matrix, allowed and rejected combinations, runtime propagation through two static libraries and executable behavior using controlled failure cases. Include dedicated Release cases for optimization-sensitive behavior on supported configurations. |
| B16 | B14, B15 | Implement [STL hardening](bamboo/B16-stl-hardening.md). Exercise Release, PCH and sanitizer combinations. Verify unsupported configurations fail and external targets remain unchanged. |
| B17 | B04, B02 | Register [Compute Sanitizer tests](bamboo/B17-compute-sanitizer.md). Verify label filters without hardware. Record a separate local GPU run with clean, failing and isolated retry cases. |
| B18 | B04, B14 | Implement [ccache](bamboo/B18-ccache.md). Test project defaults, local selection and exclusion preserving consumer launchers. Force recompilation, observe a real hit and invalidate it by editing an included header. Check MSVC launcher order and NVCC. |
| B19 | B02 | Implement [build profiling](bamboo/B19-build-profiling.md). Compare Ninja and CMake builds. Preserve reports on no-op builds. Reject unsupported CMake versions only when selected. |

## Generated files and adoption

| ID | Depends on | Work and exit check |
| --- | --- | --- |
| B20 | B02, B07 | Implement [configuration headers](bamboo/B20-configuration-headers.md). Verify required output paths, visibility, extra dependencies, collision rejection and stable timestamps. |
| B21 | B14, B20 | Implement [resource embedding](bamboo/B21-embedded-resources.md) with the approved signature. Check visibility, invalid inputs, exact bytes, named access, collisions, deterministic enumeration and recompilation of only the generated source. |
| B22 | B02, B07 | Implement [build and Git metadata](bamboo/B22-build-git-metadata.md). Test without Git, with nested repositories, in source archives and across clean/dirty transitions. A failed Git query must never masquerade as clean. |
| B23 | B07, B20 | Implement [IDE organization](bamboo/B23-ide-organization.md). Verify nested paths, existing folders, shared files and generated headers. Record generator limitations and test manual group conflicts. |
| B24 | B11, B12, B18 | Implement the [configuration summary](bamboo/B24-configuration-summary.md). Verify caller isolation, tool versions, overrides and no output or version probes without an explicit request. |
| B25 | B01-B24 | Run the [adoption checks](bamboo/B25-adoption.md), review feature documentation against module registrations and record the precise revision tested. Submit evidence and a proposed immutable pin to the owner. Do not publish a release or start M2.2 automatically. |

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
