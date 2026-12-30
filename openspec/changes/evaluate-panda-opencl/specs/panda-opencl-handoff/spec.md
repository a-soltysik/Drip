## ADDED Requirements

### Requirement: Optional adapter

The Panda design SHALL support independent build selection for OpenCL and CUDA and keep Panda Core independent of OpenCL.

#### Scenario: Optional adapter verification

- **WHEN** a public consumer runs consecutive Vulkan-OpenCL-Vulkan cycles
- **THEN** the tagged outputs match and the existing CUDA consumer continues to work

### Requirement: Synchronization compatibility

The adapter review SHALL verify handle types, device identity and synchronization compatibility.

#### Scenario: Synchronization compatibility verification

- **WHEN** a driver supports only binary semaphore import
- **THEN** the report identifies the incompatibility with Panda's opaque timeline semaphore protocol and presents its consequences
