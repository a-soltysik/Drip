# B07 Shared checks and formatting

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Format checks contract](../design.md#format-checks) - [Test design](../bamboo-tests.md)

**Specification approved.** Execution depends on B02 acceptance and implementation authorization.

## Agreed scope

Use B02 project finalization to create a single `<lowercase-project-name>_checks` target per project selecting checks. Add the read-only `clang-format --dry-run --Werror` command for `format-check`. Attach the source checks to selected buildable targets using the [shared dependency model](../design.md#format-checks). In B07 the public aggregate is also the source-check target. B09 extends the graph for checks that depend on built targets. Consumer CTest registration stays unchanged.

Collect the union of maintained C, C++, CUDA, GLSL and OpenCL sources and headers directly listed by participating targets and located in the owning project's source tree. Include header file sets and late `target_sources()` additions. Exclude generated outputs and repeated paths. Keep unrelated targets and nested projects isolated.

## Panda reference

Use the current Panda `cmake/Formatting.cmake` as the reference for tool lookup, sorted path deduplication and read-only invocation. Bamboo's established differences are one aggregate per project, deferred source collection and no formatting-specific CTest entries. Follow Panda and reject generator expressions whose file membership remains unresolved at finalization. Report the affected target and expression.

## Style configuration

Require `.clang-format` in the participating project's own root. Check for it during configuration and retain clang-format's per-file style lookup so an explicit style in a source subdirectory takes precedence. Require a diagnostic naming the project and expected path when the root file is missing, including for a nested consumer under a parent with its own style. In separate controls verify the root style applies to ordinary files and a subdirectory override applies to its files.

## Handoff to Luna

Implement the aggregate and the formatter in the Bamboo repository, using the B02 feature registry and project finalization. Keep aggregation and formatter-specific logic separate so B08 can add text checks to the same target. Resolve source paths using CMake's target and source directory context. Pass deduplicated paths to the formatter as separate arguments. Add fixture cases to the standalone test suite and document the required root style file and how the normal build triggers checks.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Late sources and partial builds | Append a malformed source or header file set after feature registration. Build another participating target directly. The shared check fails and leaves file contents unchanged. Repair the input and repeat the same build. Observe one formatter invocation in the fixture, including when two selected targets list the same file. |
| Ownership and generated outputs | Build an opted-in target linked to an unchecked library. A malformed file listed only by that library stays outside the check. Once a shared project-owned header is listed directly by the opted-in target, check it. Exclude generated headers and SPIR-V on both clean and subsequent builds. Keep out-of-tree sources outside the formatter input. |
| Nested projects and target budget | Give parent and child distinct sources and styles. Building either check aggregate exercises only that project's inputs. Verify one aggregate per participating project, no formatter targets per directory and no consumer CTest entries. Report an aggregate name collision during configuration. |
| Style and executable | Diagnose missing root style and missing clang-format in separate configure runs. Verify root and subdirectory styles with known fixtures. Restore the missing executable and rerun the real integration case successfully. With the feature off verify configuration and build succeed without formatter discovery. |
| Generator expressions | Add a configuration-dependent source expression to a participating target and require a fatal finalization diagnostic naming the expression and target. Replace it with a concrete path and verify it is checked. |
| Shader and kernel sources | Verify original GLSL and OpenCL inputs reach the formatter. Record formatting stability and compiler results separately from formatter invocation evidence. |

Record the CMake, Ninja and clang-format versions, selected inputs, build commands and observed results. Keep full consumer migration checks in M2.2 and M2.3.
