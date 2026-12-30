# M5 - Numerical components, WCSPH and PCISPH

## Why

Implement and verify the first two methods. This milestone remains proposed. The design records which numerical decisions have already been approved.

## What Changes

- **Scene initialization and static boundaries**. Drip will support explicit particles and a separate rectangular fill region. Generated masses SHALL use `rho0 * spacing^3`, and Akinci boundary particles SHALL represent supplied static geometry.
- **WCSPH reference configuration**. WCSPH will use three-dimensional Wendland C2 with a default `h = 1.3 * spacing`, support radius `2 * h` and precedence for an explicitly supplied valid `h`.
- **PCISPH method extension**. PCISPH will use the specified cubic B-spline, fixed initial neighbor lists during prediction and wall contributions inside pressure correction. It SHALL evaluate the prototype factor at the scheduled timestep.
- **Reproducible comparison**. Numerical settings will document units, validity constraints and defaults, with resolved values recorded for reference runs.

## Capabilities

### New Capabilities

- `sph-numerical-methods` - scene initialization and static boundaries, wcsph reference configuration, pcisph method extension, reproducible comparison.

### Modified Capabilities

## Impact

Drip solver internals, numerical strategy configuration and standalone reference fixtures.

[Design](design.md) - [Requirements](specs/sph-numerical-methods/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
