# M4 - CUDA and Panda handoff experiment

[Plan and approval](../../../docs/development/PLAN.md) - [Ownership and failure rules](../../../docs/architecture.md)

Use the M1 consumer, one initialized output buffer, a static cloud and a deterministic movement kernel before adding numerical complexity. Validate record offsets, count, alignment, capacity and a nonmultiple of the launch size. Use thousands of particles and the [scaling cases](../../../docs/development/reference.md).

## Required comparison

| Variant | Sequence | Hazard to test |
| --- | --- | --- |
| A - Borrowed stream | Release output, enqueue steps and packing on Panda's callback stream, signal and reacquire. | Implicit default-stream operations and time spent holding output. |
| B - Independent stream | Step on solver stream, record readiness, wait in callback, pack and signal completion of reads before state reuse. | Overwrite before pack finishes, missing event on error and cyclic waits. |

Use the same pack kernel and output layout for A/B. Use identical input, step sequence, draw counts, GPU, presentation mode and compiler settings. Capture GPU traces, wall time, p50/p95 step and frame times, packing, waits, CPU stalls and VRAM. Repeat with real WCSPH and PCISPH before final selection.

**Owner decision after M4 measurements.** Present both stream arrangements with their measured costs and synchronization implications. The owner selects the viewer's arrangement and any resulting public GPU handoff contract.

**Conditional addition.** If the measurements attribute a material part of frame time to packing and buffer ownership permits direct output, present the measured cost and a proposed comparison for owner review before adding another write path.

## Acceptance

- Both variants produce matching sampled positions and visible counts with no steady-state host copy of particle arrays. Use explicit diagnostic readback only outside timed runs.
- Cover zero frame delta, skipped first draw, repeated resize, minimize, shutdown in flight, device mismatch, callback failure after successful signal, failed submission and acquire failure. Use injected failures where real faults cannot safely be triggered. No hang, validation error or stale draw. Distinguish tests from real device trials.
- Record hardware, driver, supported exports, traces and failures. Review provisional findings with the owner. Defer the final choice until representative methods are measured. No unmeasured default.

**Current evidence** - Panda demonstrates a single callback stream in a fountain example. Neither Drip variant has been benchmarked.
