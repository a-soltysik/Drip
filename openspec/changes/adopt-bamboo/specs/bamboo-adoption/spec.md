## ADDED Requirements

### Requirement: Explicit feature application

Bamboo SHALL be inert on load and validate explicit project and target selections before applying them.

#### Scenario: Explicit feature application verification

- **WHEN** sibling projects select different features and one requests an invalid combination
- **THEN** the selections remain isolated and invalid configuration fails before feature application

### Requirement: Package qualification

Bamboo SHALL verify the public contracts in its standalone CTest suite and approved platform matrix.

#### Scenario: Package qualification verification

- **WHEN** B25 reviews the package for adoption
- **THEN** the review records clean consumer results, tool versions and hardware evidence separately

### Requirement: Drip adoption

Drip SHALL use a verified immutable Bamboo revision after B25 and preserve supported native build and test paths.

#### Scenario: Drip adoption verification

- **WHEN** a clean Drip consumer configures with optional features disabled
- **THEN** the disabled features introduce no tool dependencies
