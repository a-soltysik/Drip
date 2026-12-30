# M2.2 and M2.3 Bamboo consumer migration

[Plan](../../../../docs/development/PLAN.md) - [Migration constraints](../design.md#migration-constraints-from-panda) - [B25 adoption review](B25-adoption.md) - [M2.4 release policy](../bamboo-implementation.md#m24-bamboo-release)

**Handoff draft.** Use the owner-reviewed full SHA from B25. Both consumers must resolve that same package revision. Record the original toolchain, revision and results before each migration. Execution requires acceptance of the preceding milestone and owner authorization.

## M2.2 Panda

Migrate in the Panda repository behind its existing option and target helpers. Load the reviewed Bamboo package through CPM at the required point for MSVC initialization. Raise the Bamboo consumer prerequisite to CMake 3.31. Map Panda's existing options to Bamboo features while keeping Panda's project policy, presets, tests and public API.

- Compare standalone configurations and compiler commands on Windows/MSVC and Linux/GCC, including mixed C++/CUDA. Keep reviewed suppressions in their current consumer scope.
- Move formatting to `panda_checks`, retain source and header ownership and update the quality workflow and contributor commands. Compare test listings and verify the removal of the old formatting-only entries.
- Verify ordinary and standalone analyzer behavior, sanitizer runtime linking, public header checks and the no-PCH control. Keep the existing CUDA-only quality checks until verified on both platforms.
- Verify visibility of nested Panda options under a parent that does not use Bamboo. For text checks, verify the current Windows checkout and WSL build arrangement and resolve the documented mirror constraint before enabling enforcement.
- Record the Panda baseline, migrated Panda SHA, Bamboo SHA, commands, results and remaining gaps. Obtain review before M2.3.

## M2.3 Drip

Migrate the Drip targets available at the time of adoption. Use the reviewed M2.2 Panda revision and the same Bamboo SHA for the combined consumer build. Preserve the existing M1 reports and their original pins. Verify each adopted feature against an actual Drip target and preserve the solver's build and test entry points.

- From clean caches, verify both package declaration orders resolve one Bamboo revision. Exercise the C++ and CUDA presets.
- Select warning escalation on one project and then the other. Inspect actual compiler commands and exercise a controlled warning. Verify each other project stays unaffected.
- Build the projects' aggregates independently. Introduce and repair a formatting violation in each project. Verify clean builds with checks disabled and no formatter discovery.
- If `DripPandaProbe` is still present, confirm its cache prefix follows the approved B06 policy and its preset still works. Record both consumer revisions and the Bamboo SHA, and submit results for M2.4 review.
