# Drip development plan

[OpenSpec changes](../../README.md#development-plan) - [Vision](../vision.md) - [Architecture](../architecture.md)

## Current status

M1.1, M1.2 and M1.3 are delivered and accepted. M1.4 remains waiting for its comparison baseline and scope review.

**M1.1-M1.3 are delivered and accepted.** M1.3 adds CUDA motion and external buffer handoff to Vulkan rendering in the external Panda consumer. The next milestone is M1.4, which is waiting on this comparison baseline and review of its experimental pins.

## Status definitions

| Status | Meaning |
| --- | --- |
| Planned | Work is on the roadmap. Its scope or sequence is still open. |
| Needs review | A draft is available. The listed decisions need review before implementation. |
| Waiting | The scope is agreed and a named dependency must pass before work starts. |
| Ready | The scope is agreed and no dependency blocks the start. |
| In progress | Implementation or verification has started. |
| In review | Implementation and the required checks are complete. The evidence is awaiting acceptance. |
| Done | The milestone and its required evidence have been accepted. |
| Conditional | Start only if the stated condition is met and the scope is agreed. |

## Drip milestones

| Milestone | Status | Dependency or next step |
| --- | --- | --- |
| [M1.1 - Panda package and first frame](../../openspec/changes/probe-panda-consumer/design.md#m11---package-and-first-frame) | Done | Delivered and accepted; Windows and Linux builds and Windows runtime checks passed. |
| [M1.2 - Shaders, camera and ImGui](../../openspec/changes/probe-panda-consumer/design.md#m12---shaders-camera-and-imgui) | Done | Delivered and accepted; Windows and Linux builds, shader, visual, camera, UI, manual input and close checks passed. |
| [M1.3 - CUDA to Vulkan rendering](../../openspec/changes/probe-panda-consumer/design.md#m13---cuda-to-vulkan-rendering) | Done | Accepted after Windows and Linux builds, frozen-phase record checks, unavailable-device and callback-error checks, and Windows GPU interaction passed. |
| [M1.4 - OpenCL feasibility](../../openspec/changes/evaluate-opencl/design.md) | Waiting | M1.3 provides the comparison baseline. Review the experimental pins before adding them. |
| [M2 - Bamboo adoption in Drip](../../openspec/changes/adopt-bamboo/bamboo/M2-consumer-migration.md#m23-drip) | Planned | Review the handoff after Bamboo B25 qualification, a reviewed package revision and Panda migration. |
| [M3.1 - Solver contract](../../openspec/changes/build-headless-solver/design.md#m31---contract-review) | Needs review | Settle the remaining public contract decisions. This review can run alongside M1. |
| [M3.2 - Standalone solver and shared loop](../../openspec/changes/build-headless-solver/design.md#m32---library-foundation) | Planned | Review M3.1 and the dependency pins. Build with native CMake independently of Bamboo. |
| [M4 - GPU handoff comparison](../../openspec/changes/compare-gpu-handoff/design.md) | Planned | Use M1.3 and M3.2 for the initial comparison. Repeat with M5.2 and M5.3 before selecting stream ownership. |
| [M5.1 - Numerical primitives and boundaries](../../openspec/changes/implement-sph-methods/design.md#m51---reusable-numerical-components) | Planned | M3.2 and reviewed independent numerical fixtures. |
| [M5.2 - WCSPH](../../openspec/changes/implement-sph-methods/design.md#m52---wcsph-reference) | Planned | M5.1. |
| [M5.3 - PCISPH extension](../../openspec/changes/implement-sph-methods/design.md#m53---pcisph-extension-test) | Planned | M5.2. |
| [M6 - Optional Panda viewer](../../openspec/changes/add-panda-viewer/design.md) | Planned | M5.3 and the final M4 stream ownership decision. |
| [M7 - First release review](../../openspec/changes/qualify-first-release/design.md) | Planned | M5.3, M6 and reproducible test and comparison evidence. Publication is a separate decision. |
| [M8 - DFSPH](../../openspec/changes/plan-dfsph/proposal.md) | Planned | Required follow-up after M5.3. Decide its scope and timing after the PCISPH results. |

## Parallel work

| Work | Status | Dependency or next step |
| --- | --- | --- |
| [Bamboo B01 - Package and test entry points](../../openspec/changes/adopt-bamboo/bamboo/B01-package.md) | Ready | First task in the separate [Bamboo queue](../../openspec/changes/adopt-bamboo/bamboo-implementation.md). |
| [P1 - Asynchronous GPU buffer readback](../../openspec/changes/request-panda-readback/design.md) | Ready | Independent Panda handoff. Drip keeps its existing Panda pin until adoption is reviewed. |
| [P2 - Optional Panda OpenCL adapter](../../openspec/changes/evaluate-panda-opencl/design.md) | Conditional | Requires positive M1.4 computation evidence and a reviewed synchronization design. Work takes place in Panda. |

## Track progress

- Update the milestone status here when work starts, enters review or is accepted. Record the work and evidence in the corresponding OpenSpec change. Mark a task complete when its work and required checks are complete.
- Record build, automated test and hardware results separately, with the commands, environment and revision used. Leave skipped checks pending.
- Keep the OpenSpec plans and evidence in the repository as milestones finish. Decide how to organize or archive them at the end of the remake.
