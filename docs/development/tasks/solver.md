# M3 · Standalone solver and shared time loop

[Plan and approval](../PLAN.md) · [Interface proposal](../../architecture.md)

## M3.1 · Contract review

Review the [OpenCL experiment](opencl.md) before fixing backend boundaries. Decide separately whether to support OpenCL computation, which method to port first, and whether [Panda::OpenCL](panda-opencl.md) has sufficient evidence for visualization. A missing interop feature must not block CUDA development or invalidate a successful headless computation.

**Open decision — observing results.** Walk through an application asking for positions after 100 steps without a window or a file. Proposed split for owner review: Panda supplies generic Vulkan buffer-to-host transfer, Drip selects and describes particle fields and their time level, and the caller chooses whether to render, analyze or persist them. CUDA can use its own transfer facilities. Check public API availability and decide whether a Panda change is needed. A CPU snapshot on request, direct GPU sharing with another renderer and a file format are three separate capabilities. None is implied by the M1.3 probe.

Walk through one WCSPH step, one PCISPH step with multiple corrections and a future DFSPH step with distinct divergence and density solves. Determine which operations are common, which state is private and when each boundary contribution is needed. Compare analytic contact with boundary particles as examples only.

**Owner gate.** Select boundary models and supported combinations, host and CUDA interface, error and completion semantics, units, configuration and testing dependencies. Decide legacy file compatibility and how clients receive field views. Document sample times and the limits of borrowed data. No model is preselected.

**Parameter metadata.** The owner selected M3 for defining settings and update rules, and M6 for generating ImGui controls. Specify typed values, stable keys, ownership, units, defaults, constraints, supported methods and when changes take effect. Document invalidation and error handling. Exercise a display radius, physical smoothing length, spacing and one method coefficient in the review. Display-only metadata belongs to the viewer. Keep solver validation usable without ImGui, Panda or a file parser. Review concrete representation and update semantics before M3.2.

**Acceptance** — review standalone and Panda call sequences, a compatibility matrix including rejection paths, a second-method extension walkthrough and explicit device, stream and lifetime rules. The loop must not contain method-specific branches.

## M3.2 · Library foundation

Retire the temporary root consumer after M2 evidence is recorded. Preserve the verified M1.2 sphere shaders, including their GLSL include, binding and layout notes, and reports for reuse in M4 and M6. Keep them out of the standalone build. Implement the smallest approved contract with a scripted single-pass strategy and a test strategy requiring several inner iterations.

**Acceptance**

- Configure and build a separate library consumer with the viewer disabled on both approved platforms. Exercise every implemented backend on supported hardware without creating a surface, calling a renderer or submitting a frame. Advance a fixed number of steps and consume the resulting fields from a second caller. Check public headers from the consumer. A backend may depend on Panda and its toolchain.
- Test unknown IDs, unsupported method and boundary combinations, and unavailable hardware separately. Report the reason before any step and never substitute a different implementation. No placeholder backend is required.
- Use one loop in batch and frame-budget tests. Verify zero budget, invalid dt, shortened last step, step limit and remainder, inner failure and exactly one time increment per successful physical step. Compare identical accepted step sequences, independent of presentation.
- Reject duplicate or unknown strategy IDs, unsupported pairs and invalid inputs before stepping. Interleave two instances and verify independent state. Add a strategy by source registration and tests alone.
- Exercise the selected presets, shared warning and formatting policies, automated tests and minimal CI independently of display availability.

**Current evidence** — the old factory always chooses Sph. The new interface exists only as a proposal.
