# B09 Public header verification

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Public header contract](../design.md#public-header-checks) - [B07 checks aggregate](B07-format-checks.md)

**Specification approved.** Execution depends on B07 acceptance and implementation authorization.

## Agreed scope

Use CMake's native `VERIFY_INTERFACE_HEADER_SETS` property on targets selecting `verify-public-headers`. Cover compiled and header-only libraries with consumer-declared public or interface header file sets. Respect exclusions and keep each project's verification isolated. Do not generate wrappers per library or header. Check self-contained headers, private dependency leaks and independence from Unity and PCH.

## Approved dependency graph

Panda enables the same native property and builds `all_verify_interface_header_sets` explicitly in quality CI. Bamboo's current specification additionally requires project-local default-build verification and direct execution of source checks when building a format-enabled target.

A local CMake 4.2.3 / Ninja probe failed at generation with a cycle when a static library depended on an aggregate that in turn depended on that library's native verifier. The native verifier depends on the library. A separate local probe exercised a split graph. An independent source-check target ran on direct library builds, and the default aggregate built the native verifier. A missing standard header failed the default build and adding the include fixed it. These are isolated probes. Use the [shared dependency model](../design.md#format-checks) for the implementation.

## Handoff to Luna

Register `verify-public-headers` in the B02 registry and use project finalization to apply the native CMake property to selected targets with public or interface header file sets. Attach their verification targets to their own project's default-build `_checks` aggregate. Use the same graph for all checks that depend on built targets. Keep source checks available through the normal direct build of each participating target.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Combined checks | Select formatting and header verification on the same compiled library. The dependency graph generates successfully. A direct library build runs formatting. The default build and the explicit project aggregate exercise the native verifier. |
| Self-contained headers | Remove a required include from a public header and verify default-build failure. Restore it and verify success. Repeat with a header including a private dependency. Expose that dependency publicly and verify success. |
| Scope and isolation | Cover a compiled library, a header-only library, a private header, an excluded sibling and a nested project. Verify that only the owning project's selected public or interface headers reach verification. |
| Unity and PCH | Enable both through native CMake settings on the original library. Inspect the verifier compile commands to prove each public header compiles independently, without Unity or PCH. B14 repeats the check with the Bamboo features. |

Record the CMake and Ninja versions, native target names, compile commands and diagnostic outcomes. Use the B03 presets for supported environments.
