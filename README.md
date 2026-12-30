# Drip

Drip is a planned standalone SPH solver with an optional Panda viewer.

[Vision](docs/vision.md) - [Architecture](docs/architecture.md) - [Project conventions](docs/development/conventions.md) - [Reference experiments](docs/development/reference.md)

## Development plan

The [roadmap](docs/development/PLAN.md) records dependencies, approval and pending decisions. The following OpenSpec changes hold the proposals, requirement deltas, designs and delivery tasks.

- [M1.1-M1.3 - Panda consumer probe](openspec/changes/probe-panda-consumer/proposal.md)
- [M1.4 - OpenCL feasibility](openspec/changes/evaluate-opencl/proposal.md)
- [M2 - Bamboo package and adoption](openspec/changes/adopt-bamboo/proposal.md)
- [M3 - Standalone solver and shared time loop](openspec/changes/build-headless-solver/proposal.md)
- [M4 - CUDA and Panda handoff comparison](openspec/changes/compare-gpu-handoff/proposal.md)
- [M5 - Numerical components, WCSPH and PCISPH](openspec/changes/implement-sph-methods/proposal.md)
- [M6 - Optional Panda viewer](openspec/changes/add-panda-viewer/proposal.md)
- [M7 - First release review](openspec/changes/qualify-first-release/proposal.md)
- [M8 - DFSPH follow-up](openspec/changes/plan-dfsph/proposal.md)
- [P1 - Panda GPU buffer readback handoff](openspec/changes/request-panda-readback/proposal.md)
- [P2 - Conditional Panda OpenCL adapter handoff](openspec/changes/evaluate-panda-opencl/proposal.md)

Run `openspec list` to view active changes and `openspec validate --all --strict` to check their structure. Keep the change plans and evidence as milestones finish. Decide how to organize or archive them at the end of the remake.
