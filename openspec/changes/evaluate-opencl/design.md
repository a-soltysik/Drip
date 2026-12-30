# M1.4 - OpenCL feasibility

[Plan](../../../docs/development/PLAN.md) - [M1.3 baseline](../probe-panda-consumer/design.md) - [Conditional Panda work](../evaluate-panda-opencl/design.md)

**Specification approved by the owner.** Implementation and verification remain pending. Review the dependency pins in step 1 before implementation.

Determine whether OpenCL can execute the operations Drip needs on the same NVIDIA GPU as CUDA and on a second vendor's GPU. No production solver, Panda changes, window, shader renderer, Vulkan Compute, HIP or GPU algorithm library in Panda.

## Experiment

1. Use a separate, temporary console target in the M1 root project. Gate OpenCL discovery and all experimental dependencies behind an opt-in preset. Keep the four existing presets unchanged. Make the OpenCL run independent of CUDA, Panda and any display. Run the CUDA comparison separately. Review the exact SDK, loader, headers, Boost.Compute version and dependency source with the owner before introducing them.
2. Enumerate platforms and GPU devices. Print vendor, device, driver, runtime and OpenCL C versions, compiler availability and supported external memory/semaphore extensions. Require explicit platform and device selection. Fail clearly on invalid or unavailable selections. No silent CPU fallback. Preserve kernel build logs on failure.
3. Use OpenCL C 1.2 as the initial common language level. Repeat the M1.3 wave on the same 512 records at phases 0 and pi/2. Compare against CPU and the recorded CUDA case on the RTX. Require finite positions, absolute y error <= 10^-5 m and unchanged x, z, radius and color. The test reads its own OpenCL buffer directly.
4. Evaluate Boost.Compute in the probe only. Exercise the following operations on identical deterministic inputs against independent CPU references and a CUDA reference on the RTX. Start with N = 1, 257, 4096 and 65537. Include duplicate keys, empty cells and all particles in one cell. Record inputs or their generator and seed.

| Operation | Fixture and passing condition |
| --- | --- |
| Sort by key | Sort unsigned cell IDs with original particle IDs as values. Check nondecreasing keys, a permutation of all IDs and the original key for each ID. Equal-key order is unrestricted. |
| Exclusive scan | Scan unsigned cell populations into offsets. Check every prefix, first offset zero and final offset plus final count equal to N. Include zero counts. |
| Maximum reduction | Reduce finite nonnegative squared speeds with an exact representable maximum at the last element and repeated maxima in a second case. Compare the result exactly for identical float inputs. |

5. On Windows run CUDA and OpenCL on the RTX 4070 Ti and OpenCL on the Radeon gfx1036. Report device selection explicitly. Build on Linux/GCC under WSL and record runtime availability separately. Report compilation, first kernel build, warm device execution and transfers separately. Use identical input sizes, warm up first, wait for actual completion and record timing method and repetitions. No speed threshold or claim about full SPH performance.
6. Separately inventory device UUID, matching external allocation handle types and synchronization capabilities against the [Panda requirements](../evaluate-panda-opencl/design.md). Missing extensions do not fail numerical tests. Do not patch Panda, import a timeline semaphore as a binary semaphore or treat advertised extensions as proof of a working handoff.

## Decision and evidence

Report per device and operation: commands, versions, pass/fail/unsupported, numerical differences, timings and blockers. Distinguish a missing library feature from a device limitation. A failed operation requires an owner decision before replacing a dependency or writing a substitute. Retain the report after retiring the probe.

- **Conditional additions.** If the numerical checks establish viable OpenCL computation, present device coverage and missing capabilities for owner review. The owner decides whether to add production OpenCL support or open the P2 adapter design. Treat solver adoption and Panda interop as separate decisions.
- A negative result still completes the investigation once reviewed. Bring the supported combinations and unresolved limitations to the OpenCL backend and adapter review. Continue the CUDA and Bamboo work on their own schedules.

**Current evidence** - Windows clinfo enumerated the NVIDIA and AMD devices and reported compilers available. No kernels, algorithm tests, timing runs or interoperability trials have been executed.
