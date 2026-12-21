# M6 · Optional Panda application

[Plan and approval](../PLAN.md) · [GPU comparison](handoff.md)

Review the real-method M4 results and select stream ownership and output layout with the owner before integrating the viewer. Agree on file compatibility, interaction scope and visual parity separately.

- Base proposal covers scene selection, explicit configuration errors, method and boundary choice, domain, speed-colored particles, camera, input capture and statistics. Distinguish FPS, physical time, dt and solver timing.
- Pause, reset, single step, field inspection and additional shading modes require a scope decision. Never imply that pressure or density fields are available at an unspecified time level.

## Generated parameter controls

Use the M3 metadata and update rules to generate ImGui controls for supported settings of the active method and boundary strategy. Reuse the M1.2 sphere shaders and repeat their overlap test. Verify that typing into a numeric control suppresses camera movement, that rejected values leave the run unchanged and that a change requiring reinitialization cannot silently reset the scene.

Separate display radius from physical spacing and smoothing length. Changing the first should affect rendering only. Changing spacing can change particle count and mass. Changing smoothing length can invalidate neighbor search data and timestep limits. A generic slider that writes directly to solver memory would bypass these dependencies.

For each exposed setting decide who owns it, its type, unit, valid values, default and when it may change. Distinguish immediate display changes, validated edits between physical steps and edits requiring reinitialization. A rejected edit must preserve the previous accepted value and explain the problem. Keep ImGui and widget details out of the standalone solver.

**Acceptance** — load agreed reference scenes, reject unsupported combinations and compare sampled solver output to standalone runs at identical steps. Verify camera controls, overlapping spheres, UI capture, resize, minimize and close. Check unavailable CUDA and external sharing errors. The frame callback uses one adapter update and normal Panda rendering. Rebuild the library without the viewer. Record the viewer-enabled and standalone results separately.

**Current evidence** — existing controls and shading are inventoried in the [audit](../audit.md). No viewer prototype has been run.
