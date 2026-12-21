# M7 · Comparison and release review

[Plan and approval](../PLAN.md) · [Measurement protocol](../reference.md)

Agree on release scope, performance limits and hardware matrix before evaluating results. Decide explicitly whether the first release includes DFSPH. Its implementation remains required regardless of timing.

## Acceptance

- Publish a reproducible comparison by method, boundary, resolution and hardware. Report numerical errors, convergence, simulated throughput, per-stage GPU costs, transfer waits, rendering, memory and long-run stability. Explain legacy defects and missing data.
- Report builds, automated checks, headless GPU trials and interactive trials separately. Identify regressions and obtain an explicit decision on unresolved limitations.
- Provide minimal library and Panda examples, method registration instructions, supported combinations, configuration samples, troubleshooting and a release checklist. Verify from clean consumer builds.
- Review release readiness with the owner. Publication requires a separate decision.

**Current evidence** — no benchmark or release qualification has been performed.
