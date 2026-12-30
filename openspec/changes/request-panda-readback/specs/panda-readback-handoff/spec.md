## ADDED Requirements

### Requirement: Public asynchronous byte transfer

The Panda handoff SHALL specify asynchronous byte transfer into owning CPU storage, with explicit completion and source lifetime rules.

#### Scenario: Public asynchronous byte transfer verification

- **WHEN** a public consumer queues and collects a valid copy
- **THEN** the result contains the requested bytes after successful completion, with invalid input and transfer failures reported by the public API
