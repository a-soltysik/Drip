# Reference experiments for the remake

**Status — proposed protocol.** No binary, timings, images or numerical traces were collected during [M0](audit.md). Values below are inputs, analytic predictions or proposed gates. Freeze tolerances and the run manifest before looking at results.

## Reconstruct the baseline

1. Use a separate checkout of Drip `1af09aed1288b0d40dd7d3339f1b970f846925fd` (same tree as audited dev `2418a21`). Record the full SHA, clean status, dependency revisions and build logs. Use the same named configure/build/test preset (`windows-msvc-release` or `linux-gcc-release`). Record CMake, host compiler, CUDA toolkit/driver, GPU UUID/model, VRAM, OS, power policy, Vulkan driver and validation settings. Keep failed attempts. Do not silently substitute the local semaphore edits.
2. Launch `drip <file.json>`. Store the exact input, its hash, resolved settings from startup logging, particle count, camera, framebuffer size (1280 × 720), presentation mode and shader revision. Reject a fallback to defaults. Use this minimal legacy input for the default case.

   ```json
   {"domain": {}, "fluid": {}, "environment": {}}
   ```

3. Use the original executable for feasibility, screenshots and end-to-end traces. In a later approved measurement change, archive a separate instrumentation patch and binary hash for fixed step counts, field sampling and device events. The old UI cannot produce per-stage timings or export the state. Compare instrumented and unchanged wall times. Mark unavailable metrics explicitly.
4. Save data per revision, machine, case and repetition. Keep logs, JSON, CSV samples, images and profiler traces together. Separate correctness runs with validation and readbacks from optimized timing runs. Report build, unit tests, GPU execution and display outcomes independently.

## Cases

Unless overridden, use box [−1,1]³, spacing = h = 0.08, ρ₀ = 1000, c = 50, speed cap = 10, viscosity = 0.1, σ = 1, gravity (0,−9.81,0). Bounds in legacy JSON are min/max objects with x, y and z. Record actual N after float rounding.

| Case | Exact variation | Question |
| --- | --- | --- |
| Legacy full box | Defaults. Expected 25³ = 15,625 particles and initial dt = 0.0004 s. | Can the old program complete a run? Capture initial state and frames after steps 1, 100 and 1000. Preserve anomalies. |
| Isolated center | Fluid [−0.04,0.04]³. Zero gravity and viscosity. Run σ = 0 then 1. | Does a particle move under its own force? Inspect acceleration before the speed cap. |
| Free fall | Same single particle, σ = 0, default gravity. Stop before contact. | Compare vₙ = g Σdt and xₙ = x₀ + Σvᵢdtᵢ using post-kick velocities. Also check convergence to analytic free fall when halving fixed dt in a harness. |
| Partial column | Fluid min (−1,−1,−1), max (0,0.5,1), σ = 0. | Compare center of mass, leading edge, contacts, density distribution and speed at 0.1, 0.25 and 0.5 simulated seconds. Log actual sample times and dt. |
| Scale | Full box with spacing = h in {0.125, 0.0625, 0.03125}, σ = 0. | Compare 4,096 / 32,768 / 262,144 particles at comparable neighbor occupancy. Record memory limits and skipped cases. |

Additional harness-only fixtures need explicit particle states beyond the legacy box loader. Use a mirrored pair approaching and separating, duplicate positions, points at cell faces and domain maxima, and separations just below, at and above 2h. For a droplet use points from the centered 0.08 lattice inside radius 0.4 with gravity off. Track center-of-mass drift, radial spread and symmetry against σ = 0. Do not claim legacy JSON can express a sphere.

## Numerical acceptance proposal

- Compare neighbor ID sets with brute force, including each expected self exactly once for density and no self-force. Require exact membership, no duplicates and no out-of-range indices. Test N = 1 and nonmultiples of the device block size.
- Compute independent double-precision sums for small clouds. For each scalar or component start with |actual − reference| ≤ 10⁻⁶ S + 10⁻⁴ |reference|, recording the physical scale S for that quantity (ρ₀ for density, h for position, c for velocity, c²/h for acceleration). Check isolated zero-force cases separately at 10⁻⁶ m/s². Justify any revision with precision studies.
- Check W(2h) = 0, interior gradient by finite differences, Tait p(ρ₀) = 0, opposite pair forces, no kinetic-energy gain from isolated dissipation and no contribution for separating pairs under the legacy viscosity model. For CFL vary speed with h and c fixed and check the formula before integration.
- Require finite fields, positive active dt, monotonic simulated time, constant N and mass for closed cases, and compliance with each selected boundary law. Report density error separately in the interior and at free surfaces. Check momentum only after accounting for external impulses. Set method-specific density, drift and long-run limits before accepting that method.
- Separate a regression against legacy output from a physics check. A legacy discrepancy can be intentional. Record the violated invariant and an independent passing test.

## Timing protocol

Use five fresh runs per case, 200 warm-up steps and 1,000 measured steps per run, with a recorded timeout and failure reason. Report median and p95 step/frame times, simulated seconds per wall second, particle-steps/s and peak VRAM above idle. Log dt, maximum speed, density percentiles, limiter hits and nonfinite counts. Keep wall time, CUDA event durations and Vulkan timestamp durations separate. Measure grid/sort, density, forces, integration, CFL readback, visualization packing, ownership waits, draw and presentation. Overlapping GPU intervals cannot be added as wall time.

Compare identical methods, settings and hardware first. Compare different methods at matched error and simulated duration, including iteration counts. Separate solver-only, viewer-enabled and legacy combined runs. A missing legacy headless result is unavailable, never zero. Repeat a 30-minute stability run for accepted configurations and report memory growth, validation messages and early exits.
