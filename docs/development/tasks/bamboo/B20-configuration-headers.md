# B20 Configuration headers

[Task queue](../bamboo-implementation.md) · [Configuration headers contract](../shared-cmake.md#configuration-headers)

**API approved.** Execution depends on B02 and B07 acceptance and implementation authorization.

Use `bamboo_configure_header(<target> <visibility> TEMPLATE <path> OUTPUT <relative-path> [DEPENDS ...])`. Use the explicit CMake visibility in the call and track any additional inputs listed under `DEPENDS`. Resolve generated headers under a target-specific include root in the build tree and use native `configure_file(... @ONLY)` substitution.

Acceptance covers required output, visibility, invalid paths, duplicate producers, extra input dependencies and unchanged output timestamps. Keep header generation separate from B21 byte-for-byte resource embedding.

## Acceptance

- Exercise each visibility from the owning target and a linking consumer. Verify two targets can use the same relative `OUTPUT` within their own generated include roots.
- Reject missing, empty, absolute and escaping outputs, and duplicate producers in one include root. Rename the template while keeping `OUTPUT` and verify the include path stays the same.
- Change a declared dependency and rebuild. Verify regenerated contents when the substitution changes and a stable timestamp when the contents stay identical.
