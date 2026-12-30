## ADDED Requirements

### Requirement: Package and first frame

The external probe SHALL consume Panda 1.0.0 through its public package interface.

#### Scenario: Package and first frame verification

- **WHEN** the approved presets are built and the probe runs interactively on Windows
- **THEN** the window presents repeatedly until closed, and startup or presentation failure produces a diagnostic and a failing exit status

### Requirement: Static sphere rendering

The probe SHALL draw 512 depth-correct sphere billboards and expose the specified camera controls and read-only statistics.

#### Scenario: Static sphere rendering verification

- **WHEN** the overlap fixture is viewed at different angles
- **THEN** the spheres occlude correctly and UI input capture preserves the specified camera behavior

### Requirement: CUDA handoff

The probe SHALL update its shared particle buffer through Panda's public CUDA-Vulkan handoff.

#### Scenario: CUDA handoff verification

- **WHEN** CUDA writes the wave fixture
- **THEN** Vulkan draws only after a successful handoff and reports handoff failures without drawing stale data
