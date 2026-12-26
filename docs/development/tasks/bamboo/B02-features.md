# B02 Feature registration and selection

[Plan](../../PLAN.md) · [Task queue and handoff](../bamboo-implementation.md#handoff-to-luna) · [Feature contracts](../shared-cmake.md) · [Test design](../bamboo-tests.md)

**Specification approved for B02.1–B02.7. Planning only.** Start after B01 acceptance and implementation authorization. Read the [registration rules](../shared-cmake.md#internal-feature-registration), [API](../shared-cmake.md#approved-public-api) and [scope table](../shared-cmake.md#feature-reference). Implement the selection mechanism in Bamboo. Leave actual compiler options, tool discovery, checks and IDE grouping to their respective tasks. The package must remain inert when loaded.

## Responsibilities

- `cmake/Features.cmake` owns the internal registry, selection, central validation and private queries such as `_bamboo_has_feature()`. Follow the [helper placement rules](../shared-cmake.md#repository-layout). Define only `_BAMBOO_ALL_TARGETS` and `_BAMBOO_COMPILED_TARGETS` in B02. Each module declares its own features using private `TARGET_TYPES` metadata for target compatibility. Require a unique name, a supported scope and an existing `APPLY` command. Check that the optional `VALIDATE` command exists when supplied. Loading a package from a second consumer reuses definitions. A second declaration of the same name is a configuration error.
- `cmake/Targets.cmake` provides `bamboo_configure_project()` and `bamboo_configure_target()` alongside their registration, ownership and finalization helpers. Follow the [approved state storage, naming and access rules](../shared-cmake.md#internal-feature-registration) for global registry, project directory and target properties. Isolate selections, parameter values and registered targets by owning project, including same-named sibling projects in different directories. Preserve inheritance in subdirectories belonging to the same project.
- Support all four public scopes in the reference. A project-only feature is never a target override. A target-only feature can be added or excluded locally but cannot be inherited. A top-level feature rejects nested selection. A feature available at both scopes can be inherited or added locally.
- Validate names and scope in both lists before applying any feature for that call. Resolve defaults, additions and exclusions, then check target compatibility before required parameters and conflicts. Preserve the origin of each selection during deduplication. Run module validation for the effective selection without modifying the target. Only after all checks for this call pass, apply each effective feature once in registry order, regardless of consumer list order. Do not look up tools for excluded features. Reuse the normal project finalization mechanism once per participating project, including when its last target lives in a subdirectory.
- Use a fixture-only module to record applications and simulate required configuration, a conflict and a missing tool. Keep fixture registrations outside the shipped package. Exercise the public calls from a real test consumer. Never expose a public registration API or ship placeholder implementations for later rows.

**Approved · Idempotent feature addition.** Repeating a name in a project or target `FEATURES` list, or adding an applicable inherited feature locally, has the same effect as selecting it once. Deduplicate silently. Emit no duplicate diagnostics and omit redundant selections from `bamboo_print_config()`.

**Approved · Excluding an inactive feature.** Silently accept an exclusion of a known target-capable feature absent from both project defaults and local additions. Keep name and scope validation in force.

**Approved · Exclusion takes precedence.** After validating both lists, subtract exclusions from the union of inherited and locally added features. A valid name in both lists is silently excluded regardless of argument order.

**Approved · One registration per target.** Within a single CMake configure run, a second `bamboo_configure_target()` call for the same target is a fatal configuration error, even with identical arguments. Name the project and target, identify both call sites where available and advise combining the lists in one call.

**Approved · One configuration per project.** During a single CMake configure run, a second `bamboo_configure_project()` call in the same project is a fatal error even with identical arguments. Name the project, identify both call sites where available and advise combining the lists in one call. Each nested project has its own limit.

**Approved · Optional project configuration.** Without `bamboo_configure_project()`, project defaults are empty and targets may select features locally. Once the first target is registered in a project, even the first call to `bamboo_configure_project()` in that project must fail. Advise moving the call before target registration.

**Approved · Empty lists.** Accept omitted and empty feature lists silently, including lists emptied by preset expansion. Empty calls still count toward the project and target registration limits. Required arguments remain mandatory.

## B02 test coverage

Follow the [approved CMake test split](../bamboo-tests.md#what-a-test-proves).

- **Unit tests** in `tests/unit/features/`. For the rows below that need synthetic features or malformed registrations, include the production modules directly, register fixture commands via `_bamboo_register_feature()` and run the same registry checks used after production module loading. For selection tests call the real project and target functions in a minimal configure project. No modified package copy, production test switch or public registration API.
- **Integration tests** in `tests/integration/features/`. Reuse B01 package loading and nested consumers. Exercise project and target registration with empty lists, duplicate calls and an unknown name through public entry points only. Verify a fixture-only name remains unknown. Repeat the inheritance and isolation scenarios with real warnings in B05. Keep B01's CPM archive tests intact.

## Task boundaries

**All seven handoffs approved. Implementation and acceptance pending.** Each card follows the [common handoff](../bamboo-implementation.md#handoff-to-luna) and [test split](#b02-test-coverage). In addition to the listed production files, each task includes its test scripts, fixtures, explicit registrations in `tests/CMakeLists.txt` and affected Bamboo documentation. Use B01 tooling. No new dependencies. B02 in downstream prerequisites means all seven tasks accepted.

A, B, C and T stand for lowercase fixture names `a`, `b`, `c` and `t`. Each table gives the final expected behavior. Add executable assertions with the corresponding code. Extend earlier cases when later capabilities arrive. Never count an outstanding assertion as passed.

## B02.1 Registry and declarations

**Depends on B01.** Register metadata without activating features. Reject malformed declarations.

**Deliverable.** In `cmake/Features.cmake` and the root module list, provide the private registration function and ordered global registry. Validate declaration syntax, scope, command existence and target types. Store the original conflict names for B02.2, including repeats. Keep callbacks dormant. Document one valid declaration.

**Exit check.** Inspect the stored metadata in unit tests. Verify the optional validator may be absent, an undefined validator fails and overlapping type groups produce unique types. Run B01 package reuse tests. Leave consumer target selection to B02.5.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.registration-name` | Accept `a`, `check-cxx20` and `check-2`. In separate registrations reject an empty name, `Warnings`, `warnings_as_errors`, `cuda--memcheck`, `-format`, `format-`, `2check` and `café`. Require a name error at registration before selection. |
| `unit.features.registry` | Accept one declaration per scope (`BOTH`, `PROJECT`, `TARGET`, `TOP_LEVEL`) with distinct feature names. Reject a duplicate name, missing scope, unknown scope, multiple scope values and unknown apply command in independent configurations. Package reuse alone succeeds. |
| `unit.features.target-types-required` | For each of `BOTH` and `TARGET`, accept `TARGET_TYPES STATIC_LIBRARY`. In separate configurations omit the keyword, expand an empty list and append an unknown type to a valid list. Require a registration error naming the feature, scope, argument and specific reason before any selection. |
| `unit.features.target-types-forbidden` | For each of `PROJECT` and `TOP_LEVEL`, accept a declaration without `TARGET_TYPES`. Independently pass the keyword empty and with `STATIC_LIBRARY`. Both must fail at registration identifying the feature, scope and forbidden keyword. |

## B02.2 Conflict declarations

**Depends on B02.1.** Validate all conflict references and reciprocal entries after module loading.

**Deliverable.** In `cmake/Features.cmake` implement the registry consistency check and invoke it from the package entry point after all modules load. Accept forward references. Reject invalid pairs before any consumer selection. Document how to declare a symmetric pair.

**Exit check.** Run each malformed fixture in isolation and restore a valid pair in both registration orders. This task checks declarations. Whether two valid features are active together is checked in B02.5.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.conflict-unknown` | Load A with `CONFLICTS B` and no registered B. Require an unknown-name error for B in A's declaration before selection. Add a later module registering B with `CONFLICTS A` and verify registry validation succeeds. |
| `unit.features.conflict-self` | Load A with `CONFLICTS A` without selecting it. Require a self-reference error naming A. Omit the keyword and verify registry validation succeeds. |
| `unit.features.conflict-duplicate` | Load A with `CONFLICTS B C B` and reciprocal declarations from B and C. Require a duplicate B error in A's declaration before selection. Remove the second B and verify registry validation succeeds. |
| `unit.features.conflict-symmetry` | Load separate fixture modules declaring A and B in both orders without selecting either feature. Reciprocal declarations pass. Remove only B’s reference to A and require the registry check to fail in both orders after registration. Verify the diagnostic identifies A’s declaration and directs the author to add A to B’s `CONFLICTS`. Restore it and verify success. |

## B02.3 Project and target state

**Depends on B02.2.** Isolate project and target state across directories and configure runs.

**Deliverable.** In `cmake/Features.cmake` and `cmake/Targets.cmake` implement private state operations using the approved property scopes. Document which module owns each value. Use direct helper calls in minimal configure projects to exercise state before public registration exists.

**Exit check.** Distinguish an empty configured project from an unconfigured project and a target with no selections from an unregistered target. Verify isolation before adding the public calls in B02.4. No callbacks or deferred work in this task.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.project-state` | Write different fixture defaults and parameter values through private helpers in a parent and two same-named child projects. Read them from each project and its subdirectory. Verify isolation and no cache entries. |
| `unit.features.target-state` | Record distinct local additions and exclusions for two sibling targets. Read each from another directory of the same project. Verify an unregistered third target has no registration state. |

## B02.4 Public registration and ownership

**Depends on B02.3.** Validate public calls, registration limits and target ownership.

**Deliverable.** Load `cmake/Targets.cmake` from the package entry point. Implement both public calls, validate registration order and target eligibility, and record project and target inputs. Use B02.1 for name lookup. Document the optional project call and valid target ownership.

**Exit check.** Run the public package cases below without fixture registrations. Also exercise the first project call after target registration, duplicate calls with changed arguments and a missing target. Use empty lists for successful controls. In the alias, imported, ownership and duplicate cases check the registration outcome here. Add the application counts in B02.6. Do not ship dummy features.

| CTest case | Input and observable result |
| --- | --- |
| `integration.features.empty-lists` | Load Bamboo normally and register a project and local target with empty selections. Verify configuration succeeds without feature modules from the test suite. |
| `integration.features.duplicate-project` | Repeat an empty project call through the public package. Require the duplicate project diagnostic. |
| `integration.features.duplicate-target` | Repeat an empty target call through the public package. Require the duplicate target diagnostic. |
| `integration.features.unknown-name` | Request fixture-only `demo-check` from the unmodified package. Require an unknown-name error. Add the real warnings control and typo in B05. |
| `unit.features.duplicate-project` | Configure a parent and nested project once each and reconfigure the same tree successfully. Before registering targets, repeat the parent call with identical arguments in one case and different arguments in another. Make one repeat from a subdirectory without its own `project()`. Require failure at the second call naming the project and duplicate configuration. |
| `unit.features.duplicate-target` | Register a target once and reconfigure the same build tree successfully. In separate negative cases repeat the call within one run with identical and different arguments. Require failure at the second call naming the project, target and duplicate registration. Verify no second application. |
| `unit.features.alias` | Define `Drip::Core` as an alias of a local library `drip_core`. Request fixture feature A through the alias. Require a fatal alias diagnostic naming the project and both targets, with no application of A. In a fresh run change only the argument to `drip_core` and verify A applies once. |
| `unit.features.imported` | Declare `add_library(vendor INTERFACE IMPORTED)` directly without an alias or external package. In separate runs register it with no features and with interface-compatible fixture feature A. Both must fail at configuration naming the project, target and imported status. Observe no application of A. Remove only `IMPORTED` and verify both controls succeed, applying A once when selected. |
| `unit.features.unsupported-target` | Pass a local `add_custom_target()` to `bamboo_configure_target()` without features. Require a fatal diagnostic naming the target and `UTILITY`. Separately pass an `UNKNOWN IMPORTED` library and verify rejection under the imported-target rule. |
| `unit.features.ownership` | Register a target created in a subdirectory from the project root. Verify A applies once. Add a separate `project()` in that subdirectory before target creation and require the same call to fail. Test the reverse direction and same-named sibling projects separately. Use previously unregistered targets. Require an ownership diagnostic identifying both projects and the target, with no application of A. Move the call to the owner and verify success. |
| `unit.features.order` | Check missing target diagnostics. Verify target order does not change sibling outcomes. |

## B02.5 Effective feature selection

**Depends on B02.4.** Resolve scopes, inheritance, exclusions and type compatibility.

**Deliverable.** Resolve selection in `cmake/Features.cmake` and connect it to the public calls in `cmake/Targets.cmake`. Preserve origin through deduplication. Apply exclusions before type filtering, required configuration and unconditional conflict checks. Make the resulting selection available to private queries. Document inheritance with a local exclusion.

**Exit check.** In this task assert effective membership, order and diagnostics through the selection helpers. Run the selection portions of the cases below. B02.6 extends these same cases with the specified application and probe observations. Do not simulate successful application in the selector.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.inheritance` | Give the project defaults A, A and B. One target inherits A and B exactly once each. Another adds A, C and C and excludes B. Observe A and C exactly once there. Verify successful configuration without duplicate diagnostics. An unregistered target receives nothing. |
| `unit.features.optional-exclusion` | Keep B excluded on one target and register a sibling without overrides. Configure with defaults A, then A and B. Both runs succeed without exclusion diagnostics. Both targets receive A once. Only the sibling receives B, and only in the second run. No B tool probe occurs in the first run. |
| `unit.features.exclusion-precedence` | Pass `FEATURES A B EXCLUDE_FEATURES B` and repeat with the keyword groups reversed. Run both with and without B inherited. Each configuration succeeds silently, applies A once and neither probes nor applies B. Repeat with an unknown name in both lists and require a name error. |
| `unit.features.target-only-exclusion` | Use a target-only fixture T. Configure separate targets with `FEATURES T EXCLUDE_FEATURES T`, with only `EXCLUDE_FEATURES T` and with only `FEATURES T`. All succeed silently. Only the third target probes and applies T, once. |
| `unit.features.scopes` | Exercise both legal and illegal entry points for every scope. Include project-only exclusions, a target-only project default and a top-level feature in a child. |
| `unit.features.name-case` | Register a fixture named `demo-check` with scope `BOTH`. In separate configurations pass `DEMO-CHECK` and `Demo-Check` in project `FEATURES`, target `FEATURES` and target `EXCLUDE_FEATURES`. Require a fatal error quoting the input and suggesting `demo-check` before any application for that call. Repeat with exact spelling and verify normal selection or exclusion. |
| `unit.features.unknown-name` | Misspell a name in each list separately. Include a valid feature before the typo. No application of that valid feature may occur for the rejected call. Verify the diagnostic identifies the project, affected target, typo and valid choices. |
| `unit.features.conflicts` | Declare an unconditional fixture pair via reciprocal `CONFLICTS` entries without module validators. Select both on one target. Require a central error naming the target and both features before any application. Pass when an exclusion removes the inherited conflict or the two selections are on unrelated targets. |
| `unit.features.optional-project` | Omit project configuration. Register one target with A and a sibling without local choices. Only the first receives A. In a separate run, make the first project configuration call after registering a target. Require a fatal ordering diagnostic naming the project. Move the call before registration and verify both targets inherit the new default B. |
| `unit.features.empty-lists` | In separate runs configure the project with no arguments and with an empty `FEATURES`. Expect no defaults. With default A, register distinct targets with no lists, empty `FEATURES`, empty `EXCLUDE_FEATURES` and both empty. Each inherits A once without warnings. Include an empty variable expansion. Repeat empty project and target calls separately and require duplicate errors. Reject a missing target name and missing required feature parameters in separate controls. |
| `unit.features.supported-types` | Declare one fixture feature listing all six [supported types](../shared-cmake.md#internal-feature-registration). Select it on one local target of each type and observe one application per target. In separate declarations append `UTILITY` and `UNKNOWN_LIBRARY` respectively. Require registration failure naming the unsupported type. |
| `unit.features.target-types-duplicates` | Compare a fixture using `_BAMBOO_COMPILED_TARGETS` alone with the same declaration appending `STATIC_LIBRARY` twice. Both configure without duplicate diagnostics and apply once to a static library. Repeat with both approved groups combined and verify an interface library also succeeds. Append an unknown type to the overlapping lists and require a registration error naming that type. |
| `unit.features.target-types` | For each approved group, compare a fixture declared using the group with one declared using the corresponding explicit type names. Select each separately on all six supported types. Both variants of `_BAMBOO_ALL_TARGETS` apply once on each type. Both variants of `_BAMBOO_COMPILED_TARGETS` apply once on each compiled type and reject explicit selection on `INTERFACE_LIBRARY` before application. |
| `unit.features.type-compatibility` | Register fixture B with `SCOPE BOTH TARGET_TYPES STATIC_LIBRARY`. Inherit B on a static library and an executable. Only the library probes and applies B. Explicitly select B on the executable with and without inheritance in separate runs. Require a fatal type error in both. Exclude B alongside the explicit selection and verify success without a probe on the executable. Make B's tool unavailable with only the library inheriting B and require a missing-tool error. |
| `unit.features.interface` | Use fixture A compatible with local `INTERFACE` libraries and B restricted to compiled libraries. Inherit both on an interface library and a static sibling. Only A applies to the interface library, without warnings or B probes. Both apply to the sibling. With no defaults, request A and B locally on the interface library. Require a fatal incompatibility diagnostic before either applies. Exclude B in the same call and verify A applies once. |
| `unit.features.interface-precedence` | On a local `INTERFACE` library inherit compatible A and incompatible B. Explicitly add B. Require the same fatal incompatibility diagnostic as for a local-only request, before any application. Remove the local addition and verify only A applies. Restore the addition with `EXCLUDE_FEATURES B` and verify only A applies again. Run each variant in a fresh configuration. |

## B02.6 Validation and application

**Depends on B02.5.** Validate the complete selection before applying it in registry order.

**Deliverable.** In `cmake/Features.cmake` and `cmake/Targets.cmake` connect effective selections to the approved callback signatures and two phases. Document the validator contract and failure boundary. Use fixture callbacks to record arguments, validation, application and tool probes.

**Exit check.** Complete all callback assertions in B02.1–B02.5, including successful controls for rejection cases. Prove a validation failure leaves zero applications for the call. Check conditional conflicts and missing tools with fixtures only. Leave real tools and production features to later tasks.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.parameters` | Missing required configuration fails only when effective. Excluding the feature from the only registered target succeeds. Configuring a feature alone performs no lookup. A parent's parameters cannot satisfy a child. |
| `unit.features.optional-validator` | Register a static-library-only fixture without `VALIDATE`. Select it locally on a static library and observe one application. Select it explicitly on an executable in a separate run and require a central type error before application. In independent declarations omit `APPLY` or name an undefined `VALIDATE` command. Require registration failure identifying the feature and affected keyword even before selection. |
| `unit.features.callback-signatures` | Record command, argument count and values for both phases of all four scopes. Expect zero arguments for project and top-level callbacks. Set a BOTH default and verify neither callback runs for it until target registration. Inherit it on one target and exclude it on a sibling. Select a TARGET feature on the sibling. Require exactly one positional argument per target callback, equal to the corresponding target name. |
| `unit.features.validation-phases` | Register fixtures A, B and C with validators and apply commands that log distinct events. Select all three. Require all validation events before the first application, followed by applications A, B, C. In a fresh run make the last validator report a missing tool. Require the expected fatal diagnostic and zero applications for the call. Exclude that feature and verify the other two apply without probing the missing tool. |
| `unit.features.state-access` | Register A before B. In both callbacks for A, query B through the private feature helper. Inherit B on one target and exclude it on a sibling. Both callbacks must see B on the first target even before B applies, and neither may see it on the sibling. Reverse target registration order and repeat. |
| `unit.features.conditional-conflict` | Select a fixture pair without a `CONFLICTS` entry. Have a module validator reject the pair only in one fixture mode. Change only the mode between runs. Both features apply once in the allowed mode. The rejected mode names the target, pair and mode with no applications. Exclude one feature in that mode and verify the other applies. |
| `unit.features.application-order` | Register fixture features B, A, C in that order with scope `BOTH`. In separate runs select A B C locally, select C B A locally, then inherit C A and add B locally. Require the exact target application trace B, A, C each time. Exclude A in the last case and require B, C. |

## B02.7 Finalization and integration

**Depends on B02.6.** Finalize each participating project once and verify the assembled package.

**Deliverable.** In `cmake/Targets.cmake` schedule [automatic finalization](../shared-cmake.md#format-checks) once per participating project. Include registrations made in later sibling directories. Document the lifetime of project state. Leave actual check targets to B07.

**Exit check.** Observe finalization in unit fixtures, including when the first target is in a subdirectory. Reconfigure the same tree. Rerun B01 package cases and every B02 unit and integration case against the same revision. Confirm the unmodified package exposes no synthetic features. Record remaining production coverage for B05. Submit evidence for owner review.

| CTest case | Input and observable result |
| --- | --- |
| `unit.features.reconfigure` | In a disposable consumer, set default A at the project root and add B locally to a target in a subdirectory. Observe A and B once each. Edit only the copied consumer to use default C and no local additions. Reconfigure the same build tree twice. Require only C once on each new run, one project finalization per run and no stale registration errors. Verify the internal registry, project and target state never appear as cache entries. |
| `unit.features.isolation` | Reuse B01's nested fixture. Verify same-project subdirectories inherit, nested projects start independently and two sibling projects with the same name do not share defaults. Observe exactly one finalization per participating project. |

Run the cases independently and together on Windows/MSVC and Linux/GCC under WSL. Record expected and actual failure reasons. Update the public usage guide with one example combining inheritance and exclusion. Production features added later must reuse these contracts.
