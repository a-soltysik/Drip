## ADDED Requirements

### Requirement: Density and divergence convergence

DFSPH SHALL specify distinct density and divergence residuals, stopping limits, failure behavior and any warm-start invalidation rules.

#### Scenario: Density and divergence convergence verification

- **WHEN** either solve reaches a stopping limit without satisfying its agreed criterion
- **THEN** the failure identifies the affected solve under Drip's shared failure contract

### Requirement: Independent comparison

DFSPH SHALL be verified with the reviewed boundary pairing and reference scenes.

#### Scenario: Independent comparison verification

- **WHEN** it is compared with the M5 methods
- **THEN** the comparison uses equal simulated durations and comparable error targets
