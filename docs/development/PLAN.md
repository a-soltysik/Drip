# Drip development plan

**Current work — review [B02 feature registration and selection](tasks/bamboo-implementation.md#b02-feature-registration-and-selection).** The [B01 scope](tasks/bamboo-implementation.md#b01-package-and-test-entry-points) and [release policy](tasks/bamboo-implementation.md#m24-bamboo-release) are approved. Planning only. The legacy checkout was
cleared at the owner's request. No remake implementation is authorized.

[Vision](../vision.md) · [Architecture](../architecture.md) · [Audit](audit.md) · [Reference runs](reference.md)

## Parallel Panda work

[P1 · Asynchronous GPU buffer readback](tasks/panda-buffer-readback.md) is a standalone handoff to a separate Panda session. It can proceed alongside M1. Drip stays pinned to Panda 1.0.0 until a compatible revision is reviewed. P1 does not depend on the choice of a second solver backend. It adds byte transfer only.

[P2 · Panda::OpenCL](tasks/panda-opencl.md) is conditional on a successful M1.4 computation trial. Review the external synchronization design before implementation. This work can proceed alongside M2. Only the OpenCL viewer path depends on a working P2 release.

## Task order

- [ ] **Owner reminder before M1.1** — rename the GitHub repository from `a-soltysik/drip` to `a-soltysik/Drip`. Update the local `origin` URL and any repository links, then verify that `git ls-remote origin HEAD` succeeds.

| Task                                                            | Phase                   | State          | Depends on                                     |
|-----------------------------------------------------------------|-------------------------|----------------|------------------------------------------------|
| [M0 · Audit and owner decisions](audit.md)                      | Design                  | Documented     | Historical Drip and Panda evidence             |
| [M1.1 · Package and first frame](tasks/panda-consumer.md)       | Integration feasibility | Spec approved  | M0                                             |
| [M1.2 · Shaders, camera and ImGui](tasks/panda-consumer.md)     | Integration feasibility | Spec approved  | M1.1                                           |
| [M1.3 · CUDA to Vulkan rendering](tasks/panda-consumer.md)       | Integration feasibility | Spec approved  | M1.2                                           |
| [M1.4 · OpenCL feasibility](tasks/opencl.md)                     | Integration feasibility | Spec approved  | M1.3                                           |
| [M2 · Bamboo, shared CMake package](tasks/shared-cmake.md)       | Build infrastructure    | Specifying     | M1.4 findings reviewed                         |
| [M3.1 · Solver contract review](tasks/solver.md)                | Library foundation      | Proposed       | [M2.4 accepted](tasks/bamboo-implementation.md#m24-bamboo-release) |
| [M3.2 · Standalone build and shared loop](tasks/solver.md)      | Library foundation      | Proposed       | M3.1                                           |
| [M4 · GPU handoff comparison](tasks/handoff.md)                 | Integration experiment  | Proposed       | M1.3, M3.2                                     |
| [M5.1 · Numerical primitives and boundaries](tasks/methods.md)  | Solver                  | Proposed       | M3.2, reference evidence for affected behavior |
| [M5.2 · WCSPH](tasks/methods.md)                                | Solver                  | Proposed       | M5.1                                           |
| [M5.3 · PCISPH extension test](tasks/methods.md)                | Solver                  | Proposed       | M5.2                                           |
| [M6 · Optional Panda application](tasks/viewer.md)              | Visualization           | Proposed       | M4, M5.3                                       |
| [M7 · First comparison and release review](tasks/acceptance.md) | Acceptance              | Proposed       | M5.3, M6, baseline evidence                    |
| [M8 · DFSPH](tasks/methods.md)                                  | Further methods         | Required later | M5.3, owner scheduling decision                |

M4 precedes M5 in the suggested queue so the interface gets an early GPU test. A viewer hardware issue blocks the viewer
path only. The solver has no viewer dependency. M8 is a required follow-up. Its numbering does not decide whether a
release must precede it.

## How to resume

“Spec approved” means the owner approved the written scope. Implementation still requires authorization. The dependency column applies to execution. Subsequent specifications can be discussed before earlier tasks have been built.

Use this page for order, status and authorization. Cards own scope, checks and current evidence. This follows Panda's
historical `docs/development/PLAN.md`, `workflow.md` and task cards at `ab89f37` and the final queue before retirement
in `d1692d5`. Use the current Panda package contract for API names.

- Resume the current authorized task. A later phase requires accepted prerequisites **and explicit owner approval**. A
  request to continue does not settle an open architecture, dependency or product decision.
- Propose the choice and its consequences before changing direction, ownership, public contracts, supported platforms or
  packages. Choose routine implementation details within approved scope.
- For each task record revisions, commands, environment, outcomes and remaining gaps. Keep build, automated tests and
  hardware observations distinct. A skipped probe is pending. Mark a task accepted only after the owner reviews the
  evidence.
- For a GPT-6 Luna handoff, specify the deliverable, allowed files and dependencies, input/output contracts, failure
  behavior, checks, expected results, evidence and explicit exclusions. List any remaining implementation choices. An
  outline or unresolved design question is never an implementation assignment. If the agreed interface is insufficient,
  report the smallest reproducer and request the owner's choice.
- Work on local `master` based on `origin/master`. For legacy measurements use the [reference protocol](reference.md) in
  a separate checkout. The baseline was preserved in Git. Its builds and measurements are still pending.

## M0 review

**Owner decisions recorded**

- Primary product is a standalone SPH library. Panda is the priority client and the visualization application is
  optional.
- Standalone means usable without rendering. Panda is allowed as a dependency. Start with CUDA and expose results to other renderers. Vulkan remains the graphics API. Vulkan Compute is outside Drip's scope. Evaluate OpenCL in M1.4. If viable, add an optional Panda::OpenCL adapter alongside Panda::Cuda. Review production solver support in M3.1.
- Select compiled and registered method and boundary strategies at runtime. Use one shared time loop. Prove the contract
  with WCSPH and PCISPH, then implement DFSPH.
- Check external Panda consumption first. Follow with a separate CPM package for warnings, formatting, C++ and CUDA static analysis and sanitizers
  before building the solver foundation. Reconsider shader extraction after M1.
- Compare both stream arrangements on hardware before choosing. Defer the boundary models to M3.1.
- Keep the M1.2 sphere billboard shaders after M2. Use default Panda navigation and read-only particle count and FPS in M1.2. Define parameter metadata and update rules in M3, then generate ImGui controls in M6.

**Acceptance** — review the scope, ownership map, extension test, comparison procedure and proposed order. Confirm that
outstanding measurements remain visible. Approving the design and authorizing M1 are distinct decisions.

**Still open** — M1.4 dependency pins, Bamboo feature contracts and initial pin, M3 API and dependency set including tests and JSON, M3 boundary
choices, M4 measured stream and layout decision, M5 numerical tolerances, M6 interaction scope and M7 release targets.
None is a reason to silently pick a new dependency.
