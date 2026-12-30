# M6 - Optional Panda application

[Plan and approval](../../../docs/development/PLAN.md) - [GPU comparison](../compare-gpu-handoff/design.md)

Review the real-method M4 results and select stream ownership with the owner before integrating the viewer. Use the packed output established in M4. Review interaction scope and visual parity separately.

**Approved - built-in reference scenes.** Start with a scene selector for the [dam break](../implement-sph-methods/design.md#dam-break-reference-run) and [hydrostatic column](../implement-sph-methods/design.md#analytical-hydrostatic-reference). Construct the approved typed solver inputs from those presets. Let the viewer edit the fields it explicitly supports. Use the reference scene definitions for comparison with standalone runs and record any viewer-specific changes to their inputs. Revisit a scene file format when usage shows a need to save or exchange scenes.

- Base proposal covers scene selection, explicit configuration errors, method and boundary choice, domain, speed-colored particles, camera, input capture and statistics. Distinguish FPS, physical time, dt and solver timing.
- **Approved - run controls.** Provide start, pause, resume and explicit restart. Pausing stops new step submissions. Work already accepted completes under the existing solver contract, and the viewer can display that completed state. Restart creates a new run from the selected scene and validated settings. Verify pause and resume with work in flight and restart with changed scene settings.
- **Conditional additions.** Bring single-step controls, field inspection, additional shading modes or scene files to the owner when a concrete use case calls for them. Show what the current viewer cannot do and the smallest proposed addition. Any new displayed field needs a defined sample time. The built-in scenes and approved run controls can proceed independently.

## Parameter controls

Bind the selected ImGui controls directly to the typed configuration fields that the viewer supports. Store the editor's typed configuration alternatives in a viewer-local `std::variant` and dispatch with `std::visit`. Use the solver's documented constraints and update rules, and pass the typed configuration to the solver for validation. Reuse the M1.2 sphere shaders and repeat their overlap test. Verify that typing into a numeric control suppresses camera movement, that rejected values leave the run unchanged and that a change requiring reinitialization cannot silently reset the scene.

Separate display radius from physical spacing and smoothing length. Changing the first should affect rendering only. Changing spacing can change particle count and mass. Changing smoothing length can invalidate neighbor search data and timestep limits. A generic slider that writes directly to solver memory would bypass these dependencies.

For each exposed setting decide who owns it, its type, unit, valid values, default and when it may change. Distinguish immediate display changes, validated edits between step submissions and edits requiring reinitialization. Stage physical edits while a step submission is active. Apply validated edits before the next submission. A rejected edit must preserve the previous accepted value and explain the problem. Stage a method or boundary selection in the editor until the user explicitly creates a new solver instance. Keep ImGui and widget details out of the standalone solver.

**Acceptance** - load agreed reference scenes, reject unsupported combinations and compare sampled solver output to standalone runs at identical steps. Verify camera controls, overlapping spheres, UI capture, resize, minimize and close. Check unavailable CUDA and external sharing errors. The frame callback uses one adapter update and normal Panda rendering. Rebuild the library without the viewer. Record the viewer-enabled and standalone results separately.

**Current evidence** - no viewer prototype has been run.
