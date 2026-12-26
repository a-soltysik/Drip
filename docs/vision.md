# Drip vision

Drip is an SPH solver that lets a user run the same physical problem with different numerical methods and boundary treatments. An optional application uses Panda to visualize the simulation. The solver is the primary product.

## What success looks like

- **For a user**, select a compiled method and compatible boundary strategy at startup. Run a scene without a display. Obtain the resolved settings, elapsed simulated time, step count and enough diagnostics to explain failure or compare runs.
- **For a method author**, implement and register a strategy, supply its settings, fixtures and tests, then rebuild. Use the existing solver contract and time loop. The viewer can add controls for the strategy's settings when it chooses to expose them.
- **For a viewer user**, inspect the same solver state through Panda. Camera movement, refresh rate and skipping a draw must preserve numerical results within tolerance for the same initial conditions, controls and sequence of physical timesteps.

## Scope agreed with the owner

One shared time loop. Runtime choice of method and boundary treatment. New implementations are compiled and registered in the project. The viewer is optional. No dynamic plugin loader is required for this model.

WCSPH and PCISPH are the first two methods for testing the design. DFSPH is required later. CUDA is the initial computation backend. [M1.4](development/tasks/opencl.md) evaluates OpenCL for cross-vendor portability, learning a second programming model and comparing implementations on the same GPU. Production adoption depends on the results.

The solver must work without rendering. It may use Panda for computation. A headless caller must be able to advance the simulation and consume its results without creating a window, drawing a frame or owning a Panda viewer. The output contract must allow another renderer to consume the same simulation.

## Proposed acceptance principles

Demonstrate extensibility by adding a method after the initial contract is written. Demonstrate independence by building and exercising the solver without the viewer. Demonstrate scientific usefulness with independent numerical references and comparisons at equal simulated times. Use the old application as evidence of behavior, including its defects.

Real-time performance is a measurement goal for selected scenes. A required frame rate, exact legacy visual parity, hot switching during a run and a general-purpose simulation editor are outside the confirmed scope.

Read the [architecture proposal](architecture.md), [audit](development/audit.md) and [development queue](development/PLAN.md).
