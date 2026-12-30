# M2 - Bamboo package and adoption

## Why

Qualify the shared CMake package in Bamboo before adoption in Panda and Drip. The B01-B25 handoffs retain their individual approval states.

## What Changes

- **Explicit feature application**. Bamboo will be inert on load and validate explicit project and target selections before applying them.
- **Package qualification**. Bamboo will verify the public contracts in its standalone CTest suite and approved platform matrix.
- **Drip adoption**. Drip will use a verified immutable Bamboo revision after B25 and preserve supported native build and test paths.

## Capabilities

### New Capabilities

- `bamboo-adoption` - explicit feature application, package qualification, drip adoption.

### Modified Capabilities

## Impact

Standalone Bamboo package, Panda and Drip CMake consumers, and their CI and verification paths.

[Design](design.md) - [Requirements](specs/bamboo-adoption/spec.md) - [Tasks](tasks.md) - [Roadmap](../../../docs/development/PLAN.md)
