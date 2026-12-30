# M4 - CUDA and Panda handoff comparison

## Why

Compare borrowed and independent CUDA streams before selecting the viewer path and any public GPU interop API. Requires M1.3 and M3.2.

## What Changes

- **Comparable stream variants**. The experiment will compare both arrangements with the same inputs, layout, pack kernel and draw counts without steady-state host copies.
- **Ownership and failure evidence**. The experiment will verify ownership recovery and failure behavior before selecting a public contract.

## Capabilities

### New Capabilities

- `gpu-handoff-experiment` - comparable stream variants, ownership and failure evidence.

### Modified Capabilities

## Impact

Temporary particle-buffer packing and ownership experiment, GPU traces and future viewer design.

[Design](design.md) - [Requirements](specs/gpu-handoff-experiment/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
