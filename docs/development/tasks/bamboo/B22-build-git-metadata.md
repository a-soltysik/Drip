# B22 Build and Git metadata

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#version-metadata-and-scope-limits) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B02 and B07 and implementation authorization.

Implement the independent, configured `build-info` and `git-info` features and their approved `NAMESPACE` and `OUTPUT` arguments. Build metadata describes the producer and its actual configuration. Git metadata reports the full commit ID and dirty state for the producer's own worktree. Validate Git at configure and build time when selected.

- Verify build information without Git, including a source archive, a nested dependency and distinct Debug and Release builds. Verify independently selectable features and argument diagnostics.
- Verify a nested repository returns its own revision. Reject an unpacked dependency under another checkout, an unresolved HEAD and a failing status command.
- Exercise clean, dirty and clean again with staged, unstaged, untracked and ignored paths. Change the commit and inspect recompilation boundaries. Exercise lost access after configuration and recovery. Confirm a no-change build preserves outputs.

Record the tool versions, commands and observed results.
