# M3 - Standalone solver and shared time loop

[Plan and approval](../../../docs/development/PLAN.md) - [Interface proposal](../../../docs/architecture.md)

## M3.1 - Contract review

Define the common solver contract using the CUDA implementation. Review the [OpenCL experiment](../evaluate-opencl/design.md) when considering a second backend. Decide separately whether to support OpenCL computation, which method to port first, and whether [Panda::OpenCL](../evaluate-panda-opencl/design.md) has sufficient evidence for visualization.

**Approved - CPU snapshots.** The basic solver API returns a caller-owned CPU copy of the requested fields from a completed step. Include the step number and simulation time. The snapshot remains valid when the solver advances again or is destroyed. For acceptance, advance 100 steps without a window or a file, request positions, then advance again and verify the earlier snapshot is unchanged. Use the asynchronous snapshot contract below. Review direct GPU sharing in M4. File format remains a separate capability.

**Approved - initial snapshot fields.** In M3.2 expose positions and velocities from the end of the selected completed step. A caller can request either field or both. In the scripted fixture, check both fields against the same completed step number and simulation time. Review sampling rules for density, pressure and other method-specific fields when specifying their numerical methods.

**Approved - CPU snapshot ordering.** Return the order of the initial particle state, supplied or generated, in every CPU snapshot, for both positions and velocities. Backend storage or neighbor-search ordering is internal. Exercise a fixture that reorders particles internally and verify that each output index still identifies the same input particle across snapshots.

**Approved - asynchronous snapshot completion.** A successful snapshot request returns a request handle with a Drip-owned `CompletionPoint`. The caller can poll without blocking or wait with a timeout. Completion means the selected step and CPU copy have both finished successfully. A timeout leaves the request pending and available for a later wait. Report a step or transfer failure explicitly. Make the owning snapshot available only after successful completion. Keep Panda types out of the public interface.

Use a controlled completion fixture to verify pending, timeout, successful completion and failure. Verify snapshot contents and step metadata after completion, including after the solver advances again.

**Approved - step submission completion.** A successful submission to advance the simulation returns a Drip `CompletionPoint`. Use the same nonblocking poll and timed wait as for a snapshot request. Submission confirms that the solver accepted the work. On successful completion make the advance outcome available, including the accepted steps, time advanced, remaining budget where applicable and diagnostics. Report execution failures explicitly. An application can wait for and observe this outcome without requesting any particle fields on the CPU. The public operation name and signature remain open.

Use a controlled completion fixture to exercise a pending step request, a timeout and a later successful result, and a failed step request. Verify the step result can be consumed without starting a snapshot transfer.

**Approved - separate step submission operations.** Expose one public operation for a requested physical step count and another for a simulation-time budget. Return a Drip `CompletionPoint` from either successful submission. Use the same internal scheduling loop and completion contract for both. In the scripted fixture, choose a budget equal to the sum of a known step sequence and verify both calls complete that same sequence and report the same elapsed simulation time.

**Approved - physical step length.** The selected SPH method determines a permissible `dt` from the state and its numerical constraints. The shared loop rejects a nonfinite or nonpositive value before stepping and shortens it when needed to fit the remaining simulation-time budget. The public submission API takes a step count or a simulation-time budget. It provides no generic fixed `dt` or maximum `dt` argument. Method-specific numerical limits are part of the method's own contract.

In M3.2 use a scripted method with a known sequence of proposed step sizes. Verify exact step counts, shortened steps under a time budget and no clock change when a proposed step cannot make valid progress.

**Approved - one active step submission per instance.** A second step submission while the first is running returns a busy error and queues no work. One submission may encompass multiple physical steps. Separate solver instances can progress independently. The caller may submit a CPU snapshot request while steps are running. Use the snapshot state selection rule below.

Use a controlled pending submission to verify the busy error and that only the original steps execute. Verify a separate instance can accept work concurrently. After the first instance completes successfully, verify it can accept the next submission.

**Approved - snapshot state selection.** Bind the request to the active step submission at the time of acceptance. Capture its final successfully completed state. If there is no active submission, capture the current completed state. Preserve the selected state for the copy before later mutations can affect it. If the bound submission fails, fail the snapshot request. Report the captured step number and simulation time.

Test a snapshot queued during a multi-step submission, a later submission completed before collection of the snapshot, an idle snapshot and a failed bound submission. Verify the asynchronous result contains the intended state rather than a newer or earlier one.

**Approved - partial step failure.** Commit the time and step count after each successful physical step. If a later step fails, report the completed prefix and identify the failed step and stage. A failed step never advances the public clock. When a step fails after partially mutating the state, mark the instance unusable and require recreation before continuing. Previously delivered CPU snapshots remain valid.

