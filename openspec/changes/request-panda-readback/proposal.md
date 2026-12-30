# P1 - Panda GPU buffer readback handoff

## Why

Track generic asynchronous byte readback in Panda independently of Drip's compute backend selection.

## What Changes

- **Public asynchronous byte transfer**. The Panda handoff will specify asynchronous byte transfer into owning CPU storage, with explicit completion and source lifetime rules.

## Capabilities

### New Capabilities

- `panda-readback-handoff` - public asynchronous byte transfer.

### Modified Capabilities

## Impact

Panda public transfer interface and a future reviewed Drip dependency revision.

[Design](design.md) - [Requirements](specs/panda-readback-handoff/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
