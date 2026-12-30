# M6 - Optional Panda viewer

## Why

Visualize the same solver state through Panda. Built-in scenes and run controls are approved. Other interaction scope remains subject to review.

## What Changes

- **Reference scenes and renderer independence**. The viewer will provide the dam-break and hydrostatic scenes using typed inputs.
- **Run controls and validated edits**. The viewer will provide start, pause, resume and explicit restart, and SHALL stage physical edits during work in flight.

## Capabilities

### New Capabilities

- `panda-viewer` - reference scenes and renderer independence, run controls and validated edits.

### Modified Capabilities

## Impact

Optional Panda application, explicit ImGui controls and shared GPU output.

[Design](design.md) - [Requirements](specs/panda-viewer/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
