# B21 Embedded resources

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#embedded-resources) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B14 and B20 and implementation authorization.

Implement the approved `bamboo_embed_resources()` API. Generate one declaration header and one private C++ translation unit per call. Use B20's generated include root, exclude generated files from source checks and keep the implementation outside Unity batches.

- Verify named access and `all()` reference the same bytes and preserve empty files, embedded zeros and text bytes. Check deterministic enumeration and the approved identifier and namespace mappings.
- Reject invalid arguments, collisions and paths outside the resource root during configuration. Check private and public visibility with a linking consumer.
- Include the header from two translation units. Edit only one resource and verify only the generated implementation recompiles, the header timestamp stays stable and the final program reads the new bytes. Repeat with Unity and check a subsequent no-op build.

Record the tool versions, commands and observed results.
