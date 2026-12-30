# Proposed Drip architecture

[Product direction](vision.md) - [Approval and order](development/PLAN.md)

The owner selected a shared time loop, runtime strategy selection, compiled registration, standalone library use and Panda as the priority integration. Operation names below illustrate responsibilities. No headers, ABI, third-party packages or buffer layouts are frozen by this document.

## Dependency direction

```mermaid
flowchart LR
    Headless["Headless caller / alternate renderer"] --> Solver["Drip solver"]
    Solver --> Cuda["CUDA"]
    Application["Optional application"] --> Adapter["Drip viewer adapter"]
    Adapter --> Solver
    Adapter --> Panda["Panda Core + Window + Tools"]
    Adapter --> Interop["Panda Cuda for CUDA interop"]
```

Headless execution requires no display, window, presentation, ImGui frame, render target or draw submission. Backend build dependencies are allowed. M3 must settle engine ownership and the lifetime of outputs for other consumers. Never require a renderer to allocate the canonical simulation state.

Keep selection of the SPH method, boundary strategy and smoothing kernel distinct from GPU execution. Resolve the configured smoothing kernel before stepping and validate it against the selected method and boundary strategy. Start with CUDA. Reject invalid or unsupported combinations and unavailable devices before advancing time. Never silently substitute a different implementation. Decide the scope of any backend selection API after a second implementation has been proposed and reviewed.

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

A typed scene distinguishes the computational domain, initial fluid fill region and collision geometry. The boundary strategy prepares its own representation from the collision geometry. Leaving the computational domain fails the step submission. An opening in collision geometry inside the domain does not impose that limit.

The public solver boundary uses SI units for all dimensional inputs, settings and outputs, with GLM vector types for quantities such as positions and velocities. Application adapters convert other units before submitting inputs. Fallible operations and completion queries use `drip::Result<T>`, based on `std::expected<T, drip::Error>`. Pending and timeout are statuses. Operations that finish before returning use synchronous results. Operations that submit work for later completion use a Drip completion point.

| Operation | Inputs -> result | Invariant |
| --- | --- | --- |
| List choices | Strategy descriptors -> IDs and compatible combinations | Stable selection keys, clear unknown-ID and duplicate-ID errors |
| Create | Explicit initial particles or a typed scene, selected IDs, numerical settings and device -> solver ready after synchronous setup or after an initialization completion point | Validate compatibility, units, capacity and device. Use a completion point if startup submits GPU work that can outlive the call. Each instance owns its state. In the scene path Drip generates particles in the specified fill region within the simulation domain. |
| Submit steps or submit a simulation-time budget | Count or budget, optional step limit -> Drip completion point -> accepted steps, time advanced, remaining budget and status | Two public operations, one scheduling implementation. Acceptance of a submission precedes execution completion. Each instance accepts one active step submission at a time. The result is available without requesting a CPU snapshot. Never exceed a requested time bound. |
| Observe | Requested fields -> snapshot request with a Drip completion point -> caller-owned CPU snapshot with count, units, step number and simulation time | Capture the final state of the submission active when the request is accepted, or the current completed state when idle. Poll or wait with a timeout. The resulting copy survives later steps and solver destruction. Initially expose positions and velocities from the end of the same completed step in the order of the initial particle state. Identify unavailable fields explicitly. |
| Complete and release | Pending work -> completion or diagnostic | Enqueue success is distinct from device completion. Completion points and uncollected requests borrow the originating instance. Shutdown finishes outstanding GPU work before releasing resources. Recreate an instance after a failed partial update. Delivered CPU snapshots remain valid. |

In M3.2 the solver manages its own CUDA stream. After M4, a CUDA-specific entry point may borrow a caller's stream and expose device views to a consumer on the same device. Keep these details out of the basic C++ call and keep Panda types out of both interfaces. A standalone caller can advance to completion without managing external graphics resources. A borrowed device view is invalidated by mutation or destruction. Order all device reads before that mutation, including asynchronous reads.

### One loop, different numerical work

