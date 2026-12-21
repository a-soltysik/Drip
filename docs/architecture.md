# Proposed Drip architecture

[Product direction](vision.md) · [Evidence](development/audit.md) · [Approval and order](development/PLAN.md)

The owner selected a shared time loop, runtime strategy selection, compiled registration, standalone library use and Panda as the priority integration. Operation names below illustrate responsibilities. No headers, ABI, third-party packages or buffer layouts are frozen by this document.

## Dependency direction

```text
Headless caller / alternate renderer ──► Drip solver ──► CUDA
                                             ▲
Optional application ──► Drip viewer adapter ─┘
                               └──► Panda Core + Window + Tools
                                    Panda Cuda for CUDA interop
```

Headless execution requires no display, window, presentation, ImGui frame, render target or draw submission. Backend build dependencies are allowed. M3 must settle engine ownership and the lifetime of outputs for other consumers. Never require a renderer to allocate the canonical simulation state.

Keep method and boundary choices distinct from GPU execution. Start with CUDA. Reject invalid or unsupported combinations and unavailable devices before advancing time. Never silently substitute a different implementation. Decide the scope of any backend selection API after a second implementation has been proposed and reviewed.

| Responsibility | Proposed owner | Excluded |
| --- | --- | --- |
| Validated physical inputs, initial state, clock, step count, diagnostics | One solver instance | Window events, render cadence, file parser and global particle pointers |
| Stability bound, force or constraint evaluation, inner iterations, scratch and convergence | Selected SPH method | Advancing global time or presenting frames |
| Boundary representation, contributions and contact response | Selected boundary strategy | Hardwired position clamp after every method |
| Grid, neighbor traversal, smoothing functions | Reusable numerical routines where conventions match | Requirement to use one kernel or search algorithm everywhere |
| Render fields, packing, program bindings and transfer sequence | Drip visualization adapter | Physical state ownership or selection of numerical methods |
| GPU resource export, device matching, timeline handoff, drawing and window services | Panda public API | SPH policy and scene parameters |
| Scene input, startup selection, interaction and pacing | Host application | A second physics loop |

## Solver interface for review

| Operation | Inputs → result | Invariant |
| --- | --- | --- |
| List choices | Method and boundary descriptors → IDs, compatible combinations and settings | Stable selection keys, clear unknown-ID and duplicate-ID errors |
| Create | Initial particles or validated scene, selected IDs, numerical settings and device → instance | Validate compatibility, units, capacity and device before stepping. Each instance owns its state. |
| Advance | One step or a simulation-time budget, optional step limit → accepted steps, time advanced, remaining budget and status | One scheduling implementation for both callers. Never exceed a requested time bound. No silent skipping on a step limit. |
| Observe | Requested fields and completed step → read-only data with count, units and sample time | Identify unavailable fields and pre/post-step sampling explicitly. No render colors in the method contract. |
| Complete and release | Pending work → completion or diagnostic | Enqueue success is distinct from device completion. No reuse after a failed partial update until a valid state is restored or recreated. |

A small CUDA-specific entry point may borrow a caller's stream and expose device views to a consumer on the same device. Keep these details out of the basic C++ call and keep Panda types out of both interfaces. A standalone caller can advance to completion without managing external graphics resources. A view is invalidated by mutation or destruction. Order all device reads before that mutation, including asynchronous reads.

### One loop, different numerical work

1. Resolve method and boundary once at creation. A registration associates a stable ID with construction, validation and declared requirements. Reject unsupported combinations with the offending IDs and reason. Avoid a central switch in each subsystem.
2. The shared loop asks for a permitted dt using current state and strategy restrictions. Clamp to remaining requested simulated time when applicable. Reject nonfinite or nonpositive progress. A display frame delta is a pacing input only.
3. The method advances one physical step. WCSPH can evaluate pressure directly. An iterative method can repeat neighbor-dependent work until its own criterion or iteration limit. Its iterations do not increment the public step count. The strategy calls boundary operations at the physically appropriate points, including during any iterations.
4. Commit elapsed time and step count once per successful step. Report convergence, actual dt and failure stage. A failed trial must not publish a new state. Without rollback, mark partially mutated state unusable. For asynchronous execution distinguish queued work from confirmed results.
5. The host can consume zero, one or several steps per frame. A bounded viewer catch-up policy must report leftover time. A batch caller can request a precise step count without a frame clock.

