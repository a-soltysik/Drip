## ADDED Requirements

### Requirement: Standalone solver and strategy validation

Drip SHALL build with rendering disabled, validate supported strategy combinations before stepping, and expose typed SI inputs and GLM vectors.

#### Scenario: Standalone solver and strategy validation verification

- **WHEN** a headless consumer selects an unsupported combination or unavailable device
- **THEN** creation reports the reason without substituting a strategy

### Requirement: Shared physical scheduling

Drip SHALL provide step-count and simulation-time submissions through one loop that validates and bounds the method-proposed timestep.

#### Scenario: Shared physical scheduling verification

- **WHEN** the requested budget is shorter than the proposed valid timestep
- **THEN** the loop shortens the step to fit the budget and commits time only after success

### Requirement: Completion and partial failure

Drip SHALL distinguish submission errors, pending, timeout, completion and execution failure through Drip-owned result and completion types, with one active step submission per instance.

#### Scenario: Completion and partial failure verification

- **WHEN** a submitted sequence fails after successful steps and partially mutates solver state
- **THEN** the result identifies the completed prefix, failed step and stage, and the instance requires recreation

### Requirement: CPU snapshot ownership

Drip SHALL return positions and velocities in initial particle order, with CPU storage owned by the caller after completion. Requests SHALL bind to the active submission at acceptance or the current completed state if idle.

#### Scenario: CPU snapshot ownership verification

- **WHEN** a client collects a successful snapshot after a later step or retains it after destruction
- **THEN** the snapshot still contains the captured data, step number and simulated time

### Requirement: Configuration and shutdown

Drip SHALL apply validated physical edits at the submission boundary and finish outstanding GPU work before releasing solver resources.

#### Scenario: Configuration and shutdown verification

- **WHEN** a client stages an edit while work is pending
- **THEN** every step in the active submission retains the accepted parameters, and a rejected edit preserves them
