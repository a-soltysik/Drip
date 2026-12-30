## ADDED Requirements

### Requirement: Comparable stream variants

The experiment SHALL compare both arrangements with the same inputs, layout, pack kernel and draw counts without steady-state host copies.

#### Scenario: Comparable stream variants verification

- **WHEN** both variants run the deterministic and later WCSPH and PCISPH workloads
- **THEN** sampled positions and counts match and the report compares timing, waits, stalls and memory use

### Requirement: Ownership and failure evidence

The experiment SHALL verify ownership recovery and failure behavior before selecting a public contract.

#### Scenario: Ownership and failure evidence verification

- **WHEN** a callback, submission or acquire fails, or the system shuts down with outstanding work
- **THEN** the failure is recorded without hanging, drawing stale data or producing a Vulkan validation error
