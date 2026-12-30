# M3 - Standalone solver and shared time loop

## Why

Review the partially approved contract and establish the native solver build. M3.1 review and M3.2 authorization remain pending.

## What Changes

- **Standalone solver and strategy validation**. Drip will build with rendering disabled, validate supported strategy combinations before stepping, and expose typed SI inputs and GLM vectors.
- **Shared physical scheduling**. Drip will provide step-count and simulation-time submissions through one loop that validates and bounds the method-proposed timestep.
- **Completion and partial failure**. Drip will distinguish submission errors, pending, timeout, completion and execution failure through Drip-owned result and completion types, with one active step submission per instance.
- **CPU snapshot ownership**. Drip will return positions and velocities in initial particle order, with CPU storage owned by the caller after completion. Requests SHALL bind to the active submission at acceptance or the current completed state if idle.
- **Configuration and shutdown**. Drip will apply validated physical edits at the submission boundary and finish outstanding GPU work before releasing solver resources.

## Capabilities

### New Capabilities

- `headless-solver` - standalone solver and strategy validation, shared physical scheduling, completion and partial failure, cpu snapshot ownership, configuration and shutdown.

### Modified Capabilities

## Impact

Public C++ solver library, native CUDA backend, CMake and CPU/CUDA test entry points.

[Design](design.md) - [Requirements](specs/headless-solver/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
