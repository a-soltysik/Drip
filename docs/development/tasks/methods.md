# M5 and M8 · Numerical methods

[Plan and approval](../PLAN.md) · [Reference cases and tolerances](../reference.md)

Confirm equations, sign conventions, units, method-specific residuals and acceptance thresholds before each implementation. Keep the same caller and scheduling loop throughout. Record an independent small-case reference for each new operator.

## M5.1 · Reusable numerical components

| Work | Acceptance |
| --- | --- |
| Particle layout and initialization | Match lattice count, coordinates and mass. Reject empty, inverted and overflowing inputs. Verify independent instances. |
| Gravity, integration and chosen boundaries | Match discrete free fall, contact laws and momentum accounting. Test corners, exact wall positions and high speeds. |
| Neighbor search | Match exhaustive sets for empty cells, coincident points, edge cells, cutoff and random clouds with a recorded seed. |
| Kernel and density | Compare W, radial derivative and density against independent CPU sums. Include self for density and exclude spurious self-force. |
| Dissipation and cohesion | Check pair symmetry, energy response, isolation and droplet drift. Document deviations from legacy behavior. |
| Stability | Verify the selected dt restrictions and response to high speed. Report clamp events and reject invalid progress. |

**Acceptance** — fixtures pass without the viewer, with numerical errors and tolerances recorded. Keep each shared component optional for methods with different conventions.

## M5.2 · WCSPH reference

Implement the agreed equation of state and force sequence as a registered method. Check pressure at rest, pair antisymmetry, density and acceleration against CPU results. Run the column and full box with each supported boundary. Record stability, drift, dt, limiter activation and legacy differences. Require a reproducible standalone run and no unexplained nonfinite state.

## M5.3 · PCISPH extension test

Keep prediction, density error estimation, pressure correction, temporary fields and iteration limits private to PCISPH. Compare one prediction and correction with a small independent reference. Cover convergence, iteration exhaustion and a failed step without publishing predicted state.

**Acceptance** — select WCSPH or PCISPH in the same built consumer. One physical increment per accepted step. Record residuals, iteration counts and run cost at comparable density error. Review the diff for changes to the loop, existing method, viewer or parser. Any required contract expansion goes back to the owner. Repeat the M4 comparison with both workloads.

## M8 · Required DFSPH follow-up

Schedule with the owner after the first extension test. Specify density and divergence residuals separately and verify both convergence paths, stopping limits, failure behavior and any warm-start invalidation. Repeat boundary compatibility, reference scenes and the extension test. Compare equal simulated durations and error targets with M5 methods.

**Current evidence** — legacy source provides WCSPH-like operations. No numerical acceptance or later method implementation is claimed.