Use a controlled failure after 79 successful steps to verify the reported prefix, the failed step and clock, rejection of subsequent work on the affected instance, and independence of an earlier delivered snapshot.

Panda may provide a generic Vulkan buffer-to-host transfer where needed. Drip owns field selection, units and sample time. The caller chooses whether to render, analyze or persist a snapshot. CUDA may use its own transfer facilities. Verify the needed transfer APIs before implementing a backend-specific path.

Walk through one WCSPH step, one PCISPH step with multiple corrections and a future DFSPH step with distinct divergence and density solves. Determine which operations are common, which state is private and when each boundary contribution is needed. Compare analytic contact with boundary particles as examples only.

**Approved - configurable boundary strategies.** Select the boundary model at runtime independently of the SPH method and GPU backend. Each compiled strategy has its own settings and declares its compatibility requirements. Validate the selected combination before stepping. Keep boundary-specific numerical operations out of the shared time loop. The first strategy and the next comparison candidate are specified below.

**Approved - boundary invocation.** Each SPH method calls its selected boundary strategy during the relevant phase of its own step, including pressure correction iterations where required. The strategy owns its boundary representation and parameters. The shared time loop schedules physical steps. Extend the internal boundary operations from implemented method/strategy pairs, and validate the declared compatibility of each pair before creating a runnable solver.