Keep an initial compatibility table with evidence for each supported pair. For example, a positional box correction needs a contact operation. A boundary particle model may also need neighbor and density contributions. A method without those operations must reject that model. Introduce a new shared operation only when a real strategy requires it. Dispatch on the host per strategy call, keeping per-particle kernels free from registry lookups.

**Extension test.** Add a new implementation, its settings and tests, its source entry and one registration. Run it from the same caller with an existing boundary. The loop, existing algorithms, viewer and common parser must remain unchanged for an implementation within the existing contract. A new physical capability that changes the contract needs owner review.

## Panda integration contract

The reviewed example in Panda `examples/compute/main.cpp` uses `Window::runLoop`, updates the view and backend, then calls `renderer.beginFrame()`, `scope.render(view)` and checks presentation. Preserve that calling shape. The following is illustrative pseudocode, not a Panda or Drip API declaration.

```text
standalone                         Panda window callback
create solver                      update camera and viewport
advance by N physical steps        adapter.update(frame.deltaSeconds)
check completion and read fields   render current view and check presentation
```

The application can construct the view once using the adapter's buffer. The adapter hides interop from the frame callback. The compute demo advances 512 independent fountain particles in one dispatch using frame delta. SPH needs a stable numerical dt, a variable number of kernels and method-private state. Do not copy the demo's age/lifetime fields into the solver.

### Conditional OpenCL path

[M1.4](development/tasks/opencl.md) tests computation independently of rendering. If it succeeds, [P2](development/tasks/panda-opencl.md) adds an optional Panda::OpenCL adapter for device matching, external memory and synchronized ownership. Drip owns numerical kernels and algorithm dependencies. Keep OpenCL types out of Panda Core and the common solver interface. Successful headless execution does not establish that the driver can import and synchronize a Vulkan buffer.

### CUDA to Vulkan path

1. Create the engine with external memory support and check window rendering, memory export, timeline semaphore export and CUDA availability. Match the Vulkan device UUID through `panda::cuda::Session::create`. Ensure solver allocations use the matching device. Reject mismatches before submitting work.
2. Create and import a storage buffer once through `ExternalBufferManager` and `Session::importBuffer`. Verify a paired semaphore. Bind a procedural program and validate record count, byte size, offsets, alignment and shader stride. Initialize data before the first draw even when delta is zero.
3. Serialize each buffer cycle. Release once, submit work on the borrowed stream, then queue acquire with the same token. On successful submission queue acquire even if `workResult` failed, then propagate the callback failure. On an outer submission failure stop normal rendering and report the error. Never wait for a signal that failed to queue. The token's fault check is private to Panda. Report acquire and presentation failures.
4. No full particle readback in the frame path. Measure small scalar reductions such as CFL independently. Prove skipped frames, resize and shutdown cannot leave an outstanding access. Stop submissions, drain work, release all imported buffer copies and views before engine destruction. The window outlives the engine.

### Choices to validate on hardware

| Candidate | Why try it | Cost and required evidence |
| --- | --- | --- |
| Borrow the Panda stream for physical steps and one pack kernel | Matches the demo and orders writes and reads on one stream. Keep persistent state separate from the borrowed output. | Vulkan ownership is away during physics. Bind all kernels, Thrust calls and copies to the correct stream. Measure stalls and host reductions. |
| Solver stream with a separate publication step | Can run physics without releasing the display buffer for the full step. | Wait on a solver-ready event before packing and a read-complete event before overwriting state. Prove no cross-stream race or cycle. |
| Direct output versus a pack kernel | Compare writing selected visualization records directly against gathering selected solver arrays. | Measure bytes, VRAM and wait time. Direct writes are legal only while the buffer is borrowed. Never make persistent simulation state depend on a Vulkan allocation. |

The nonblocking session stream is supplied by `SharedBuffer::submitWork`. The public `Session.hpp` has no stream getter. A design that caches an engine stream outside that callback would depend on unsupported access.

## Build boundaries

The shared CMake repository supplies target warnings and format checking to both Drip and Panda through pinned CPM source dependencies. It has no runtime role. Window, shader generation and navigation belong to the viewer. A build containing both projects must select one compatible shared package revision and isolate both projects' checks. See [M2](development/tasks/shared-cmake.md).

## Decisions reserved for review

Use WCSPH and PCISPH to exercise the same time loop with direct and iterative pressure handling. DFSPH follows with separate divergence and density criteria. The boundary examples above are illustrative until M3.1. Compare both stream arrangements on hardware in M4, then repeat with the two methods before selecting an integration for M6.
