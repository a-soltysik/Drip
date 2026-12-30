# Contributor instructions

## Find the relevant material

| Topic | Where to look |
| --- | --- |
| Current milestone, status, and dependencies | [Development plan](docs/development/PLAN.md) |
| Scope, behavior, checks, and evidence for a milestone | [OpenSpec change index](README.md#development-plan) |
| Product scope and component boundaries | [Vision](docs/vision.md) and [architecture](docs/architecture.md) |
| C++, CUDA, CMake, and documentation conventions | [Project conventions](docs/development/conventions.md) |
| Numerical reference cases and comparison protocol | [Reference experiments](docs/development/reference.md) and [numerical method design](openspec/changes/implement-sph-methods/design.md) |

Read the conventions before changing code or build files. Read the relevant
OpenSpec requirements, design, and tasks before implementation. Published
requirements live in `openspec/specs/`. Active changes and their evidence live
in `openspec/changes/`.

## Work on the remake

- Implement the requested milestone within its agreed scope. Use the linked
  design for its file layout, dependencies, and verification commands.
- Keep the standalone solver usable without a window or renderer. Use Panda's
  public package and APIs for integration. Changes to Panda and Bamboo belong
  in their respective repositories.
- Use [drip-project-maintenance](.agents/skills/drip-project-maintenance/SKILL.md)
  for documentation edits and when implementation changes documented behavior,
  commands, verification evidence, or milestone status.
- Preserve unrelated workspace changes. Stage, commit, or push only when asked.

## Verify and report

- Run the checks required by the milestone. Report Windows and Linux builds,
  automated tests, GPU execution, and interactive observations separately.
  Record commands, tool versions, results, and skipped checks in the change.
