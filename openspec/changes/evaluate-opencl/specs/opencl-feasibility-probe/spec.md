## ADDED Requirements

### Requirement: Opt-in GPU probe

The console probe SHALL enumerate and require explicit GPU selection and report build diagnostics.

#### Scenario: Opt-in GPU probe verification

- **WHEN** the selected platform or device is unavailable
- **THEN** it reports the selection error and exits without CPU fallback

### Requirement: Numerical and timing evidence

The probe SHALL verify the wave, sort, exclusive scan and reduction against independent CPU fixtures and the CUDA baseline on the RTX GPU.

#### Scenario: Numerical and timing evidence verification

- **WHEN** the prescribed Windows devices and Linux build are evaluated
- **THEN** the report distinguishes unsupported cases, startup compilation, warm execution, transfer timings and numerical results

### Requirement: Interop capability inventory

The probe SHALL report external memory and synchronization capabilities separately from numerical results.

#### Scenario: Interop capability inventory verification

- **WHEN** computation passes on a device with insufficient sharing support
- **THEN** the report retains the numerical result and records the interoperability gap
