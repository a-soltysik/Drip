# P2 - Conditional Panda OpenCL adapter handoff

## Why

Review the adapter only after successful M1.4 computation evidence and approval of synchronization and dependencies.

## What Changes

- **Optional adapter**. The Panda design will support independent build selection for OpenCL and CUDA and keep Panda Core independent of OpenCL.
- **Synchronization compatibility**. The adapter review will verify handle types, device identity and synchronization compatibility.

## Capabilities

### New Capabilities

- `panda-opencl-handoff` - optional adapter, synchronization compatibility.

### Modified Capabilities

## Impact

Optional Panda component and any separately reviewed external handoff contract.

[Design](design.md) - [Requirements](specs/panda-opencl-handoff/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
