# B10 Compilation database publication

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Compilation database contract](../design.md#compilation-database)

**Publication scope settled.** Execution depends on B07 acceptance and implementation authorization.

## Agreed scope

Use native CMake compilation database generation. Allow publication to the source root from the top-level project only. Prefer symlinks and use the build-time copy fallback where links are unavailable. Disabled presets and nested consumers leave the published path unchanged. Preserve direct use of the build-tree database by standalone analysis. The source-root path exposes the database from the most recent publication.

## Panda reference

Panda enables `CMAKE_EXPORT_COMPILE_COMMANDS` in presets. Its standalone analyzer reads `${CMAKE_BINARY_DIR}/compile_commands.json` directly. Keep Bamboo publication independent of that build-tree access. Panda's inspected CMake configuration provides no source-root publisher to adapt.

## Handoff to Luna

Enable CMake's native `CMAKE_EXPORT_COMPILE_COMMANDS` support for the selected project. For the top-level project, link the source-root `compile_commands.json` to the build-tree file during configuration. If symlinks are unavailable, copy the generated database to the source root during the normal build. Skip the publication step if both paths refer to the same file.

## Acceptance scope

Use enabled build trees A and B with distinct flags. Verify A, B, A publication order in symlink and copy modes, including a no-op build in copy mode. Verify disabled and nested consumers leave the source-root destination untouched. Check an in-source build and the diagnostic for an explicitly selected unsupported generator.
