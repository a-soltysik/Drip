# M1.1-M1.3 - Panda consumer probe

## Why

Establish feasibility of external Panda consumption before solver or viewer integration. M1.1 is the first implementation milestone in the remake.

## What Changes

- **Package and first frame**. The external probe will consume Panda 1.0.0 through its public package interface.
- **Static sphere rendering**. The probe will draw 512 depth-correct sphere billboards and expose the specified camera controls and read-only statistics.
- **CUDA handoff**. The probe will update its shared particle buffer through Panda's public CUDA-Vulkan handoff.

## Capabilities

### New Capabilities

- `panda-consumer-probe` - package and first frame, static sphere rendering, cuda handoff.

### Modified Capabilities

## Impact

Temporary root consumer, pinned Panda package, Vulkan rendering and optional CUDA interoperability.

[Design](design.md) - [Requirements](specs/panda-consumer-probe/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
