# P2 - Optional Panda::OpenCL adapter

**Conditional design brief for the Panda repository.** Start after the owner reviews successful M1.4 OpenCL results. The owner wants an optional OpenCL integration alongside Panda::Cuda. Do not implement from this outline until the synchronization approach and dependencies have been reviewed.

## Scope

- Add an independently selectable Panda::OpenCL component. Keep Panda::Core free of OpenCL headers, runtime and algorithm dependencies. Leave Panda::Cuda working alone and together with the new component. No SPH, Boost.Compute, sorting, scans or reductions in Panda.
- Follow the public ownership model of Panda::Cuda where supported. Match the engine's physical device to an OpenCL device, import an exported buffer once, let the application enqueue work and restore Vulkan ownership before graphics or transfer reads. The application supplies its kernels. Specify queue, context, memory and event lifetimes.

## First decision - synchronization

Inspect the actual supported import handle types, device identity and synchronization primitives on each target driver. Panda 1.0.0 exports an opaque timeline semaphore for its external handoff. A binary-only import path cannot consume that protocol. Verify a compatible path or report the gap with a proposed alternative and its consequences for Core, failure recovery and existing CUDA consumers. Obtain owner approval before changing any public handoff contract. Never hide CPU copies or device-wide waits behind a GPU-sharing claim.

## Proposed acceptance after design approval

1. Build Core alone, each adapter independently and both together. Disabled OpenCL requires no OpenCL SDK. Exercise a public consumer without private engine access.
2. Verify two consecutive Vulkan -> OpenCL -> Vulkan cycles on the same allocation with distinct tags and a known transformation. Confirm the returned bytes through public buffer readback when P1 is available. Preserve separate evidence for computation, ownership transfer and rendered output.
3. Cover unavailable devices, UUID mismatch, unsupported handle or semaphore types, failed import, callback failure, failed signal, repeated cycles and shutdown with work in flight. No incorrect acquire, hang, leaked handle or silent fallback. Check existing CUDA handoff and graphics tests.
4. Report exact device, driver, OS, SDK, engine revision, validation output and skipped trials. Supply a minimal consumer example and supported device matrix. Drip adopts a reviewed revision separately.

**Current evidence** - capability investigation and hardware validation pending. A successful OpenCL kernel alone does not qualify this adapter.
