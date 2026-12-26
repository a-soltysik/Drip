# Drip development plan

**Current work — review the [M3.1 solver contract](tasks/solver.md#m31--contract-review). Bamboo handoffs B01–B25 and the [consumer migration handoff](tasks/bamboo/M2-consumer-migration.md) are written. The migration pin depends on B25 evidence.** The owner approved the [B01 scope](tasks/bamboo/B01-package.md), [B02.1–B02.7 specifications](tasks/bamboo/B02-features.md#task-boundaries), [B03 CI specification](tasks/bamboo/B03-ci.md), [B04 setup specification](tasks/bamboo/B04-setup.md), [B05 compiler options and warnings specification](tasks/bamboo/B05-compiler-options.md), [B06 cache visibility specification](tasks/bamboo/B06-cache-visibility.md), [B07 checks and formatting specification](tasks/bamboo/B07-format-checks.md), [B08 text checks specification](tasks/bamboo/B08-text-checks.md), [B09 public header verification specification](tasks/bamboo/B09-public-headers.md), [B10 compilation database scope](tasks/bamboo/B10-compile-commands.md), [B11 C++ analysis scope](tasks/bamboo/B11-cxx-analysis.md), [B12 CUDA analysis scope](tasks/bamboo/B12-cuda-analysis.md), [B13 CUDA properties and IPO scope](tasks/bamboo/B13-cuda-properties-ipo.md) and [release policy](tasks/bamboo-implementation.md#m24-bamboo-release). Implementation and acceptance remain pending. Planning only. The legacy checkout was
cleared in the planning branch at the owner's request. This documentation can coexist with the legacy source on `master`. No remake implementation is authorized.

[Vision](../vision.md) · [Architecture](../architecture.md) · [Audit](audit.md) · [Reference runs](reference.md)

## Parallel Panda work

[P1 · Asynchronous GPU buffer readback](tasks/panda-buffer-readback.md) is a standalone handoff to a separate Panda session. It can proceed alongside M1. Drip stays pinned to Panda 1.0.0 until a compatible revision is reviewed. P1 does not depend on the choice of a second solver backend. It adds byte transfer only.

[P2 · Panda::OpenCL](tasks/panda-opencl.md) is conditional on a successful M1.4 computation trial. Review the external synchronization design before implementation. This work can proceed alongside M2. Only the OpenCL viewer path depends on a working P2 release.

## Rename the repository before M1.1

**Required prerequisite · Pending.** Rename the GitHub repository from `a-soltysik/drip` to `a-soltysik/Drip`. Verify the canonical name on GitHub, update the local `origin` and affected repository links, and verify `git ls-remote origin HEAD` succeeds against the updated URL. Record the result here before starting M1.1.

## Task order

| Task                                                            | Phase                   | State          | Depends on                                     |
|-----------------------------------------------------------------|-------------------------|----------------|------------------------------------------------|
| [M0 · Audit and owner decisions](audit.md)                      | Design                  | Documented     | Historical Drip and Panda evidence             |
| [M1.1 · Package and first frame](tasks/panda-consumer.md)       | Integration feasibility | Spec approved  | M0, [verified repository rename](#rename-the-repository-before-m11) |
| [M1.2 · Shaders, camera and ImGui](tasks/panda-consumer.md)     | Integration feasibility | Spec approved  | M1.1                                           |
| [M1.3 · CUDA to Vulkan rendering](tasks/panda-consumer.md)       | Integration feasibility | Spec approved  | M1.2                                           |
| [M1.4 · OpenCL feasibility](tasks/opencl.md)                     | Integration feasibility | Spec approved  | M1.3                                           |
| [M2 · Bamboo, shared CMake package](tasks/shared-cmake.md)       | Build infrastructure    | Specifying     | M0                                             |
| [M3.1 · Solver contract review](tasks/solver.md)                | Library foundation      | Proposed       | M0                                             |
| [M3.2 · Standalone build and shared loop](tasks/solver.md)      | Library foundation      | Proposed       | M3.1                                           |
| [M4 · GPU handoff comparison](tasks/handoff.md)                 | Integration experiment  | Proposed       | M1.3, M3.2                                     |
| [M5.1 · Numerical primitives and boundaries](tasks/methods.md)  | Solver                  | Proposed       | M3.2, published formulations and independent reference cases |
| [M5.2 · WCSPH](tasks/methods.md)                                | Solver                  | Proposed       | M5.1                                           |
| [M5.3 · PCISPH extension test](tasks/methods.md)                | Solver                  | Proposed       | M5.2                                           |
| [M6 · Optional Panda application](tasks/viewer.md)              | Visualization           | Proposed       | M4, M5.3                                       |
| [M7 · First comparison and release review](tasks/acceptance.md) | Acceptance              | Proposed       | M5.3, M6, remake test and benchmark evidence                    |
| [M8 · DFSPH](tasks/methods.md)                                  | Further methods         | Required later | M5.3, owner scheduling decision                |

M4 precedes M5 in the suggested queue so the interface gets an early GPU test. A viewer hardware issue blocks the viewer
path only. The solver has no viewer dependency. M8 is a required follow-up. Its numbering does not decide whether a
release must precede it.

**Approved build sequence.** Develop M3 with the native CMake targets and presets needed to build and test the solver. Develop Bamboo in its own queue and adopt its features in the consumers after verification. M1.4 remains a separate OpenCL investigation. Its findings inform OpenCL adoption and the conditional Panda adapter.

## How to resume

“Spec approved” means the owner approved the written scope. Implementation still requires authorization. The dependency column applies to execution. Subsequent specifications can be discussed before earlier tasks have been built.

Use this page for order, status and authorization. Cards own scope, checks and current evidence. This follows Panda's
historical `docs/development/PLAN.md`, `workflow.md` and task cards at `ab89f37` and the final queue before retirement
in `d1692d5`. Use the current Panda package contract for API names.

- Resume the current authorized task. A later phase requires accepted prerequisites **and explicit owner approval**. A
  request to continue does not settle an open architecture, dependency or product decision.
- Propose the choice and its consequences before changing direction, ownership, public contracts, supported platforms or
  packages. Choose routine implementation details within approved scope.
- Build the product incrementally. In planning, settle the architecture, the capabilities worth supporting and the boundaries between components. At each implementation step, choose the simplest documented approach for routine details such as default values, sampling resolution and equivalent calculations. Record the choice with its evidence when implementing and testing that step. Bring it to owner review when it changes the architecture, supported capabilities or public contract.
- Add complexity when a reproducible case shows a real need and verify that the change addresses it. Keep unverified possibilities as follow-up research. Treat 1.0 as a release decision after the owner has used the product and confirmed it behaves as expected.
- In each affected task, mark open **owner decisions** and **conditional additions** next to the relevant work. State when the decision is needed, what evidence to bring, and which work can proceed before it. For a conditional addition, state what would justify proposing it. The condition triggers a review. The owner decides whether to add the capability after seeing the evidence and options.
- For each task record revisions, commands, environment, outcomes and remaining gaps. Keep build, automated tests and
  hardware observations distinct. A skipped probe is pending. Mark a task accepted only after the owner reviews the
  evidence.
- For a GPT-6 Luna handoff, specify the deliverable, allowed files and dependencies, input/output contracts, failure
  behavior, checks, expected results, evidence and explicit exclusions. List any remaining implementation choices. An
  outline or unresolved design question is never an implementation assignment. If the agreed interface is insufficient,
  report the smallest reproducer and request the owner's choice.
- Work on local `master` based on `origin/master`. Follow the [numerical baseline and comparison requirements](tasks/methods.md#numerical-baselines-and-changes) for every method. Link its component sources, explain Drip-specific choices and measure improvements against the reproducible baseline before adopting them. Make numerical coefficients configurable in the first version and use comparative results to guide later simplification.

## M0 review

**Owner decisions recorded**

- Primary product is a standalone SPH library. Panda is the priority client and the visualization application is
  optional.
- Standalone means usable without rendering. Panda is allowed as a dependency. Start with CUDA and expose results to other renderers. Vulkan remains the graphics API. Vulkan Compute is outside Drip's scope. Evaluate OpenCL in M1.4. If viable, review production solver support and an optional Panda::OpenCL adapter alongside Panda::Cuda.
- Select compiled and registered method and boundary strategies at runtime. Use one shared time loop. Prove the contract
  with WCSPH and PCISPH, then implement DFSPH.
- Check external Panda consumption in M1. Develop the separate CPM package for warnings, formatting, C++ and CUDA static analysis and sanitizers on its own track. Reconsider shader extraction after M1.
- Compare both stream arrangements on hardware before choosing. Defer the boundary models to M3.1.
- Preserve the M1.2 sphere billboard shaders for reuse. Use default Panda navigation and read-only particle count and FPS in M1.2. Define typed settings and update rules in M3. Bind the controls for selected fields explicitly in M6.

**Acceptance** — review the scope, ownership map, extension test, comparison procedure and proposed order. Confirm that
outstanding measurements remain visible. Approving the design and authorizing M1 are distinct decisions.

**Reviews by milestone** — Use the task cards to determine what needs a decision at each step. M1.1 has approved scope. It starts after the repository rename is verified and implementation is authorized. M3.2 has a bounded build-and-test task. Later decisions about GPU handoff, additional numerical capabilities, viewer extensions and publication stay with their respective milestones.
