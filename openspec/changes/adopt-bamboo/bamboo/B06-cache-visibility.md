# B06 Cache visibility

[Plan](../../../../docs/development/PLAN.md) - [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) - [Cache visibility contract](../design.md#cache-visibility) - [Test design](../bamboo-tests.md)

**Specification approved.** Execution depends on B02 acceptance and implementation authorization.

## Agreed scope

Implement the top-level-only `hide-dependency-options` feature during CMake configuration. When enabled in the top-level project, apply the approved prefix policy at project finalization. Keep existing advanced entries advanced. Preserve all cache keys and values, including overrides from presets and the command line.

A nested consumer keeps responsibility for its own cache options. For M2.2, Panda should mark its explicitly named options advanced after declaring them when `PROJECT_IS_TOP_LEVEL` is false. Use the existing B02 scope checks to reject Bamboo filter selection by a nested project or target.

## Handoff to Luna

After B02 acceptance, register `hide-dependency-options` with `TOP_LEVEL` scope and no parameters. Connect it to B02 project finalization so entries declared later in the top-level project or its dependencies are included. Put cache filtering in its own CMake module and use native CMake cache properties. Apply the literal uppercased project prefix plus underscore to BOOL, STRING, PATH and FILEPATH entries. Do not clear any existing `ADVANCED` property, write cache values or create build targets. When disabled, leave existing visibility unchanged.

Keep fixtures in the standalone Bamboo test suite and document that turning the feature off stops future filtering. Document `mark_as_advanced(CLEAR ...)` for manually restoring an entry while filtering is off.

## Acceptance cases

| Case | Expected result |
| --- | --- |
| Prefix and entry types | In `project(Drip)`, preserve visible `DRIP_APP` and keep explicitly advanced `DRIP_INTERNAL` advanced. Hide `DRIPPER_APP`, dependency entries declared before and after registration, and standard CMake cache entries of the four covered types. Compare basic and advanced listings. |
| No activation | In a fresh build tree with the feature disabled, preserve the consumer's original visibility. |
| Toggle and reconfigure | Enable the feature, then disable it in the same build tree and add a new unprefixed cache option. Previously hidden entries remain advanced and the new entry stays visible. Clear one old entry explicitly and verify it becomes visible. Re-enable filtering and verify both eligible entries become advanced. |
| Values and overrides | Override a hidden option with a preset and separately with `-D`. Check the value after each configure, including reconfiguration. Confirm the filter only changes the `ADVANCED` property of eligible entries. |
| Scope validation | Reject a nested project selecting the filter, and reject it in both target lists, with the expected B02 scope diagnostic. |

Use `cmake -N -L` and `cmake -N -LA` for listing evidence, and compare the affected cache entries across runs. Keep Panda testing under a non-Bamboo parent and the actual Drip integration in M2.2 and M2.3.
