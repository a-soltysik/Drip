---
name: drip-project-maintenance
description: Keep Drip documentation aligned with changes to implementation, public contracts, build commands, verification evidence, conventions, or milestone status. Use for documentation cleanup and read-only consistency reviews.
---

# Maintain Drip documentation

## Find the source of truth

- Use the [roadmap](../../../docs/development/PLAN.md) for milestone status and
  dependencies. Use the [OpenSpec index](../../../README.md#development-plan)
  to find the affected change. Requirements describe observable behavior,
  design records decisions, and tasks record delivery and verification.
- Use the [architecture](../../../docs/architecture.md) for component boundaries
  and the [conventions](../../../docs/development/conventions.md) for standing
  contributor rules. Keep automated style rules in their tool configurations.

## Update the affected material

- Search for the changed behavior, command, status, or path and for links to it.
  Update the document that owns the information and repair affected references.
  Replace stale instructions in place. Keep relevant rationale and evidence.
- Mark delivery and roadmap progress from actual results. Keep proposed
  behavior, implementation, completed checks, and acceptance distinct. Record
  build, automated test, GPU, and interactive results separately. Leave skipped
  checks pending.
- Keep change plans and evidence as milestones finish. Leave archival decisions
  for the end of the remake. Limit edits to material affected by the request.
  Return findings only when the user asks for a read-only review.

## Verify the documentation

- Keep prose and diagram labels in English and ASCII. Use Mermaid for diagrams
  and verify local links and heading anchors after moves or renames.
- Run `openspec validate --all --strict` when OpenSpec artifacts change. Review
  the diff for stale claims, contradictions, and duplicated rules. Report the
  checks that ran and any remaining gaps.
