# M1.4 - OpenCL feasibility

## Why

Evaluate portable computation after M1.3. The probe scope is approved. Review the dependency pins and obtain implementation authorization.

## What Changes

- **Opt-in GPU probe**. The console probe will enumerate and require explicit GPU selection and report build diagnostics.
- **Numerical and timing evidence**. The probe will verify the wave, sort, exclusive scan and reduction against independent CPU fixtures and the CUDA baseline on the RTX GPU.
- **Interop capability inventory**. The probe will report external memory and synchronization capabilities separately from numerical results.

## Capabilities

### New Capabilities

- `opencl-feasibility-probe` - opt-in gpu probe, numerical and timing evidence, interop capability inventory.

### Modified Capabilities

## Impact

Opt-in temporary console target, OpenCL dependencies and CUDA comparison evidence.

[Design](design.md) - [Requirements](specs/opencl-feasibility-probe/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
