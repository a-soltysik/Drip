## ADDED Requirements

### Requirement: Scene initialization and static boundaries

Drip SHALL support explicit particles and a separate rectangular fill region. Generated masses SHALL use `rho0 * spacing^3`, and Akinci boundary particles SHALL represent supplied static geometry.

#### Scenario: Scene initialization and static boundaries verification

- **WHEN** a particle crosses an opening while still within the computational domain
- **THEN** the step may complete through the opening, whereas leaving the domain fails without committing the step

### Requirement: WCSPH reference configuration

WCSPH SHALL use three-dimensional Wendland C2 with a default `h = 1.3 * spacing`, support radius `2 * h` and precedence for an explicitly supplied valid `h`.

#### Scenario: WCSPH reference configuration verification

- **WHEN** the dam-break, hydrostatic and static-mesh fixtures run headlessly
- **THEN** the evidence records resolved parameters and the design's independent comparisons

### Requirement: PCISPH method extension

PCISPH SHALL use the specified cubic B-spline, fixed initial neighbor lists during prediction and wall contributions inside pressure correction. It SHALL evaluate the prototype factor at the scheduled timestep.

#### Scenario: PCISPH method extension verification

- **WHEN** pressure correction reaches the configured limit without convergence
- **THEN** the solver reports the residual and iteration count, discards the predicted state and preserves the successful step prefix

### Requirement: Reproducible comparison

Numerical settings SHALL document units, validity constraints and defaults, with resolved values recorded for reference runs.

#### Scenario: Reproducible comparison verification

- **WHEN** both methods run the same reference scene
- **THEN** errors, convergence and costs are compared at equal simulated times
