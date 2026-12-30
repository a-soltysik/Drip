# M7 - Comparison and release review

[Plan and approval](../../../docs/development/PLAN.md) - [Numerical references](../implement-sph-methods/design.md)

Make the 1.0 scope and release decision after using the incrementally built product and checking it against the owner's expectations. Review performance and supported hardware using the evidence gathered in the preceding tasks. DFSPH remains an agreed follow-up and its relationship to the release is an owner decision.

## Acceptance

- Publish a reproducible comparison by method, boundary, resolution and hardware. Report numerical errors, convergence, simulated throughput, per-stage GPU costs, transfer waits, rendering, memory and long-run stability. Explain departures from published setups and report missing data.
- Report builds, automated checks, headless GPU trials and interactive trials separately. Identify regressions and obtain an explicit decision on unresolved limitations.
- Provide minimal library and Panda examples, method registration instructions, supported combinations, configuration samples, troubleshooting and a release checklist. Verify from clean consumer builds.
- Review release readiness with the owner. Publication requires a separate decision.

**Current evidence** - no benchmark or release qualification has been performed.