1. Resolve method and boundary once at creation. Changing either requires a new solver instance. A registration associates a stable ID with construction, validation and declared requirements. Reject unsupported combinations with the offending IDs and reason. Avoid a central switch in each subsystem.
2. The selected method determines a permissible dt from the current state and its numerical constraints. For a simulation-time budget, the shared loop shortens the step to the remaining budget when needed. The public API takes a count or budget with no generic fixed or maximum dt setting. Reject nonfinite or nonpositive progress. A display frame delta is a pacing input only.
3. The method advances one physical step. WCSPH can evaluate pressure directly. An iterative method can repeat neighbor-dependent work until its own criterion or iteration limit. Its iterations do not increment the public step count. The selected SPH method invokes its boundary strategy at the appropriate phases, including within corrections when required. The boundary strategy owns its representation and parameters.
4. Commit elapsed time and step count once per successful step. Report convergence, actual dt and failure stage. A failed step publishes no new state. Report the successfully completed prefix and mark a partially mutated instance unusable. For asynchronous execution distinguish queued work from confirmed results.
5. The host can consume zero, one or several steps per frame. A bounded viewer catch-up policy must report leftover time. A batch caller can request a precise step count without a frame clock.

Keep an initial compatibility table with evidence for each supported pair. For example, a positional box correction needs a contact operation. A boundary particle model may also need neighbor and density contributions. A method without those operations must reject that model. Introduce a new shared operation only when a real strategy requires it. Dispatch on the host per strategy call, keeping per-particle kernels free from registry lookups.

**Extension test.** Add a new implementation, its settings and tests, its source entry and one registration. Run it through the same solver entry points with an existing boundary. Keep extension within the solver independent of the viewer, time loop and existing algorithms. Add viewer controls when the application chooses to expose the new settings. A new physical capability that changes the contract needs owner review.

## Panda integration contract

The reviewed example in Panda `examples/compute/main.cpp` uses `Window::runLoop`, updates the view and backend, then calls `renderer.beginFrame()`, `scope.render(view)` and checks presentation. Preserve that calling shape. The following is illustrative pseudocode, not a Panda or Drip API declaration.

```mermaid
flowchart LR
    subgraph Standalone["Standalone"]
        direction TB
        Create["Create solver"] --> Advance["Advance by N physical steps"]
        Advance --> Read["Request snapshot, wait, and read"]
    end
    subgraph Viewer["Panda window callback"]
        direction TB
        Update["Update camera and viewport"] --> Adapt["adapter.update(frame.deltaSeconds)"]
        Adapt --> Render["Render current view and check presentation"]
    end
```

The application can construct the view once using the adapter's buffer. The adapter hides interop from the frame callback. The compute demo advances 512 independent fountain particles in one dispatch using frame delta. SPH needs a stable numerical dt, a variable number of kernels and method-private state. Do not copy the demo's age/lifetime fields into the solver.

### Conditional OpenCL path

[M1.4](../openspec/changes/evaluate-opencl/design.md) tests computation independently of rendering. If it succeeds, [P2](../openspec/changes/evaluate-panda-opencl/design.md) adds an optional Panda::OpenCL adapter for device matching, external memory and synchronized ownership. Drip owns numerical kernels and algorithm dependencies. Keep OpenCL types out of Panda Core and the common solver interface. Successful headless execution does not establish that the driver can import and synchronize a Vulkan buffer.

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

Both M4 variants use the same pack kernel and output layout. Consider direct output later if packing accounts for a material part of frame time. Any future direct writes must occur while the buffer is borrowed. Keep persistent simulation state independent of Vulkan allocations.

The nonblocking session stream is supplied by `SharedBuffer::submitWork`. The public `Session.hpp` has no stream getter. A design that caches an engine stream outside that callback would depend on unsupported access.

## Testable solver and backend

Design each solver component and CUDA kernel for isolated unit testing. Keep scheduling, parameter validation and resource ownership separate from the numerical operations. Give operations explicit inputs and outputs so a fixture can allocate small buffers and invoke the same backend launch path used in production. Keep launch interfaces internal to Drip. Unit tests for public contracts use the public API.

Run CUDA kernel unit tests on a real device with controlled inputs, explicit stream completion and checks of the copied outputs. Compare against independent analytical values or a CPU reference, with documented tolerances. Report lack of a device separately. Integration tests exercise complete steps and callers in addition to the unit suite.

## Build boundaries

The initial solver build uses native CMake targets and presets. During M2 adoption, the shared CMake repository supplies target warnings and format checking to Drip and Panda through a pinned CPM dependency. It has no runtime role. Window, shader generation and navigation belong to the viewer. A build containing both projects after migration must select one compatible shared package revision and isolate both projects' checks. See [M2](../openspec/changes/adopt-bamboo/design.md).

## Decisions reserved for review

Use WCSPH and PCISPH to exercise the same time loop with direct and iterative pressure handling. DFSPH follows with separate divergence and density criteria. M3.1 selected static Akinci boundary particles as the first strategy and volume maps as the next comparison candidate. Exact method compatibility and numerical checks still need review. Compare both stream arrangements on hardware in M4, then repeat with the two methods before selecting an integration for M6.