**Approved - boundary implementation order.** Begin with static boundary particles following [Akinci et al.](https://cgl.ethz.ch/publications/papers/paperSol12.php). Use [volume maps](https://animation.rwth-aachen.de/publication/0565/) as the next comparison candidate to exercise the contract with a distinct representation. Validate compatibility with each SPH method before declaring the pair supported. The comparison does not imply first-release support for volume maps.

**Approved - configurable smoothing kernels.** Allow runtime selection among compiled SPH smoothing kernels, following the strategy-selection model. Declare and validate supported combinations of method, smoothing kernel and boundary strategy before stepping. Keep kernel-specific math out of the shared time loop. Use the three-dimensional Wendland C2 kernel as the first WCSPH baseline. Other methods may use different compatible kernels.

**Initial combinations planned for verification.** The current numerical plan pairs [WCSPH with Wendland C2](../implement-sph-methods/design.md#m52---wcsph-reference) and [PCISPH with a cubic B-spline](../implement-sph-methods/design.md#m53---pcisph-extension-test). Both use the same static Akinci boundary strategy. Verify each pair before declaring support. Future method, kernel and boundary combinations enter the matrix as they are specified and tested.

**Owner decisions by implementation step.** Before adding a dependency to the build, present the verified GLM and GoogleTest pins and compatibility evidence for the intended build. Before exposing live configuration updates, review which settings can apply between submissions and which need new solver state. Use the existing snapshot scope for positions and velocities. Review any new sampled fields when a caller needs them. Review public CUDA interop, including device-view lifetimes, after M4 produces evidence. Continue work on the basic solver contract while these later decisions are pending.

**Approved - public error model.** Use `drip::Result<T>` as an alias for `std::expected<T, drip::Error>`. Give the error a machine-readable category, a diagnostic message and optional native backend information. Return input and busy errors at submission. Report execution and transfer failures through completion. Pending and timeout are ordinary status values. Preserve the completed step count, time and failure stage when a step submission fails after making progress. Keep Panda types out of the public interface.

**Approved - SI units.** Express all dimensional inputs, public settings and reported fields in SI. Document the unit for each quantity, including metre for length, second for time, kilogram for mass and kilogram per cubic metre for density. Convert file, UI or caller-specific units before passing values to the solver. Use the same physical units for WCSPH and PCISPH fixtures.

**Approved - typed strategy configurations.** Each strategy owns its own typed configuration structure. The ImGui application may combine the configurations it edits in an application-local `std::variant` and dispatch the editor using `std::visit`. Keep that variant and widget dispatch outside the solver. Solver-side validation is authoritative. Parameter descriptions and update rules still inform editor controls.

**Approved - typed settings and explicit controls.** Use the typed configuration structs and document each setting's owner, units, constraints, default when applicable and update rules. Keep validation in the solver so callers can use it independently of ImGui, Panda or a file parser. In M6 the viewer explicitly chooses and binds the fields it edits. Review a public runtime metadata API only when an actual client needs to discover parameter descriptions dynamically.

**Approved - parameter update boundary.** Use one accepted set of physical parameters for every step in an active submission. The application stages edits until that submission finishes. The solver validates them at the submission boundary. Accepted edits apply to the next submission. Rejected edits preserve the previous accepted values. Display-only edits may apply immediately in the viewer.

In the contract test, stage a coefficient change while several steps are pending. Verify all steps in that submission use the original value and the next submission uses the validated replacement. Exercise rejection and verify the accepted value stays unchanged.

**Approved - strategy lifetime.** Select the SPH method and boundary model when creating a solver instance. Changing either requires explicitly creating a new instance. An editor selection can stage the new configuration while the current simulation continues unchanged. Preserve validation of the new method/boundary pair before a replacement instance starts stepping.

**Approved - two initial state inputs.** Drip accepts either an explicit initial particle state or a typed scene description. For a scene, the caller provides the simulation domain, a separate initial fluid fill region and particle spacing. Drip prepares the initial particles within that region and validates placement against the domain and selected boundary strategy. Both paths use the same validated solver initialization. Keep file parsing in the application.

M3.2 verifies the explicit-state path with scripted fixtures. M5.1 adds and unit-tests the scene preparation path. Verify a fill region occupying only part of the domain. After preparation, compare both paths using identical initial particles and the same strategy settings.

**Approved - initial fill geometry.** The first scene generator fills a rectangular volume at the requested particle spacing. The explicit-particle path remains available for initial states of other shapes. Keep this fill geometry independent of the static triangle meshes used for collisions.

**Approved - smoothing length.** An explicitly configured smoothing length `h` in metres takes precedence. Otherwise, derive `h` from the scene's initial particle spacing using the documented relation for the selected method and kernel. For explicit initial particles, use either a supplied `h` or a caller-supplied reference spacing to resolve the smoothing length. Preserve the supplied positions. A method can require reference spacing for a separate numerical operation, as [PCISPH does for its pressure-correction prototype](../implement-sph-methods/design.md#m53---pcisph-extension-test). Specify the default relation and the kernel's support radius convention in M5 before implementing the numerical method.

**Approved - scene geometry responsibilities.** Treat the simulation domain as the computational extent, the fill region as the source of initial fluid particles, and collision geometry as input to the selected boundary strategy. A domain face is a physical wall only if the scene defines collision geometry there. The Akinci strategy prepares static boundary particles from the scene's collision geometry. Test a partially filled scene with an obstacle inside the domain and an open-top container entirely within the domain. When a fluid particle leaves the computational extent, fail the step submission with a diagnostic. Report the completed prefix and apply the existing partial-failure rules. Preserve particle count and mass. Passing through an opening while still inside the computational extent remains a valid step.

**Approved - static collision meshes.** The first boundary strategy accepts static triangle meshes as collision geometry. Prepare the Akinci boundary particle representation from their surfaces. A scene can provide meshes directly or through an application import step. Keep mesh file parsing outside the solver. An open container mesh describes only the faces actually supplied.

**Approved - synchronous calls and asynchronous submissions.** Return an ordinary result for operations that finish before returning, including synchronous CUDA calls. Use a Drip `CompletionPoint` when the operation submits work whose completion the caller must observe later. Report validation and submission failures immediately. Use the existing poll and timed-wait contract for asynchronous execution.

**Approved - solver creation.** Keep creation synchronous when it only validates inputs, prepares CPU state and performs CUDA setup or transfers that complete before return. The returned instance is ready for its first request. If a startup path submits kernels or other GPU work and returns before that work completes, expose an initialization completion point. The caller confirms successful completion before submitting the first step or snapshot on that path. The eventual API shape remains open.

**Approved - scene formats.** Drop compatibility with the legacy Drip JSON format from the remake. Use new typed inputs. Decide separately whether and how the application serializes new scenes. Keep historical numerical evidence tied to the reference checkout.

**Approved - C++ test framework.** Use GoogleTest with CTest for Drip's C++ tests. Add gMock only where a case needs it. Resolve the test dependency only when Drip tests are enabled. Verify that a separate consumer building Drip with tests disabled does not resolve GoogleTest. Review the exact pin with the dependency set before implementation.

**Approved - unit coverage across CPU and CUDA.** Include unit tests for every implemented solver component and GPU kernel, including validation, scheduling, completion and numerical operations. Design internal backend launch paths to accept explicit fixture buffers and a CUDA stream. Run the production kernels themselves in the device tests and verify their results after completion. Keep those internal launch paths out of the public interface. Separate CPU evidence, CUDA build evidence and actual device results in CTest reporting.

**Approved - GLM types.** Use GLM types for public solver vectors such as positions and velocities, and reuse GLM operations where applicable. Expose GLM as a public library dependency and verify a single compatible GLM resolution in the build with Panda. The host API types do not define the CUDA storage or renderer record layout. Review the dependency pin before integration.

**Approved - shared dependency pins.** Pin GLM and GoogleTest to verified immutable revisions for the initial M3 build. Align both pins when adopting the reviewed Panda revision from M2.2, and verify single CPM resolution in a combined build, including GoogleTest when both projects enable tests.

**Approved - CUDA primitives.** Use Thrust and CUB supplied by the CUDA Toolkit inside the CUDA backend. Choose the appropriate primitive when implementing each operation, including sort, scan and reduction. Keep their headers and types out of the public solver interface. Verify device work is submitted in the intended order on the selected stream.

**Approved - completion and shutdown lifetime.** A completion point or uncollected snapshot request requires the originating solver instance to remain alive. These handles do not extend its lifetime. Solver shutdown finishes outstanding GPU work before releasing its resources. A collected CPU snapshot owns its data and survives shutdown.

For M3.2, exercise shutdown while work is pending and verify resources remain valid until that work finishes. Verify that a CPU snapshot collected earlier can still be read after destruction of the solver.

**Approved - initial CUDA API scope.** In M3.2 each solver instance manages its own CUDA stream on the selected device. A headless caller uses step submissions, completion points and CPU snapshots. Keep CUDA stream borrowing and borrowed device views outside the public M3.2 interface. Compare both stream arrangements in M4 before choosing the public GPU handoff contract.

**Acceptance** - review standalone and Panda call sequences, a compatibility matrix including rejection paths, a second-method extension walkthrough and explicit device, stream and lifetime rules. The loop must not contain method-specific branches.

## M3.2 - Library foundation

Set up the solver build independently of the temporary M1 probes. Preserve the verified M1.2 sphere shaders, including their GLSL include, binding and layout notes, and reports for reuse in M4 and M6. Keep the probes and shaders out of the standalone build. Implement the smallest approved contract with a scripted single-pass strategy and a test strategy requiring several inner iterations.

### Handoff to Luna

1. Establish the [solver build and test entry points](#first-step---solver-build-and-tests).
2. Implement initial particle validation and strategy registration. Use a single-pass and an iterative scripted strategy to verify method dispatch and that the time loop remains shared.
3. Implement submission, completion and snapshot behavior. Exercise pending and timeout in controlled tests, and validate actual completion and transfer on CUDA separately. Put the GoogleTest/CTest structure for invoking and checking individual CUDA kernels in place with the first CUDA work.

Keep numerical SPH operators in M5 and public GPU interop in the post-M4 contract. Start only after the M3.1 review and the existing implementation authorization gate.

**Acceptance**

- Create the headless solver from caller-supplied particles and verify that synchronous creation accepts a first request immediately. If M3.2 introduces asynchronous initialization, verify pending and failed initialization separately and submit the first request after successful completion. Use a scripted strategy to submit 100 steps and request positions on the CPU. Exercise a nonblocking poll and timed wait. Check the owning snapshot and its completed step and time, then advance again and verify the snapshot stays unchanged. Use deterministic test-controlled completion for pending and timeout assertions.
- Configure and build a separate library consumer with the viewer disabled on both approved platforms. Exercise every implemented backend on supported hardware without creating a surface, calling a renderer or submitting a frame. Advance a fixed number of steps and consume the resulting fields from a second caller. Check public headers from the consumer. A backend may depend on Panda and its toolchain.
- Test unknown IDs, unsupported method and boundary combinations, and unavailable hardware separately. Report the reason before any step and never substitute a different implementation. No placeholder backend is required.
- Use one loop in batch and frame-budget tests. Verify zero budget, invalid dt, shortened last step, step limit and remainder, inner failure and exactly one time increment per successful physical step. Compare identical accepted step sequences, independent of presentation.
- Reject duplicate or unknown strategy IDs, unsupported pairs and invalid inputs before stepping. Interleave two instances and verify independent state. Add a strategy by source registration and tests alone.
- Exercise the selected presets, warning and formatting policies, automated tests and minimal CI independently of display availability.

**Current evidence** - the old factory always chooses Sph. The new interface exists only as a proposal.

### First step - Solver build and tests

- Set up the Drip C++ library target, the native CUDA build path and GoogleTest/CTest with the smallest native CMake configuration needed for these targets. Limit changes to Drip build files, solver sources, tests and instructions needed to run the build and tests. Use verified immutable dependency pins. Adopt verified Bamboo features in the separate M2 migration.
- Verify a clean configuration and build with tests enabled, then run a CTest smoke test that links the library. Verify a separate consumer can configure and link the library with tests disabled and without resolving GoogleTest. Use the approved Windows and Linux toolchains and record actual results per environment.
- Record CUDA compilation and device execution separately. Use the first production CUDA operation to establish its isolated device unit test. The next steps add strategy registration, scheduling and completion. Keep viewer integration and numerical SPH operators in their own tasks.
