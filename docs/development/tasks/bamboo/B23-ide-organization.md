# B23 IDE organization

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#ide-organization) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B07 and B20 and implementation authorization.

Implement the approved optional `FOLDER` argument and automatic source grouping. Prefix explicit relative folders with the owning project name and preserve existing folders on omission. Map maintained sources from the project root and generated files to `Generated`. Keep external files outside the grouping.

- Test preservation, nested folder paths, invalid folder input and isolation of sibling projects. Confirm the same commands and dependencies before and after grouping.
- Inspect CMake File API groups for header file sets, shared files, generated files in and out of tree, and external files. Reproduce the possible conflict with manually defined groups before claiming preservation. If the supported generator cannot preserve the approved behavior, report the reproducer for review.

Record the tool versions, commands and observed results.
