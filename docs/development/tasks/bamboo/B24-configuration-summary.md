# B24 Configuration summary

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#configuration-summary) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B11, B12 and B18 and implementation authorization.

Implement the explicit `bamboo_print_config()` call using the approved output order and caller isolation. Reuse effective feature and resolved tool information. Format plain status lines with stable ordering. Report each distinct active tool version at most once per summary and use `unknown` when an optional version probe fails.

- Compare explicit and omitted calls, sibling projects, a target-only analyzer and multiple users of one tool.
- Inject an unparsable version and a disabled missing tool. Confirm an active tool's report follows the resolved executable even if another version is on PATH.
- Verify equivalent feature selections yield identical summaries and the tool version probe does not run without the call.

Record the tool versions, commands and observed results.
