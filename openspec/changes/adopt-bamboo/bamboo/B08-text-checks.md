# B08 Text checks

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Text-check contract](../design.md#text-checks) - [B07 checks aggregate](B07-format-checks.md)

**Specification approved.** Execution depends on B07 acceptance and implementation authorization.

## Agreed scope

Add the project-only `text-check` feature to the existing B07 aggregate. Run a read-only Python 3 standard-library checker once per participating project per build. Select project-owned tracked and untracked non-ignored files through Git at check time and inspect working-tree bytes. Include files outside build targets. Keep discovery limited to opted-in projects and preserve the approved dependency, generated-file and nested-project boundaries.

Apply the approved UTF-8, line ending, whitespace, conflict marker and Unicode rules. Report the relative path, location and reason. Verify positive and negative cases in temporary Git worktrees and keep archive handling explicit.

## Binary classification

Use `git check-attr -z --stdin binary` in the project worktree. Among eligible paths, skip those whose effective `binary` attribute is set. Keep path handling NUL-delimited. In a test worktree, use identical invalid UTF-8 bytes in a file marked `binary`, a file marked only `-text` and an unmarked file. Verify only the binary path is skipped. Include a filename with spaces and an extensionless valid UTF-8 script.

## Encoding validation

Read the working-tree bytes and validate UTF-8 with Python's strict `data.decode("utf-8")`. On `UnicodeDecodeError`, report the relative path and zero-based byte offset from `exc.start`. Test valid non-ASCII text and invalid bytes following a multibyte character. Apply the approved BOM, line ending and character rules separately after successful decoding.

## Character validation

After strict UTF-8 decoding, use `unicodedata.category()` for `Cc`. Respect the established LF and recipe tab handling. Reject the explicit additional code points in the [text-check contract](../design.md#text-checks), including `U+FEFF` in the middle of a file. Report the file, location and Unicode value of each match.

## Handoff to Luna

Register `text-check` with `PROJECT` scope and attach its command to B07's source-check group, included by the public aggregate. Use a Bamboo-owned Python script in `scripts/` with the standard library only. Resolve the script relative to its Bamboo module and run it against the root of the project that selected the feature. Resolve Git and Python only for an active check. Add cases to the standalone test suite and document the diagnostics, Git worktree requirement and rules in the consumer reference.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Feature scope and aggregate | Select the feature at project level. Put a malformed Markdown file outside all targets and require the aggregate to fail. Fix the file and verify one text-check invocation and unchanged input bytes. Reject each target-level list separately. |
| Coexistence with formatting | Select both checks in one project. Verify they use one aggregate and each runs once on clean fixtures. Repeat with only `text-check` selected and verify it works without clang-format. |
| Git discovery | Check tracked and untracked non-ignored working-tree files. Modify a tracked file without staging it and observe the violation. Skip deleted paths, ignored outputs, symlinks, submodules and non-regular files. |
| Ownership | Enable the parent check and add malformed files to a nested consumer and an excluded dependency. The parent stays clean. Enable the nested consumer's own check and require its check to fail on its file. |
| Binary and UTF-8 | Run the paired attribute and encoding controls above, including the reported byte offset. |
| Endings and whitespace | Cover empty files, one final LF, a missing or doubled final LF, CRLF, bare CR and mixed endings. Exercise trailing spaces, tabs, a Makefile recipe tab and Markdown with a backslash hard break. |
| Control and invisible characters | Reject NUL, another representative control character, each explicitly listed invisible code point and a leading BOM. Verify ordinary non-ASCII text and an emoji sequence containing `U+200D` pass. Check Unicode values in the diagnostics. |
| Conflict markers | Reject unresolved conflict markers, including diff3 base markers. Verify ordinary prose and Markdown separators pass. |
| Tool and worktree failures | Use isolated controls for missing Python, missing Git and an archive without a Git worktree. Require a diagnostic that identifies the missing prerequisite. An enabled case cannot pass through a skip. With the feature off verify no tool lookup. |

Record the revision, commands and tool versions, the expected and observed diagnostics and the input files included in each check. Handle Panda's WSL mirror and checkout normalization during migration review.
