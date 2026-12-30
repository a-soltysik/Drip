## ADDED Requirements

### Requirement: Reference scenes and renderer independence

The viewer SHALL provide the dam-break and hydrostatic scenes using typed inputs.

#### Scenario: Reference scenes and renderer independence verification

- **WHEN** camera movement or skipped rendering leaves the accepted physical step sequence unchanged
- **THEN** the sampled solver state matches the headless reference within tolerance

### Requirement: Run controls and validated edits

The viewer SHALL provide start, pause, resume and explicit restart, and SHALL stage physical edits during work in flight.

#### Scenario: Run controls and validated edits verification

- **WHEN** a user pauses an active submission and makes an invalid edit
- **THEN** accepted work completes, no new steps are submitted while paused and the invalid edit preserves the accepted settings
