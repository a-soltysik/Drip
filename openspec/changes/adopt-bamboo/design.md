# M2 - Bamboo, shared CMake package

[Plan and approval](../../../docs/development/PLAN.md) - [External consumer](../probe-panda-consumer/design.md)

The owner selected `Bamboo` as the repository name and `bamboo_` as the public CMake function prefix. Panda and Drip fetch Bamboo through CPM. Bamboo has no dependency on either project. Each project owns its own releases and CI. Review the initial immutable revision before adoption. Use a single compatible CPM package name and pin throughout a build because first resolution can mask a later request.

## Repository layout

**Approved layout and registration variant B.** Keep one CPM entry point and group related behavior in small modules. Paths below describe the future Bamboo repository. Do not create the package in Drip.

| Path | Responsibility |
| --- | --- |
| `CMakeLists.txt` | Load an explicit list of modules in a stable order. Support consumption before the caller's `project()` without enabling languages, finding tools or registering tests. |
| `cmake/Setup.cmake` | Define `bamboo_setup()` and its environment helpers. |
| `cmake/Features.cmake` | Provide the private registration function. Resolve registered names and scopes, project defaults, target exclusions and cross-feature conflicts. Keep tool-specific validation in the corresponding modules. |
| `cmake/Targets.cmake` | Define project and target entry points and schedule project finalization once. |
| `cmake/*.cmake` | Group related responsibilities by topic, e.g. `Warnings.cmake`, `Sanitizers.cmake`, `StaticAnalysis.cmake` and `Checks.cmake`. Keep feature configuration and application together. List modules explicitly at the entry point. |
| `scripts/` and `templates/` | Store build-time scripts and input templates. Resolve them relative to the defining Bamboo module even when called from a nested consumer. |
| `tests/` | Follow the [approved standalone CTest design](bamboo-tests.md). |
| `tests/CMakePresets.json` | Keep all [shared presets](bamboo/B03-ci.md#shared-local-and-ci-presets) beside the standalone suite. No root preset file. |
| `.github/workflows/` | Define CI orchestration and run the same preset commands as developers from `tests/`. |
| `.github/actions/setup/action.yml` | Prepare the requested CI environment using the [B03 composite action](bamboo/B03-ci.md#workflow-layout). |
| `LICENSE` | MIT without a separate Bamboo copyright line. Follow [B01](bamboo/B01-package.md). This decision applies only to Bamboo. |
| `README.md` and `docs/` | Provide a minimal working CPM example and the feature reference with scope, parameters, defaults and conflicts. |

**Approved helper placement.** Keep private helpers in the module responsible for the operation. `Features.cmake` owns registration, selection and effective feature queries. `Targets.cmake` owns project and target registration, ownership checks and finalization. Feature-specific helpers stay with their feature. Avoid a general `Helpers.cmake` or a separate internal hierarchy. Extract a focused module only when doing so improves readability.

Expose only documented `bamboo_*` commands. Prefix internal helpers with `_bamboo_`. Consumers need no module paths or individual includes. Keep package definitions reusable across sibling consumers while isolating their project settings.

### Internal feature registration

Each explicitly included module declares its own features after defining the corresponding private functions.

**Approved feature names.** At registration require `NAME` to match `^[a-z][a-z0-9]*(-[a-z0-9]+)*$`. Start with a lowercase ASCII letter. Use lowercase ASCII letters and digits, separating nonempty parts with single hyphens. Reject invalid names with `FATAL_ERROR` before storing them. Identify the invalid value and show a valid example. Never normalize the input.

**Approved target type metadata.** Use `TARGET_TYPES` in private registrations to describe compatible CMake target types. Define common lists once in `cmake/Features.cmake`. Modules may expand a shared list or supply individual CMake type names. For example, a warnings module can use the following declaration.

```cmake
_bamboo_register_feature(
    NAME warnings
    SCOPE BOTH
    TARGET_TYPES ${_BAMBOO_COMPILED_TARGETS}
    APPLY _bamboo_apply_warnings
)
```

**Approved target types.** Both private `TARGET_TYPES` declarations and public `bamboo_configure_target()` calls support exactly `EXECUTABLE`, `STATIC_LIBRARY`, `SHARED_LIBRARY`, `MODULE_LIBRARY`, `OBJECT_LIBRARY` and `INTERFACE_LIBRARY`. Reject all other types, including `UTILITY` and `UNKNOWN_LIBRARY`. An unsupported target fails configuration even with no features. The alias, import and project ownership rules still apply. Individual features may support a subset of these six types.

**Approved private groups.** Start with exactly two lists in `cmake/Features.cmake`. `_BAMBOO_ALL_TARGETS` contains all six supported types. `_BAMBOO_COMPILED_TARGETS` contains the same types except `INTERFACE_LIBRARY`. List other combinations explicitly in the relevant module. Extract another shared group only when actual feature registrations repeat the same combination.

**Approved registration validation.** For `BOTH` and `TARGET`, require `TARGET_TYPES` with at least one type after list expansion. Reject any unsupported type, even alongside valid types. For `PROJECT` and `TOP_LEVEL`, reject the keyword even when its list is empty. Fail during registration with `FATAL_ERROR` identifying the feature, scope, `TARGET_TYPES`, offending value when present and required correction. Validate even if the consumer never selects the feature.

After list expansion, silently deduplicate supported names within `TARGET_TYPES`, including overlaps between groups and explicit entries. Store each type once in the registry. After exclusions, validate all selected features centrally against the actual target type before invoking any apply command for that target. Preserve the distinction between local and inherited selections. Keep the lists private and avoid duplicating type checks in apply commands.

**Approved private scope names.** Require exactly one `SCOPE` value per declaration. Use `BOTH`, `PROJECT`, `TARGET` or `TOP_LEVEL` for the corresponding [public scope](#feature-reference). Only `BOTH` allows inheritance. `TARGET` permits explicit target selection and exclusion only.

**Approved registration commands.** Every declaration requires `APPLY`. Omit `VALIDATE` when central checks suffice. At registration, require each supplied command to exist. A missing `APPLY` or an undefined command causes `FATAL_ERROR` identifying the feature, keyword and offending name when present. Omitting `VALIDATE` skips only the module-specific check. Central validation always runs.

**Approved state storage.** Use native CMake properties for Bamboo's internal state. Rebuild that state on every configure run. Keep it out of `CMakeCache.txt`. Consumer-owned cache options remain under consumer control.

| Property scope | State | Access rule |
| --- | --- | --- |
| `GLOBAL` | Ordered feature registry and declaration metadata | Share definitions across all consumers in the build. |
| `DIRECTORY` | Project defaults, configured parameters, registered target list and finalization status | Read and write the owning project's root directory even when called from a subdirectory. Keep nested and same-named sibling projects independent. |
| `TARGET` | Registration status, local selections, exclusions and effective features | Address the registered target directly, including across directories of the same project. |

**Approved private property names.** Use the scope prefix followed by an uppercase, underscore-separated description of the stored value. For directory properties, the prefix identifies the owning project. This convention covers Bamboo properties only. Shared list variables and consumer options retain their existing names.

| Property scope | Prefix | Examples |
| --- | --- | --- |
| `GLOBAL` | `_BAMBOO_GLOBAL_` | `_BAMBOO_GLOBAL_REGISTERED_FEATURES` |
| `DIRECTORY` | `_BAMBOO_PROJECT_` | `_BAMBOO_PROJECT_DEFAULT_FEATURES`, `_BAMBOO_PROJECT_REGISTERED_TARGETS` |
| `TARGET` | `_BAMBOO_TARGET_` | `_BAMBOO_TARGET_LOCAL_FEATURES`, `_BAMBOO_TARGET_EXCLUDED_FEATURES`, `_BAMBOO_TARGET_EFFECTIVE_FEATURES` |

**Approved private state access.** Only the module owning a Bamboo property reads or writes it directly. Other modules use private functions that express the operation they need, for example `_bamboo_has_feature(${target} asan enabled)`. Add helpers when a caller needs them. Avoid generic property wrappers and automatic getter/setter pairs. During `VALIDATE` and `APPLY`, feature queries must see the same effective selection for the current target, including features whose apply commands have yet to run. Excluded and incompatible inherited features are absent.

**Approved callback signatures.** Use positional arguments for both commands. Private Bamboo helpers provide the effective feature selection, project-local configuration and target ownership. Keep these details out of the argument list.

| Scope | Optional `VALIDATE` | Required `APPLY` | Invocation |
| --- | --- | --- | --- |
| `BOTH` | `(target)` | `(target)` | Pass the registered target name for each effective selection. Setting a project default alone invokes neither command. |
| `TARGET` | `(target)` | `(target)` | Pass the explicitly selected target name. |
| `PROJECT` | `()` | `()` | Call without arguments in the owning project. |
| `TOP_LEVEL` | `()` | `()` | Call without arguments in the root project. |

**Approved conflict checks.** Use optional `CONFLICTS` in private registrations to list feature names that are unconditionally incompatible with the declaring feature. Check these pairs centrally against the effective selection after exclusions and target type filtering. Use the module's `VALIDATE` command for conflicts conditional on platform, compiler, configuration or parameters. For example, the ASan/TSan pair is unconditional, while the MSVC ASan check for active `/RTC` flags depends on the compiler settings. Report the conflicting features or setting and a corrective action before applying any feature for that call. Keep the separate [sanitizer link checks](#sanitizers) for requirements propagated through libraries.

**Approved conflict declarations.** Reject unknown feature names, self-references and repeated names within a private `CONFLICTS` list with `FATAL_ERROR` during package loading, even for unselected features. Resolve references against the complete registry so later modules may supply valid names. Identify the declaring feature, `CONFLICTS`, offending name, reason and correction. Preserve duplicates for validation. Public feature selection still deduplicates silently.

**Approved conflict symmetry.** Declare every unconditional pair explicitly in both registrations. If A lists B in `CONFLICTS`, B must list A. Validate symmetry after all feature modules have registered, before consumer selection, even if neither feature is used. Allow either registration order. On a missing reverse declaration, stop with `FATAL_ERROR` naming both features, the existing declaration and the exact addition needed in the other registration. Never synthesize the reverse entry.

**Approved two-phase execution.** For each configuration call, resolve the effective selection first. Complete central checks and all applicable module checks before calling any `APPLY` command for that selection. A module may use its private `VALIDATE` command to check prerequisites such as tool availability without modifying the consumer target. Skip excluded and inapplicable inherited features in both phases. A validation failure stops configuration before any feature from that call is applied. This guarantee is local to the call. Bamboo does not roll back earlier calls or changes made during a failing application phase.

**Approved application order.** After validation and selection, apply the effective features for each project or target in the order their modules registered them. Preserve declaration order within each module. Reordering consumer lists or moving a selection between project defaults and local additions must leave the application sequence unchanged for the same effective target selection. Design features to work independently of application order wherever possible.

Keep a single source of supported names for lookup and diagnostics. Registration records metadata only. Never discover tools, mutate consumer targets or activate features while registering. Reject duplicate declarations, unknown scopes and missing implementation commands. Reusing the package from a second consumer must not register the same modules twice. Do not expose registration to consumers or add plugin discovery. Keep public parameter configuration in dedicated functions.

**Acceptance.** Test a valid registration, malformed registrations and two sibling consumers using different defaults. Verify a disabled feature makes no tool lookup, an unknown name reports the registered choices and an inherited feature selected locally is applied once.

### Continuous integration

**Approved.** Run one GitHub Actions workflow, `.github/workflows/tests.yml`, on pull requests, pushes to `master` and manual dispatch. Run all six matrix entries on every trigger without path filters. Allow parallel execution and set `fail-fast: false`. Cancel superseded runs for the same pull request or branch. Keep independent branches, PRs and manual runs isolated.

| Environment | CMake and CTest | Coverage |
| --- | --- | --- |
| `windows-2025` / MSVC | Latest stable | Basic suite, ASan and plain-shell MSVC setup |
| `ubuntu-26.04` / GCC | Latest stable | Basic suite and supported sanitizer cases |
| `ubuntu-26.04` / Clang | Latest stable | Basic suite, LLVM compatibility and supported sanitizer cases |
| `windows-2025` / MSVC + NVCC | Latest stable | CUDA compiler flags, mixed builds, IPO and device linking |
| `ubuntu-26.04` / GCC + NVCC | Latest stable | Equivalent CUDA compile and link checks on Linux |
| `ubuntu-26.04` / GCC compatibility | 3.31.x | Same `linux-gcc` preset and cases as latest stable, with version-specific expectations |

Use [CUDA Toolkit 13.5.1](bamboo/B03-ci.md#tool-versions) in both NVCC jobs. Keep environment provisioning and preset invocation in the workflow. Keep test selection and assertions in CMake, CTest and consumer fixtures. CPU jobs must work without installing CUDA. Neither NVCC job requires a physical GPU. Use a separate local preset for [Compute Sanitizer](#nvidia-compute-sanitizer) and record actual device results before accepting GPU diagnostics.

**Acceptance.** Verify six nonempty test selections and record each job's duration. A failed job must leave the others running. Confirm a superseded run is cancelled without affecting another PR. Show that a green compile-only job cannot stand in for physical GPU evidence. Revisit job filtering only after measuring the full matrix.

## Approved public API

Use `bamboo_configure_project([FEATURES ...])` for project settings and `bamboo_configure_target(<target> [FOLDER <relative-path>] [FEATURES ...] [EXCLUDE_FEATURES ...])` on an existing target. Consumers may assemble and reuse ordinary CMake lists. Each project declares its own options, defaults, presets and mandatory checks. Bamboo receives the resolved list. It must not declare consumer policy switches or inspect `PANDA_*` or `DRIP_*` variables.

- Loading Bamboo does not change flags or discover tools. An unselected feature causes no tool lookup.
- **Approved failure policy for all Bamboo features.** For any detected invalid request, stop configuration with `message(FATAL_ERROR ...)`. Identify the owning project, affected target where applicable, the requested feature, the conflict or missing prerequisite and a corrective action for the consumer. Never repair a conflict by rewriting consumer settings, overriding flags, dropping a feature or switching implementations. Keep the existing raw compiler option contract. Bamboo validates its API and known feature constraints. The compiler diagnoses arbitrary user flags.
- Match feature names case-sensitively in project and target `FEATURES` and target `EXCLUDE_FEATURES`. Require the exact registered spelling. For a case-only mismatch, suggest the registered spelling in the fatal diagnostic without correcting the input. For example, reject `WARNINGS` and suggest `warnings`.
- Validate the requested names before applying features. An unknown name fails configuration with the target, offending name and supported names. A selected feature whose required tool is missing fails configuration with an actionable diagnostic.
- Test a misspelled name, an unavailable requested tool and the same missing tool with its feature disabled. Check independent consumer choices in one build.

### Feature configuration

**Approved API.** Give each parameterized feature its own `bamboo_configure_<feature>()` function, replacing hyphens with underscores. Consumers keep these calls in `cmake/Bamboo.cmake`, included after loading Bamboo and before registering targets. Keep options and feature list construction in `cmake/Options.cmake`. Configuration supplies project-local parameters. Only selection through `FEATURES` activates a feature. Do not introduce a generic public configuration dispatcher.

**Approved documentation and validation convention.** List the configuration requirement separately from the required arguments of a function. Give every feature one row in the public reference with scope, configuration requirement, function, mandatory arguments, optional arguments and defaults.

| Requirement | Behavior | Example |
| --- | --- | --- |
| None | No configuration function. Select by name alone. | `warnings` |
| Optional | Selection works with documented defaults. A dedicated function can override them. | A formatter executable override, if introduced |
| Required | Selection requires prior configuration in the owning project. | `build-info`, `git-info` |

Show mandatory arguments without brackets and optional ones in square brackets in documentation. Validate supplied calls immediately for missing, empty or unknown arguments. Check required configuration when a feature becomes effective after inheritance and exclusions. Fail during CMake configuration with the project, feature, affected target where applicable, missing function or argument and a valid example. A valid configuration alone must not trigger tool discovery, Git queries or generated files. Test these cases and verify that a parent cannot satisfy a nested project's required configuration.

### Project and target scope

The owner approved separate `bamboo_configure_project()` and `bamboo_configure_target()` entry points and a project-wide check target. Keep the IDE target count minimal.

**Approved inheritance.** Use the optional `bamboo_configure_project()` to select project-wide features or set defaults for registered targets. Omitting it leaves defaults empty and allows local target selections. Calling it after the first `bamboo_configure_target()` in the same project is a fatal configuration error. Only targets explicitly registered with Bamboo in that project inherit target-capable features. The short form inherits all applicable defaults. Never enroll dependencies or nested projects implicitly. During each CMake configure run, call `bamboo_configure_project()` at most once per project and `bamboo_configure_target()` at most once per target. Each nested project may configure its own defaults independently. A repeated call fails configuration even with identical arguments. Report both call sites where available and suggest combining the lists in a single call.

**Approved alias handling.** If `bamboo_configure_target()` receives an `ALIAS`, stop configuration with `FATAL_ERROR` before registration or feature application. Name the project, alias and underlying target. Direct the caller to use the underlying name. Never redirect the call automatically.

**Approved imported targets.** Reject every `IMPORTED` target passed to `bamboo_configure_target()`, even with an empty feature list. Stop with `FATAL_ERROR` before registration or feature application. Name the project and imported target and advise configuring a locally defined target instead.

**Approved target ownership.** Only the project that created a target may call `bamboo_configure_target()` on it. Allow calls across directories of that project. A nested project owns its own targets even if its name matches the parent's. Before registration or feature application, reject cross-project calls with `FATAL_ERROR`. Identify the target, caller and owner, distinguish same-named projects by directory and direct the caller to move the call into the owning project.

**Approved empty lists.** Accept `bamboo_configure_project()` and `bamboo_configure_project(FEATURES)` as equivalent configurations with no defaults. On a target, omitted or empty `FEATURES` and `EXCLUDE_FEATURES` leave inheritance unchanged. Emit no warnings. Each call still counts toward its registration limit. The target name and required arguments of dedicated feature configuration functions remain mandatory.

**Approved target selection.** Validate names and scopes in both lists, even when a name appears in both. For each registered target, combine inherited defaults with local `FEATURES`, silently deduplicate and then subtract `EXCLUDE_FEATURES`. Exclusions win regardless of argument order and affect only that target. Excluding a known target-capable feature absent from the combined selection silently has no effect. Apply each effective feature once.

**Approved target type compatibility.** Apply the same rule to all six supported target types. After exclusions, compare the target type with each remaining feature's `TARGET_TYPES`. On a mismatch, silently skip an inherited-only feature without parameter checks, tool probes or application on that target. Reject an explicit local selection, even if also inherited, with `FATAL_ERROR` identifying the project, target, type, feature and remedy. For applicable features, missing tools, unsupported compilers and feature conflicts remain errors.

Document supported types for each target-capable feature as it is specified. For `INTERFACE` libraries, never convert private compiler flags into usage requirements. Compatible features such as `format-check` and `verify-public-headers` remain available.

```cmake
bamboo_configure_project(FEATURES warnings warnings-as-errors format-check text-check hide-dependency-options)

# In target directories, after creating the corresponding targets
bamboo_configure_target(drip_core)
bamboo_configure_target(drip_tests EXCLUDE_FEATURES warnings-as-errors)
bamboo_configure_target(drip_vendor EXCLUDE_FEATURES format-check)
```

### Feature reference

**Scope.** Target `FEATURES` and `EXCLUDE_FEATURES` accept exactly the same scopes. Rows marked for review cover only the confirmed use. Do not infer extra scopes. Configuration calls never select features. No configuration means no dedicated configuration function.

| Scope | Project FEATURES | Target FEATURES | Target EXCLUDE_FEATURES |
| --- | --- | --- | --- |
| Both | Default | Add | Exclude |
| Project | Yes | Reject | Reject |
| Target | Reject | Add | Exclude |
| Top level | Root project only | Reject | Reject |

| Feature | Scope | Configuration | Behavior or constraint |
| --- | --- | --- | --- |
| `warnings` | Both | None | Strict private compiler diagnostics |
| `warnings-as-errors` | Both | None | Independent escalation |
| `format-check` | Both | None | Contribute owned files to the project check |
| `text-check` | Project | None | Check project-owned text once |
| `hide-dependency-options` | Top level | None | Filter the top-level project's basic cache view |
| `compile-commands` | Project | None | Only the top level publishes to the source root |
| `stl-hardening` | Project | None | Uniform STL checks across registered C++ targets |
| `clang-tidy` | Both | Optional `bamboo_configure_static_analysis(MODE ...)` | C++ defaults to integrated |
| `cppcheck` | Both | Optional `bamboo_configure_static_analysis(MODE ...)` | Same C++ mode as clang-tidy |
| `cuda-clang-tidy` | Both | None | Standalone Clang CUDA host and device passes |
| `asan` | Both | None | AddressSanitizer |
| `ubsan` | Both | None | UndefinedBehaviorSanitizer |
| `tsan` | Both | None | ThreadSanitizer |
| `msan` | Both | None | Consumer provides instrumented dependencies |
| `lsan` | Both | None | LeakSanitizer |
| `cuda-memcheck` | Target | None | One CTest entry per executable |
| `cuda-racecheck` | Target | None | One CTest entry per executable |
| `cuda-initcheck` | Target | None | One CTest entry per executable |
| `cuda-synccheck` | Target | None | One CTest entry per executable |
| `cuda-separable-compilation` | Both | None | CUDA compilation only |
| `cuda-resolve-device-symbols` | Target | None | Requires device linking support |
| `ipo` | Both | None | Native IPO without implicit separable compilation |
| `unity-build` | Both | None | No batch size parameter |
| `pch` | Both | Required `bamboo_configure_pch(HEADERS ...)` | One project list, private per-target C++ artifacts |
| `verify-public-headers` | Both | None | Includes header-only libraries with header sets |
| `ccache` | Both | None | Preserve consumer launchers on exclusion and avoid duplicate cache invocations |
| `build-profiling` | Top level | None | Requires CMake 4.3 or later |
| `build-info` | Both | Required `bamboo_configure_build_info(NAMESPACE ... OUTPUT ...)` | Producer and configuration data without Git |
| `git-info` | Both | Required `bamboo_configure_git_info(NAMESPACE ... OUTPUT ...)` | Valid project worktree required |

Follow the [sanitizer matrix](#sanitizers) and [Unity conflicts](#unity-builds-and-precompiled-headers) after inheritance. Exclusions cannot remove runtime requirements inherited through linked libraries. The table documents the public contract and must never become a second runtime registry.

**Separate calls.** Keep `bamboo_setup()`, `bamboo_compile_options()`, `bamboo_configure_header()`, `bamboo_embed_resources()` and `bamboo_print_config()` outside feature lists. `FOLDER` is a target argument. The [M2.1 task queue](bamboo-implementation.md) tracks delivery and unresolved decisions.

**Acceptance.** Use two registered siblings, an unregistered target and a nested consumer. Verify inheritance, a target-local addition, an exclusion and no leakage. Excluding escalation must leave warnings enabled. Reject misspellings in both lists and target use of a project-only feature during configuration. Report the offending name and valid scope.

### Cache visibility

**Approved ownership split.** The top-level project may opt into Bamboo's cache filter. Each nested project owns the visibility of its own options. In M2.2, Panda should use `if(NOT PROJECT_IS_TOP_LEVEL)` and `mark_as_advanced()` with the names of its own options after declaring them. This works under parents that do not load Bamboo. Preserve explicitly advanced entries when Panda is standalone. Cache visibility is configure-time behavior and creates no build target.

**Approved top-level policy.** When filtering is enabled, only non-advanced options starting with the uppercased top-level `PROJECT_NAME` followed by a literal underscore remain in the basic view. At finalization mark all other BOOL, STRING, PATH and FILEPATH cache entries advanced, including third-party options, `CMAKE_BUILD_TYPE`, `CMAKE_INSTALL_PREFIX` and `BUILD_SHARED_LIBS`. Preserve existing advanced settings even inside the prefix. Never remove cache keys, change values or prevent preset and command-line overrides. Only the top-level project may filter the entire cache. This policy has no per-target scope.

**Approved disable behavior.** With the feature off, leave cache visibility as it stands. Existing `ADVANCED` properties persist across reconfiguration. A consumer may restore individual entries with `mark_as_advanced(CLEAR ...)`.

**Acceptance.** For `project(Drip)`, verify that `DRIP_APP` remains visible while `DRIPPER_APP`, explicitly advanced `DRIP_INTERNAL`, `PANDA_*` and standard CMake entries stay hidden. Check both basic and advanced listings after reconfiguration. In the temporary M1 consumer, `project(DripPandaProbe)` yields `DRIPPANDAPROBE_`. Its `DRIP_PROBE_CUDA` option therefore moves to Advanced when the filter is enabled in M2.3. Verify that its preset still works. Do not add a special case for this temporary project.

**Evidence.** The local Panda quality cache had 92 ordinary visible BOOL entries, including 28 PANDA_ and 22 ASSIMP_ entries. A temporary CMake 4.4.2 / Ninja project with a nested consumer and a simulated dependency verified normal and advanced listings with `cmake -N -L` and `cmake -N -LA`. Previously advanced parent entries stayed hidden. Overrides of hidden options persisted across reconfiguration. Test the actual consumer combination and a non-Bamboo parent before adoption.

### Consumer option mapping

Keep the option declarations and mapping to feature names together in the consumer's `cmake/Options.cmake`. Assemble an ordinary project-prefixed list once after resolving defaults and preset overrides. Pass it to the project entry point. A mandatory feature needs no option. Reuse Panda's existing option names.

```cmake
option(DRIP_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(DRIP_ENABLE_CLANG_FORMAT "Check formatting during builds" OFF)

set(DRIP_COMMON_FEATURES warnings)
if(DRIP_WARNINGS_AS_ERRORS)
    list(APPEND DRIP_COMMON_FEATURES warnings-as-errors)
endif()
if(DRIP_ENABLE_CLANG_FORMAT)
    list(APPEND DRIP_COMMON_FEATURES format-check)
endif()
```

Use `bamboo_configure_project(FEATURES ${DRIP_COMMON_FEATURES})` in the consumer's `cmake/Bamboo.cmake` and `bamboo_configure_target(drip_solver)` in the target directory. The defaults above illustrate the mapping. Each project chooses its own defaults.

**Owner decision.** Use native `option()`, `if()` and `list(APPEND ...)` in the consumer. This works even before Bamboo loads, as required by Panda's early options. Do not introduce a Bamboo option declaration helper.

### Custom compiler options

The owner approved a separate `bamboo_compile_options()` function for project-supplied flags. Keep raw flags out of `FEATURES`. Bamboo owns the behavior of named features and the correct routing of custom options to the selected compiler and language. The consumer owns the meaning, compatibility, conflicts and numerical effects of its own flags.

**Approved language scope.** B05 covers C++ and CUDA. The direct selectors `MSVC`, `GCC` and `CLANG` apply only to C++ compilation. Apply the `NVCC` and `NVCC_HOST_*` selectors only to CUDA compilation with NVCC. Neither the custom options nor the warning features apply flags to C sources. Consumers share flags through ordinary CMake lists. Bamboo provides no combined selectors such as `GCC_CLANG`. Apply the same rule to host flags forwarded through NVCC.

**Approved NVCC host selector form.** Use explicit `NVCC_HOST_<compiler>` selectors for options aimed at the host compiler invoked by NVCC. Read `CMAKE_CUDA_HOST_COMPILER_ID` after CUDA language enablement to match the actual NVCC host compiler, then forward matching options via `-Xcompiler` only during CUDA compilation with NVCC. Keep direct C++ selectors and the `NVCC` selector separate. The first release supports `NVCC_HOST_MSVC` and `NVCC_HOST_GCC`.

**Approved visibility contract.** Require exactly one of `PRIVATE`, `PUBLIC` or `INTERFACE` immediately after the target in each `bamboo_compile_options()` call. No default. Missing, invalid or multiple visibility arguments must produce a configuration-time `FATAL_ERROR` identifying the target and allowed values. Use separate calls for different scopes. This rule applies to custom options only. Bamboo warning flags remain private.

Verify each scope with a library, an executable linking it and an unrelated target. Inspect the compile commands. `PRIVATE` affects only the library, `PUBLIC` affects both library and executable, and `INTERFACE` affects only the consuming executable. The unrelated target must receive none of the flags. Test all three invalid visibility cases separately.

```cmake
bamboo_configure_target(drip_solver FEATURES warnings warnings-as-errors)

if(DRIP_ENABLE_FAST_MATH)
    set(GCC_CLANG_COMMON -ffast-math)
    bamboo_compile_options(drip_solver PRIVATE
        MSVC /fp:fast
        GCC ${GCC_CLANG_COMMON}
        CLANG ${GCC_CLANG_COMMON}
        NVCC --use_fast_math
    )
endif()
```

Check the target and call structure. Do not maintain a flag allowlist, silently remove a flag, resolve conflicting options or retry a failed compilation without user flags. Preserve compiler diagnostics. Test that custom options reach only the requested compilation path. Check mixed C++/CUDA targets, an unrelated target and a linking consumer. A deliberately invalid compiler flag must reach the intended compiler. A misspelled Bamboo feature must fail earlier, during configuration.

Fast math is a consumer choice. Never enable it implicitly through Bamboo warnings or a Release build. Keep CPU reference calculations at their default floating-point settings when evaluating CUDA fast math. Compare numerical errors, stability and runtime for identical inputs before adopting it in Drip.

## Feature review

Review each row with the owner before closing the M2.1 specification. Record whether to ship, defer or keep the mechanism local. For each feature selected for release, settle its exact name, supported languages and targets, inputs, interactions, failure behavior and positive and negative checks. Candidate names below are discussion labels. Deferred names must fail as unknown until implemented.

| Order | Topic | Current scope and questions |
| --- | --- | --- |
| 1 | `warnings`, `warnings-as-errors` | First release. One strict warning set per compiler approved. Review exact flags, C++ versus CUDA, escalation and exceptions. |
| 2 | `format-check` | First release. Automatic finalization, build checks and aggregate CI target. No CTest registration. |
| 2a | `text-check` | Project-wide Python check with Git file discovery. Rules approved. Verify checkout policy and WSL integration during migration. |
| 3 | `clang-tidy`, `cppcheck`, `cuda-clang-tidy` | First release. See [static analysis](#static-analysis). |
| 4 | `asan`, `ubsan`, `tsan`, `msan`, `lsan` | First release. See [sanitizers](#sanitizers). |
| 4a | NVIDIA Compute Sanitizer | [Per-executable CTest variants and labels](#nvidia-compute-sanitizer) approved. |
| 5 | Coverage | Deferred. Separate target instrumentation from project-specific report generation. |
| 6 | Shader compilation, validation and embedding | Revisit after M1.2 evidence. Decide whether this warrants a separate function with explicit inputs. |
| 7 | [Boolean target properties](#boolean-target-properties) | Both CUDA properties and IPO approved, including their interaction. PIC and PIE deferred. |
| 8 | Remaining project policy | Unity, PCH, public header checks, STL hardening and toolchain setup approved. Stack traces stay in Panda. |
| 9 | Build acceleration, generated inputs and developer tools | Review the [candidate list](#additional-capabilities-for-review) with the owner. |

### Static analysis

**Current Panda behavior.** Local quality presets attach clang-tidy and Cppcheck to C++ compilation through `CXX_CLANG_TIDY` and `CXX_CPPCHECK`. CI quality presets run `panda_static_analysis` from the compilation database without compiling and linking the application. This separation is intentional (Panda change #77). The current implementation creates an internal target per C++ source. CUDA analysis uses a separate Clang CUDA configuration and checks host and device passes independently.

**Owner decision.** Bamboo supports both C++ modes. Preserve independent tool selection, generated input dependencies, project-owned file selection, compiler settings and the distinction between C++ and CUDA. Avoid per-file targets in Bamboo. Keep Panda's separate CI path until a replacement is verified.

- Integrated attaches the selected analyzers to compilation. With Ninja and the same build tree, verify that a no-op rebuild skips analysis and editing one private source rechecks only that translation unit. A compiler cache hit alone does not skip analysis.
- Standalone runs the selected analyzers from the compilation database without building application binaries. Verify a clean run with generated inputs, a repeat run and a deliberate diagnostic that fails the check. Preserve parallel execution. Do not implement custom incremental tracking in Bamboo.

**Approved mode API.** In the consumer's `cmake/Bamboo.cmake`, optionally call `bamboo_configure_static_analysis(MODE STANDALONE)` before feature selection. Omitting the call selects `INTEGRATED`. An explicit call requires exactly one valid mode, `INTEGRATED` or `STANDALONE`. Reject missing or unknown modes at configure time. The mode applies to both tools throughout the owning project. Nested projects choose independently. Select `clang-tidy` and `cppcheck` independently through the usual feature lists and exclusions. Configuration alone enables neither tool.

Run standalone analysis through the existing `<lowercase-project-name>_checks` aggregate. Create no additional analysis targets. Verify each tool alone and both together, no duplicate integrated invocation in standalone mode, and a parent and child using different modes.

**Approved automatic execution.** With either analyzer enabled in `STANDALONE`, the ordinary default build must run the full selected analysis once per project per build invocation, even locally on a no-op rebuild and even with formatting and text checks disabled. Keep automatic format and text checks enabled when selected. Standalone describes how analysis runs independently of compiler invocations. It does not require a separate user command. Keep the aggregate directly buildable without application binaries. Avoid cycles through generated inputs. Do not add a manual-only switch.

**Acceptance.** Configure and build using presets alone, without naming targets on the command line. Test a clean build and an unchanged rebuild with analysis alone, then with formatting and text checks enabled across multiple targets. Verify one analysis pass per invocation and that a deliberate diagnostic fails the build. Do not invoke the aggregate again in a separate CI step. Preserve the dedicated Panda quality job's ability to skip application compilation. Check scheduling against the current workflow before migration because automatic dependencies may serialize compilation behind analysis.

**First release approved.** Include C++ analysis on Windows/MSVC and Linux/GCC in both modes and CUDA analysis using Clang on both platforms. Preserve Panda's CUDA coverage during migration.

- Use the consumer's separate Clang CUDA configuration and compilation database. Run clang-tidy on selected CUDA translation units in explicit host and device passes (`--cuda-host-only`, `--cuda-device-only`). Include their headers through the translation units. Reserve Cppcheck for C++. Keep ordinary C++ files coordinating CUDA and Vulkan eligible for both C++ tools.
- In M2.1 test a mixed C++/CUDA target. Introduce a host-only diagnostic and a device-only diagnostic in separate runs. Each must fail its corresponding pass. Confirm that the device check still works with a host-only default in the preset. Require no GPU or kernel execution.
- In M2.2 verify Panda's CUDA-only presets on both platforms without rerunning C++ analysis or building application binaries. Keep toolkit and compiler setup in Panda. Verify that ordinary C++ analysis still works without a Clang CUDA configuration.

**Approved CUDA selection.** Select `cuda-clang-tidy` independently through the usual project or target feature lists. Honor target exclusions. It always runs standalone through the automatic project `*_checks` aggregate. The optional `bamboo_configure_static_analysis(MODE ...)` setting applies only to C++ analysis. The default `INTEGRATED` mode therefore works alongside standalone CUDA checks. Do not introduce a CUDA compiler launcher, translate NVCC flags or add a separate analysis target.

- A CUDA-only preset can select `bamboo_configure_project(FEATURES cuda-clang-tidy)` without a mode call. Verify both CUDA passes run automatically and neither C++ analyzer runs. In a mixed configuration verify each selected analyzer runs only on its own language.
- Require Clang as the CUDA compiler and an enabled compilation database when the feature is effective. Fail configuration with an actionable diagnostic for NVCC, missing CUDA language support, a disabled database or missing clang-tidy. Verify an ordinary NVCC build with the feature disabled requires no Clang CUDA setup.

**Deferred by owner.** Analyzer caching is a future idea only. Leave Cppcheck's build directory, ctcache and cache experiments out of M2. The compiler cache decision remains unchanged.

### Sanitizers

**First release approved.** Provide five independently selectable features through ordinary feature lists with no extra configuration functions. Map `asan` to AddressSanitizer, `ubsan` to UndefinedBehaviorSanitizer, `tsan` to ThreadSanitizer, `msan` to MemorySanitizer and `lsan` to LeakSanitizer. Bamboo owns compatibility validation, compilation, linking and runtime handling. Consumers own switches and presets. GPU diagnostic tools are outside this decision.

**Panda baseline.** Inspect `cmake/Sanitizers.cmake`. Panda applies private C/C++ compile options, propagates link requirements, probes compilation and linking at configure time and copies the MSVC ASan runtime beside executables. Its helper skips imported and interface targets. Check the case where only a static library selects instrumentation and the final executable still needs the runtime.

**Approved scope.** Inherit project defaults on registered targets. Allow local additions and exclusions. Keep instrumentation private to the selected target. Propagate required runtime link settings through libraries to the final executable even when it excludes the feature. Leave external dependencies untouched. Reject incompatible effective combinations at configure time, including conflicts introduced by linked libraries in the same executable.

**Acceptance.** Link an instrumented static library through a second static library into an executable that excludes the sanitizer. Inspect compile commands, verify runtime availability and run a controlled failure inside the first library. Verify an unrelated executable receives no sanitizer flags. Test a conflict introduced by two linked libraries and a valid build with separate executables. For each supported configuration verify a clean executable and a controlled failing example. Inspect mixed C++/CUDA compile commands for host flags leaking into NVCC.

**Approved MSVC ASan behavior.** Reject effective conflicts with runtime checks (`/RTC`), Edit and Continue (`/ZI`) or incremental linking (`/INCREMENTAL`). Do not append counter-flags or rewrite the preset. Test each conflict separately and verify a valid consumer-supplied configuration passes. Distinguish `/Zi` from `/ZI` and `/INCREMENTAL:NO` from enabled incremental linking.

**Approved first-release support matrix.** These are intended support guarantees, pending implementation tests. Reject unsupported selections at configure time. Probe compilation and executable linking for the effective combination with the actual toolchain and configuration.

| Platform and compiler | Supported features |
| --- | --- |
| Windows / MSVC | `asan` |
| Linux / GCC | `asan`, `ubsan`, `tsan`, `lsan` |
| Linux / Clang | `asan`, `ubsan`, `tsan`, `lsan`, `msan` subject to dependency prerequisites |

Within each row reject any selection containing a forbidden pair. The complete forbidden pairs are `asan + tsan`, `asan + msan`, `tsan + msan`, `tsan + lsan` and `msan + lsan`. All remaining combinations are allowed, including `asan + lsan + ubsan`. Test every pair on Linux/Clang, the permitted triple, and a larger set containing a forbidden pair. Check unsupported platform requests independently of pair conflicts.

**Approved MSan responsibility.** Bamboo validates Linux/Clang, feature compatibility and executable compilation and linking. Reject detected violations with `FATAL_ERROR`. Document in the public feature reference that consumers must provide instrumented dependencies, including the C++ standard library. Explain that incomplete instrumentation can cause false reports and that the probe cannot certify dependency instrumentation. Do not rebuild dependencies, request an acknowledgement option or emit a routine warning on each configure. Test a valid prepared environment and rejection of an unsupported compiler.

### NVIDIA Compute Sanitizer

**Approved variant B.** Select `cuda-memcheck`, `cuda-racecheck`, `cuda-initcheck` and `cuda-synccheck` independently through `bamboo_configure_target()` on a GPU test executable. For each selected tool register a distinct CTest variant with a unique name and tool label. One failing variant must be individually reportable and rerunnable via `ctest --rerun-failed`. Keep one executable and create no per-tool build targets. Require no tool lookup when disabled. Run GPU diagnostics at test time only. Preserve test failures and use a nonzero Compute Sanitizer error exit code for findings even when the executable succeeds.

**Approved granularity.** Register exactly one CTest test per selected executable and tool, regardless of the number of cases in the binary. Use `add_test()` with the Compute Sanitizer executable, `--tool`, a nonzero `--error-exitcode` distinct from skip codes, and the target executable path. Run the entire binary on each invocation, including retries. Keep this independent of test frameworks and their discovery mechanisms. Do not wrap individual cases, replace `TEST_LAUNCHER` or require a Python wrapper.

**Windows feasibility probe.** Temporary CMake 4.4.2 / Ninja / MSVC / CUDA 13.4 project, Compute Sanitizer 2026.3.0.0, RTX 4070 Ti. One executable containing two GoogleTest cases, one of which copied an uninitialized GPU global memory value. Four direct CTest registrations with `--error-exitcode 42` ran both cases each time in 8.91 s total. GoogleTest passed both cases. Only `initcheck.probe` failed. `ctest --rerun-failed` repeated both cases under initcheck alone in 2.20 s. The exit code is a probe detail. Test a clean control and ordinary assertion failure before migration. Panda integration and Linux remain unverified.

**Matched timing probe.** On the same Windows GPU setup, run the same binary with two short CUDA cases, both using initialized memory. Run all four tools serially with CTest `-j 1`. Filtering one case per invocation took 17.80 s (eight processes). Running the entire binary per tool took 8.82 s (four processes). Each case ran under each tool in both variants. One timing sample per variant measures startup savings for this small fixture only. Do not extrapolate to solver workloads.

**Approved CTest contract.** Add `<target>.<tool>` alongside existing tests. Assign exactly the common label `cuda-sanitizer` and the selected feature name (`cuda-memcheck`, `cuda-racecheck`, `cuda-initcheck` or `cuda-synccheck`). Leave ordinary tests, labels, discovery and presets under consumer control. An unfiltered run includes both groups. Consumers can use CTest preset label filters without naming individual tests.

**Acceptance.** Register three ordinary tests labeled `unit` and enable only memcheck and racecheck on one executable. Verify counts with `ctest -N`: unfiltered 5, `-L '^unit$'` 3, `-L '^cuda-sanitizer$'` 2, `-L '^cuda-memcheck$'` 1 and `-LE '^cuda-sanitizer$'` 3. Check both diagnostic names, both labels on each, and zero entries for disabled tools. Disabling all four features leaves the three original tests unchanged.

### Boolean target properties

**Approved CUDA features.** No configuration functions. Apply each selected property to the owning target only. Leave existing CMake defaults and consumer values untouched when absent or excluded. Do not write global `CMAKE_CUDA_*` variables or enable one feature implicitly through the other.

- `cuda-separable-compilation` sets `CUDA_SEPARABLE_COMPILATION ON`. Support project defaults and local selection or exclusion. A project default applies to registered targets compiling CUDA sources, including mixed targets. Check completed source lists so late additions count. A C++-only sibling receives no CUDA compilation flags.
- `cuda-resolve-device-symbols` sets `CUDA_RESOLVE_DEVICE_SYMBOLS ON` on an explicitly selected target. Reject project-wide selection and device linking on an object library with `FATAL_ERROR`. Device linking can consume CUDA objects from dependencies. Do not infer the need for local CUDA compilation merely from the link setting.

**Acceptance.** Use two CUDA translation units with a cross-file device call in a static library linked into an executable. With separable compilation alone and default CMake settings, verify device linking is deferred to the executable. Enable symbol resolution on the library and verify the device link occurs there. Inspect generated commands and link both fixtures. Test inheritance, exclusion, unselected properties, missing CUDA support and invalid scopes. No GPU execution is required for these build checks.

**Deferred by owner.** Leave `pic` and `pie` out of the current scope. Preserve the consumer's existing CMake behavior. No release scheduled.

**Approved IPO/LTO.** Provide `ipo` as a project default and target feature with local exclusions. Set `INTERPROCEDURAL_OPTIMIZATION ON` only on selected targets. Leave `CMAKE_INTERPROCEDURAL_OPTIMIZATION` untouched. Consumers select presets. Never infer selection from Release. Run `check_ipo_supported()` for relevant languages and report unsupported requests with `FATAL_ERROR` and the probe diagnostic. Test selected and excluded siblings, a nested consumer, disabled Release and unsupported configurations.

**Windows feasibility probes.** Temporary CMake 4.4.2 / Ninja Release executables, MSVC and NVCC 13.4, architecture 89. Both reported IPO support for CXX and CUDA and linked successfully. Both used MSVC `/GL` and `/LTCG`. A cross-file device call in two CUDA sources with separable compilation enabled produced `lto_89` for both and `-dlto` at device link. A self-contained CUDA source without separable compilation produced neither device flag. CMake 4.4.2's CUDA support check uses compiler capability flags without building a CUDA fixture. Verify actual compile and link commands on Windows and Linux. No runtime or speedup claim.

**Approved CUDA interaction.** Follow native CMake IPO behavior. Never enable separable compilation or device symbol resolution implicitly, inject device LTO flags or reject a supported IPO configuration solely because separable compilation is off. Document that selecting `ipo` alone does not guarantee device LTO. Repeat both probes above as acceptance tests.

### Unity builds and precompiled headers

**Approved Unity API.** Select `unity-build` by name alone (configuration requirement: None). Set `UNITY_BUILD ON` on selected targets. Provide no `bamboo_configure_unity_build()` function or batch size parameter. Leave `UNITY_BUILD_BATCH_SIZE` untouched. Verify both the CMake default and a consumer-supplied batch size survive registration. Batch sizes in historical probes are fixture settings only.

**PCH evidence.** Temporary CMake 4.4.2 / Ninja project, Windows MSVC Release C++23, four workers, no unity or compiler cache. Clean object builds from Panda's `src/base` in two opposite orders. Private PCH list: `<vector>`, `<string>`, `<memory>`, `<algorithm>`. Stopwatch.cpp alone took 0.968/0.979 s without PCH and 1.172/1.131 s with it. Eight base sources excluding optional Math.cpp took 2.523/2.575 s without and 2.364/2.342 s with PCH. This measures selective activation of one list, not the benefit of customized lists. Do not derive a target size threshold from this probe. Panda's `src/core/vulkan/VulkanHpp.hpp` sets macros before including Vulkan-Hpp. Force-including raw Vulkan headers first can bypass that configuration.

**Approved PCH contract.** In the consumer's `cmake/Bamboo.cmake`, call `bamboo_configure_pch(HEADERS <vector> <string> <memory> <algorithm>)` with the project's own nonempty ordered list. The headers shown are examples. Configuration is required only when `pch` is effective. Configuration alone enables nothing. Select `pch` via project defaults or target features and honor local exclusions. Keep one list per project. No target-specific configuration API, automatic size threshold or automatic dependency injection.

Generate a private PCH for each participating target using its own compile definitions and include paths. Limit it to C++ compilation, including on mixed C++/CUDA targets. Do not share artifacts across targets or propagate headers to consumers. Permit simultaneous Unity and PCH. Keep an ordinary CI build without PCH in each adopting project.

**Acceptance.** Reject missing or empty required configuration with `FATAL_ERROR`. Test two participating targets with distinct definitions, an excluded sibling, a linking consumer and a nested project with a different list. Inspect commands to verify separate artifacts, preserved header order and no PCH injection into C or CUDA. Run the four combinations of Unity and PCH. Compile public headers in isolation without either optimization. Demonstrate that the control build catches a missing include masked by PCH.

**Approved Unity compatibility.** Support project defaults and target additions or exclusions for C, C++ and CUDA. Validate each target after inheritance and exclusions. Reject effective `unity-build` with `clang-tidy`, `cppcheck` or `cuda-clang-tidy` on that target with `FATAL_ERROR` in every applicable mode. Allow Unity alongside PCH, IPO, sanitizers and ccache subject to their own prerequisites. Preserve `SKIP_UNITY_BUILD_INCLUSION` and Panda's separate mock translation units.

**Acceptance.** Exercise each conflict separately. Verify a Unity sibling and an analyzed target excluding inherited Unity coexist, then invert the exclusion. Check allowed pairings and run Panda's mock replacement tests. During migration replace the blanket project-wide conflict in Panda's `cmake/StaticAnalysis.cmake` only after target-level validation is in place.

### Public header checks

**Approved.** Select `verify-public-headers` without configuration. Set `VERIFY_INTERFACE_HEADER_SETS ON` on participating targets with `PUBLIC` or `INTERFACE` header file sets, including header-only libraries. Keep file set declarations in the consumer. Respect target exclusions. Panda maps `PANDA_VERIFY_PUBLIC_HEADERS` to this feature during migration.

**Build integration.** Run native verification during the normal build through the owning project's checks aggregate. Add only that project's selected native verification targets to the public aggregate. Keep these out of the source-check dependency group so the library and its verifier stay acyclic. Allow CMake's native per-target verification targets and global aggregates as the approved exception to the target budget. Add no Bamboo wrappers per library or header.

**Acceptance.** Cover a compiled library, a header-only library, an excluded sibling and a nested consumer. With Unity and PCH enabled on the original library, verify that each public header compiles independently without either optimization. Fail the default build on a missing include and separately on a public header requiring a private dependency. Restore the include and expose the dependency publicly to pass. Verify private headers are outside the check and parent-only checks do not select child verification targets.

**Feasibility probe.** Temporary CMake 4.4.2 / Ninja / GCC project on Windows. The default build included a project checks target depending on the library's native `foo_verify_interface_header_sets`. A public declaration using `std::vector` without including `<vector>` failed verification. Adding the missing include fixed the ordinary build. Verify project isolation and dependency cycles with the complete Bamboo aggregate before migration.

### Standard library hardening

**Approved project-only feature.** Select `stl-hardening` through `bamboo_configure_project(FEATURES ...)` without parameters. Reject both target-level selection and exclusion with `FATAL_ERROR`. Apply consistently to the owning project's registered C++ targets across configurations including Release, independently of sanitizers. Do not change global flags, third-party targets or nested project choices.

Identify the actual C++ standard library. Use `_GLIBCXX_ASSERTIONS` for libstdc++ and `_MSVC_STL_HARDENING=1` for MSVC STL. Reject unsupported configurations and known conflicting settings at configure time. Preserve Panda's existing behavior until the replacement passes. Verify libc++, NVCC host compilation and interaction with external dependencies before claiming support. Report unresolved combinations to the owner. Project scope alone cannot guarantee consistency across separately built libraries.

**Acceptance.** Check Release with and without sanitizers, including a target using PCH. Inspect compile definitions on two registered siblings, an external dependency and a nested consumer. Test both invalid target calls. With hardening enabled, run valid vector access and an isolated out-of-bounds diagnostic fixture. With the feature off verify Bamboo adds no hardening definition. Never require invalid access to succeed in the disabled control.

### Stack traces

**Owner decision.** Keep stack trace support entirely in Panda. During M2.2 preserve `cmake/Stacktrace.cmake`, `PANDA_ENABLE_STACKTRACE`, the C++23 compile/link probe and conditional `stdc++exp` linkage on `panda_base`. Logging and formatting remain local. Verify Panda with the option enabled and disabled. Bamboo must not expose a stack trace feature or run this probe. This decision adds no Drip dependency.

### Toolchain setup

**Owner direction.** Support Windows x64 MSVC and Ninja from ordinary PowerShell without requiring a developer prompt. Share the initialization in Bamboo before the top-level consumer enables compiler languages. Panda currently loads `cmake/MsvcEnvironment.cmake` before `project()`. Legacy Drip at `1af09ae` used `run_vcvarsall()`. Keep M1's developer environment instructions until the M2 migration is verified.

**Feasibility evidence.** Windows, CMake 4.4.2, Ninja, CPM 0.43.1, MSVC 19.51 and NVCC 13.4. A temporary consumer started without `cl` on PATH or `VCToolsInstallDir`. CPM resolved a local checksum-pinned archive containing Panda's existing environment scripts and a minimal language-free package entry point before the consumer's `project()`. A nested request reused the package. C++ built and ran. The original C/C++ launchers alone let CUDA configure but NVCC failed to find `cl.exe` during the separate build. Prepending the environment launcher to CUDA compilation also passed a fresh mixed C++/CUDA build, program launch, reconfigure, clean rebuild and no-op build. No kernel was executed. This probe did not fetch a remote Bamboo revision.

**Acceptance.** Exercise separate configure and build processes from plain PowerShell, including C++ only and mixed NVCC/MSVC with device linking. Preserve existing launchers and test with ccache enabled and disabled. Check an initialized developer shell, a missing MSVC installation, a nested consumer, an unrelated Windows compiler and Linux/WSL. Do not mutate the user's persistent environment or initialize the compiler twice. Verify the pinned CPM package against a clean cache before adoption.

**Approved API.** The top-level consumer may call `bamboo_setup()` without arguments after CPM resolution and before `project()`. Loading the package alone remains inert. Keep the call idempotent and limited to pre-project environment preparation. No additional downloads. Initially handle Windows x64 with Ninja. Leave other platforms and generators unchanged.

**Compiler selection.** Default to MSVC only when the consumer has not selected a toolchain. Respect explicit compiler settings from the command line, presets, cache and environment (`CC`, `CXX`). Leave an explicit toolchain file in control. Do not infer the compiler from optimization, warning or other compile flags. Preserve a requested MSVC compiler path while preparing the environment. Never silently substitute a different compiler when the selected one is missing. Test each selection path in a fresh build tree.

**Selection probe.** Two clean Windows/Ninja builds using the temporary CPM fixture and Panda's environment scripts started with no `cl` on PATH. The default selected MSVC 19.51 and `-DCMAKE_CXX_COMPILER=g++` selected GNU 16.1. Both compiled and linked. Environment overrides and toolchain files still need acceptance tests.

### Approved helper responsibilities

These capabilities are approved in principle. Review exact signatures, output layouts and release placement before implementation.

| Helper | Responsibility | Acceptance |
| --- | --- | --- |
| `bamboo_configure_header()` | Generate a target-specific configuration header from a template in the build tree. Track declared additional inputs, set include visibility and exclude generated output from source checks. | Change a schema without touching the template. An ordinary build refreshes the header. Unchanged output causes no recompilation. Two targets may use the same relative output name without collisions. |
| `bamboo_embed_resources()` | Embed text or binary inputs in a target. Preserve their bytes and leave interpretation to the consumer. Examples include JSON schemas and OpenCL kernel sources. | Test embedded zero bytes, UTF-8, quotes, empty files, duplicate keys and rebuild after an input edit. The resulting program can access resources without source files at runtime. |
| `bamboo_print_config()` | Print a configuration summary only when explicitly called by the consumer, normally at the end of its root CMakeLists. No automatic summary, global switch or extra build target. | Loading Bamboo and configuring features alone produce no summary. An explicit call reports the caller's configuration only. Keep required errors visible regardless of reporting. Never dump credentials or the entire environment. |

### Configuration summary

**Approved API and output.** Call `bamboo_print_config()` without arguments after registering the project's targets. Emit plain CMake status lines without colors or borders. Use this order:

1. Bamboo version, calling project name and version when declared, target platform and architecture, generator and configuration. For multi-config generators list available configurations. Never guess which one the user will build.
2. Enabled compiler names and versions from CMake. Omit CUDA when disabled.
3. Active tools and their versions, including clang-tidy, clang-format, Cppcheck and ccache when used. Include tools selected only by individual targets. Use the executable resolved for that feature. Reuse known versions, otherwise query each distinct executable at most once per summary. No additional discovery or probes for inactive features. Extract the version from multiline output without dumping banners or paths. If an optional version query fails, display `unknown`. Missing required tools still fail feature validation.
4. Active project features, then only targets differing from their applicable defaults. Show effective additions as `+feature` and exclusions as `-feature`. Ignore redundant selections. Finish with the count of distinct registered targets in this project, including targets with no overrides. Sort tools, features and target names consistently. Omit empty sections.

**Acceptance.** Exercise explicit and omitted calls, sibling projects, a target-only analyzer, duplicate tool use, an unparseable version and a disabled missing tool. Check that the enabled tool version matches the selected binary even if another version is on PATH. Compare summaries with and without repeated feature additions. Require identical output. Verify no summary-specific process runs without the call. A Windows probe found LLVM's version on the second line of clang-tidy output and a repository URL after the clang-format version.

### IDE organization

**Approved variant B.** Accept optional `FOLDER <relative-path>` in `bamboo_configure_target()`. Prefix the path with the owning `PROJECT_NAME` and set the target's CMake `FOLDER` property. For example, `bamboo_configure_target(drip_unit_tests FOLDER Tests/Unit)` gives `Drip/Tests/Unit`. Omission preserves any existing folder. Use `<PROJECT_NAME>/Checks` for the Bamboo checks aggregate. Do not create navigation targets or change the parent's global folder settings. During Panda migration pass paths relative to Panda to avoid duplicate prefixes.

**Acceptance.** Test an existing folder without an override, a nested relative path alongside feature selection and a child project with its own prefix. Reject missing, empty or absolute folder values. Verify that grouping changes no compilation commands or target dependencies.

**Approved automatic source grouping.** No new API parameters. Mirror project-owned sources and headers relative to the owning project root. Put project-generated files in `Generated`, including outputs in an in-tree build directory. Exclude external files and dependencies. Classify generated files before applying the source tree mapping. Preserve consumer-defined groups. Keep target folders independent of source groups.

**Acceptance.** Exercise public header sets, generated outputs inside and outside the source tree, external files and nested projects. CMake scopes source groups to the directory creating the target. Give a shared source one consistent mapping across sibling targets in that directory. Test consumer-defined groups explicitly. Do not rely on call order alone. Check the CMake File API and report IDE-specific limitations separately.

**Windows evidence.** CMake 4.4.2 with Ninja exposed `Drip/Tests/Unit` plus separate `lib`, `include` and `Generated` groups in the File API. Including an out-of-tree generated file in `source_group(TREE ...)` failed configuration. Two sibling targets in distinct folders both reported `lib` for their shared file, even after a later explicit `Custom` assignment. Verify this conflict before claiming preservation of manual groups. IDE rendering remains unverified.

### Configuration headers

**Approved API.** Use `bamboo_configure_header(<target> <visibility> TEMPLATE <path> OUTPUT <relative-path> [DEPENDS ...])`. `OUTPUT` is mandatory for every visibility. Never infer the include path from the template name. Test omitted `OUTPUT`, a keyword without a value and an empty string. Each must fail during CMake configuration with a diagnostic naming the target and `OUTPUT`. Verify that renaming the template while retaining the same `OUTPUT` preserves the consumer's include path.

```cmake
bamboo_configure_header(drip_solver PUBLIC
    TEMPLATE config/Config.hpp.in
    OUTPUT drip/Config.hpp
)
```

Use the same explicit visibility position as `bamboo_compile_options()`. Resolve the template relative to the calling source directory. Resolve the output under a target-specific generated include root in the build tree. Reject absolute output paths, traversal outside that root and duplicate producers. Allow optional `DEPENDS` for additional files read by the consumer before the call. Use native `configure_file(... @ONLY)` semantics. A consumer includes `<drip/Config.hpp>` without knowing the build path. Test that a linked consumer in the same build can include public headers and cannot access private headers through inherited include paths.

Use configuration headers for substituted values. Use `bamboo_embed_resources()` for exact contents of JSON schemas, OpenCL sources and binary files.

### Embedded resources

**B21 signature approved.** Require a binary-producing target, explicit `PRIVATE` or `PUBLIC` visibility, `ROOT`, `NAMESPACE`, `OUTPUT` and a nonempty `FILES` list. Resolve relative roots from the calling source directory. Resolve files relative to the root and reject paths escaping it. Use the same target-specific generated include root as configuration headers. Visibility controls access to the declaration header. The generated implementation always compiles privately into the owner. Reject `INTERFACE` and header-only targets in this version.

**Signature acceptance.** Test each missing or empty argument, invalid visibility, a header-only target and a file outside the root. A linked executable must read a public resource through the generated include. With private visibility the owning library must still read the resource while the same direct include from the executable fails. Inspect the build to ensure the executable never recompiles the library's generated implementation.

```cmake
bamboo_embed_resources(drip_solver PRIVATE
    ROOT resources
    NAMESPACE drip::resources
    OUTPUT drip/embedded_resources.hpp
    FILES
        kernels/compute_density.cl
        config/default_scene.json
)
```

**Naming convention.** Drip uses `camelCase` for ordinary C++ functions and variables and `PascalCase` for types and C++ filenames. Use `snake_case` for Drip's embedded resource paths and the generated C++ code describing them, including descriptor types, accessors, identifiers and generated filenames. Example: `kernels/compute_density.cl` is exposed in `drip/embedded_resources.hpp` as `drip::resources::kernels::compute_density_cl`. A caller writes `const auto kernelSource = drip::resources::kernels::compute_density_cl.as_string();` The convention does not rename third-party APIs or rewrite resource contents. Bamboo preserves the case of paths supplied by other consumers.

**Owner decision - variant B.** Each `bamboo_embed_resources()` call generates a declaration header at the requested include path and one private C++ translation unit containing the resource bytes, descriptors and enumeration. Compile the generated source into the owning target, outside unity batches. No `HEADER_ONLY` mode. Keep both generated files out of source checks.

**Incremental build acceptance.** Include the header from two consumer translation units. Change only the contents of one resource, including a change in byte count. Rebuild without manual configuration. Verify that the header and its timestamp stay unchanged, only the generated resource translation unit recompiles, affected archives or binaries are rebuilt and the program reads the new bytes. Repeat with unity enabled. A subsequent unchanged build must not recompile or relink.

**Approved C++ access model.** Mirror directories below the resource root as nested namespaces. Declare a named `extern const resource` object for each file. A missing identifier fails compilation. No generated `find()`, optional return, enum or runtime registry. Provide `all()` for callers that need enumeration or dynamic lookup. Example for `kernels/compute_density.cl`:

```cpp
namespace drip::resources {
struct resource {
    std::string_view key;
    std::span<const std::byte> data;
    [[nodiscard]] std::string_view as_string() const noexcept;
};
namespace kernels {
extern const resource compute_density_cl;
}
[[nodiscard]] std::span<const resource> all() noexcept;
}
```

Use the relative path with forward slashes as the key. Enumerate in deterministic key order. Store each payload once. Named and enumerated views must reference the same bytes. Views remain valid while the module is loaded. Preserve embedded zeros and empty files. Text views use the exact byte count without decoding or requiring a trailing zero. Require no heap allocation or Bamboo runtime library.

**Local feasibility probe.** A temporary C++20 fixture with handwritten equivalents of the generated files passed with GCC 16.1 and Clang 22.1.8 on Windows/Ninja, each with unity off and on. Two consumers saw the same payload address as enumeration. Empty and embedded-zero views worked. Changing only the resource translation unit from a three-byte to a five-byte payload recompiled just that unit and relinked. The actual generator and MSVC remain untested.

**Approved path mapping.** Preserve letter case. Map directories to namespaces and replace punctuation, including extension separators, with underscores. Prefix a leading digit or C++ keyword with `r_`. Avoid reserved C++ identifiers, including double underscores. Keep the original relative path as the resource key. Reject collisions at configure time with the generated name and both conflicting paths. Include collisions with namespaces and generated API declarations in the checks. No implicit numbering or aliases.

Examples: `kernels/compute_density.cl` -> `kernels::compute_density_cl`, `shaders/mesh.vert.spv` -> `shaders::mesh_vert_spv`, `config/default_scene.json` -> `config::default_scene_json`, `class/3d.obj` -> `r_class::r_3d_obj`. The pair `wood-floor.png` and `wood_floor.png` must fail when placed in the same directory. A mixed-case fixture from another consumer such as `DefaultScene.json` must still produce `DefaultScene_json`.

### Shader ownership for review

Keep `panda_add_shaders()` as the application entry point. Panda owns its built-in variants, shader stages, target environment, generated lookup API and engine-specific validation. Drip owns the fluid shaders. Consider using Bamboo internally for generic resource embedding if it preserves Panda's aligned SPIR-V words, lookup keys and incremental build behavior. Consumers using only Panda should not have to call Bamboo directly to add a shader. M1.2 remains the external consumer test. No second public shader API is approved.

### Additional capabilities for review

These are proposals, outside the implementation assignment until approved. Prefer a named feature for a switch, a dedicated function for a transformation with inputs and outputs, and native CMake when no shared behavior is needed.

| Priority | Candidate | Reason and acceptance probe |
| --- | --- | --- |
| Approved | Standalone public headers | See [public header checks](#public-header-checks) for the approved native target exception and acceptance tests. |
| Approved | Compilation database | See [compilation database](#compilation-database) for automatic publication. |
| Approved | Incremental build and package tests | Follow the [M2.1 test design](bamboo-tests.md). No new consumer feature required. |

**Local evidence.** In an isolated Windows Ninja/GCC fixture, CMake 4.4.2 left the generated value unchanged after a separate `file(READ)` input changed. Adding the input to directory property `CMAKE_CONFIGURE_DEPENDS` refreshed the output on the next build. An isolated ccache 4.13.6 directory recorded one direct hit across four cacheable compilations, including a clean rebuild. No MSVC or NVCC cache behavior was established.

### Compilation database

**Approved.** Select `compile-commands` at project scope. Use CMake's native generation to write `compile_commands.json` in the build directory. The top-level project publishes it in its source root as a symlink, with a copy as the fallback when symlinks are unavailable. Create the symlink during configuration or copy the generated file during the normal build. Skip the publication step when both paths refer to the same file. Standalone analysis reads the build-tree database directly.

**Acceptance.** Use two enabled build trees with distinct flags. Verify the source-root path exposes the database from the most recent publication in both symlink and copy modes. Check that disabled presets and nested consumers leave the destination untouched. Verify a no-op build can refresh the copy and an unsupported generator reports an error when the feature is requested.

### Compiler cache

**Owner decision.** Support only `ccache` in the initial compiler cache feature. No `sccache` feature, discovery or fallback. Cache location and size remain consumer settings.

- Select through project defaults or target-level `FEATURES ccache`. Resolve `EXCLUDE_FEATURES ccache` before applying launchers. Exclusion prevents Bamboo from adding ccache to that target. It preserves any launcher supplied by the consumer, including ccache itself. Route compilation of C, C++ and CUDA separately. Do not modify linker launchers or enable unused languages. When disabled, leave existing launchers untouched and skip tool discovery. An effective request with no usable ccache fails configuration.
- Test inherited selection, local addition, redundant selection and exclusion on siblings. Repeat exclusion with and without a consumer-provided launcher. Inspect the resulting command chains and verify that an excluded target retains the original chain exactly.
- Preserve existing launcher chains. Panda's local presets already select ccache. Its Windows Ninja rules place `MsvcRun.cmake --` before ccache. Keep that order and never insert ccache twice. Report a conflicting cache launcher instead of silently replacing it.
- Test clean and repeated builds using an isolated cache. Force recompilation of unchanged inputs and verify a cache hit, then change a used header and verify invalidation. An unchanged build with no compiler invocation does not prove a hit. Exercise MSVC, GCC and NVCC separately and check isolation of a nested consumer.

### Build profiling (level 1 approved)

**Owner decision - variant B.** Enable `build-profiling` only through the top-level project. Produce a timeline and a text report automatically when enabled. No unconditional console table, external upload, extra IDE target or report history. Keep Bamboo's CMake minimum at 3.31. Reject explicit profiling requests on CMake older than 4.3 with an actionable diagnostic.

- Use CMake 4.3+ instrumentation with API 1, data version 1, trace output and the postCMakeBuild and postBuild hooks. Measure the build invocation, compiler and link commands. A direct Ninja build and a cmake --build invocation use different hooks. Check both. Keep traces in the build tree. They may contain local paths and command arguments.
- Report wall time separately from accumulated worker time. Record compiler, configuration, parallelism, cache state, PCH and unity settings. Compare a clean build, an unchanged build and a one-source edit. Distinguish cold compilation from cache hits. Unity measurements identify batches rather than their individual source files.
- A later drill-down may use compiler-specific traces for headers, templates and CUDA device compilation. Keep this separate from ordinary build timing. Never infer individual header costs from command durations.
- Evidence: a temporary Windows CMake 4.4.2 / Ninja 1.13.2 / GCC project produced a JSON trace for all four PCH and unity combinations through cmake --build using both hooks. The postBuild hook alone did not produce that trace. No Panda speedup or other generator support established.
- A second two-source fixture produced 2, 0, 1, 0 and 1 compile events across a clean build, unchanged build, one-file edit, unchanged build and another one-file edit. Both direct Ninja and cmake --build picked up single-file edits. The trace directory contained only the latest trace after each invocation. Even an unchanged build replaced the preceding trace. One static library produced three link events. Do not equate event count with linked target count.

**Acceptance.** Write `bamboo/profiling/build-trace.json` and `bamboo/profiling/build-report.txt` under the build directory for the same invocation. The report includes wall time, cumulative compilation time, compilation count, slowest units and link time grouped by target. Compare the report with trace events. Preserve both files unchanged across builds with no compilation or linking. Verify that a subsequent source edit refreshes both. Repeat with direct Ninja and cmake --build. With profiling disabled no Bamboo report is generated.

### Required design topics (release placement pending)

- **Compatibility checks.** Validate effective features after project inheritance and target exclusions. Fail configuration with target, conflicting features and a corrective action. Separate unsupported compiler/platform, missing tool and incompatible combinations. Check final link requirements across static libraries. Preserve Panda's existing ASan/LSan versus TSan/MSan restrictions and separate TSan from MSan. Test supported pairs as well as negative cases. Do not silently disable requested checks.
- **PCH and unity.** Support opt-in private precompiled headers. Allow a measured combination with unity where supported. Verify all four modes. Also test public headers without PCH or unity, and preserve Panda's separate mock translation units. In the temporary four-source fixture with a unity batch size of two, combined mode compiled one PCH and two unity units. Review actual project timing before setting defaults.
- **IDE organization.** Reuse the project's existing folders and source hierarchy. Group unavoidable helper targets and avoid creating targets solely for navigation. Verify in supported IDEs and do not assume every generator displays folders.

### Install and export

**Deferred by the owner, no release assigned.** Revisit only when a consumer needs an installed package or binary distribution. Continue source consumption through CPM. No installation helpers, export sets, packaging tests or downstream installation requirements in M2.

### Version metadata and scope limits

- **Approved contract.** Build and Git information are independent. Requesting either requires its data to be available. The consumer controls selection, any option defaults, preprocessor definitions and conditional includes. Bamboo never enables Git metadata implicitly, provides placeholder values or injects a feature macro. Release numbering remains with the project.
- **Excluded by the owner.** Do not add a bit-for-bit reproducible build feature or offline dependency resolution. Existing dependency pins and compiler cache choices are unaffected.

**Existing behavior.** Panda's `src/core/Version.cpp` exposes the configured project version via `panda::getVersion()`. Its benchmark separately runs `cmake/UpdateBenchmarkRevision.cmake` at build time. An isolated fixture confirmed that the script preserved the header timestamp on a second invocation, detected a new commit and returned `unknown` outside Git. When run in an unpacked child inside a parent checkout, it returned the parent's SHA. Do not copy this behavior into Bamboo.

**Build information.** Configure with `bamboo_configure_build_info()` and select `build-info`. Use the owning project's `PROJECT_NAME` and `PROJECT_VERSION`, the C++ compiler ID and version and the actual build configuration. Use `CMAKE_CXX_COMPILER_ID`, `CMAKE_CXX_COMPILER_VERSION` and `$<CONFIG>` when compiling the metadata implementation. Report the producer's values even when built as a dependency. Never infer the CUDA toolkit version from the C++ compiler. This feature works without Git in a standalone checkout, dependency or source archive.

**Git information.** Configure with `bamboo_configure_git_info()` and select `git-info`. Expose `revision() noexcept -> std::string_view` with the full commit ID and `isDirty() noexcept -> bool`. No optional return values or `REQUIRED` switch. A nested project may opt in if it owns its Git worktree. When requested, fail configuration with `FATAL_ERROR` if Git is missing, the worktree root does not match the project root, HEAD cannot resolve to a commit or status cannot be read. Never attribute a parent revision to an unpacked dependency. Revalidate at build time and fail the build on errors instead of using stale metadata. Do not query Git when the feature is inactive.

**Approved dirty policy.** Count staged changes, unstaged tracked changes and non-ignored untracked files. Ignored untracked build artifacts must leave a clean checkout clean. Check command success before interpreting empty output. A failed status query is an error. Verify adding a new untracked source, staging it, editing it again and returning to a clean checkout. Keep build outputs ignored or outside the worktree.

**Approved signatures.** Both `build-info` and `git-info` are Required. Their respective configuration calls require explicit, nonempty `NAMESPACE` and `OUTPUT`. Reject missing or empty values for either keyword. Never infer them from the project name. Targets may request either or both and exclude inherited choices. Share Git discovery within the owning project. Keep public exposure under the consumer's control, for example through Panda's existing `getVersion()`. Avoid embedding changing revision values in widely included headers.

```cmake
# cmake/Bamboo.cmake
bamboo_configure_build_info(NAMESPACE drip::build OUTPUT drip/BuildInfo.hpp)
bamboo_configure_git_info(NAMESPACE drip::git OUTPUT drip/GitInfo.hpp)
bamboo_configure_project(FEATURES ${DRIP_COMMON_FEATURES})

# After creating the application target
bamboo_configure_target(drip_app FEATURES build-info git-info)
```

**Packaging probe.** In an isolated CMake 4.4.2 / Ninja project, exporting a static library with a private static metadata dependency failed because the helper was outside the export set. Two header-only interface helpers linked privately through `BUILD_LOCAL_INTERFACE` kept the include paths separate, and the static library exported without the helpers. This verifies header visibility only. A compiled implementation still needs to reach the final binary. The same fixture confirmed that Git porcelain status distinguishes ignored output, a new untracked file and staged plus unstaged changes.

**Local probe.** CMake 4.4.2, Ninja Multi-Config and GNU C++ 16.1.0 reported the correct distinct names, versions and top-level flags for a temporary parent executable and nested static library. Both reported Debug and Release correctly from one build tree using private compile definitions. No generated Bamboo API or Git status logic was exercised by this probe.

**Acceptance.** Test the helpers separately and together. A nested checkout reports its own SHA. An unpacked dependency inside a parent checkout and a source archive without Git must build with build information alone and reject an explicit Git request. Exercise unresolved HEAD, failed status, clean -> dirty -> clean, a new commit and loss of Git access after configuration. Require failure and successful recovery without manual reconfiguration. With all other inputs unchanged, only the Git metadata translation unit should recompile on a revision change. Verify a no-change build and preserve Panda's existing public version API.

**Failure probe.** A temporary CMake/Ninja fixture verified HEAD during configuration and each build. Setting an invalid GIT_DIR after a successful build caused the next build to fail. Restoring the environment allowed the following build to succeed. This exercised the failure path only, without implementing Bamboo.

### Compiler warnings

**Approved direction.** Maintain one rigorous set per compiler, shared by consumers. Include CUDA compilation in the first release. Do not introduce selectable severity profiles. Each project controls which features it requests.

**MSVC baseline approved for validation.** Use `/W4` with C4242, C4254, C4263, C4265, C4287, C4296, C4545, C4546, C4547, C4548, C4549, C4555, C4619, C4640, C4826, C4905, C4906, C4928, C4062, C5038, C5262, C5263 and C5267. Enable the additional diagnostics with `/w1NNNN`. Keep `/WX` independently selectable through `warnings-as-errors`. Apply privately to C++ compilation. Keep any justified suppression in the consumer at the narrowest reproducible scope, with a reason. Do not add a package-wide suppression for a project-specific issue.

**Required Panda investigation.** Probe C4061, C4365, C4774, C5219 and C5264 on the full Panda build, including tests and examples. Establish the baseline, collect diagnostics without escalation first, then repeat with `/WX`. Record toolset, configuration, target, location, cause and disposition for each distinct finding. Separate source defects, intentional constructs, dependency diagnostics and compiler issues. A failing build is evidence to investigate, never sufficient grounds to drop a warning. Fix genuine defects in Panda within the authorized migration scope and rerun affected tests. Review exceptional cases with the owner before finalizing the list. Do not alter unrelated code or globally suppress warnings to obtain a green build.

**Migration check.** Panda's `tests/support/mocks/CMakeLists.txt` disables C4702 for one gMock target under MSVC with ASan and warnings-as-errors. Preserve that exception locally. Verify that an unrelated target still diagnoses C4702 and the affected target still treats other enabled warnings as errors.

**CUDA baseline approved for validation.** Use the same feature names for NVIDIA CUDA compilation. Route NVCC flags directly and forward matching host flags via `-Xcompiler`.

| Feature | NVCC | MSVC host | GCC host |
| --- | --- | --- | --- |
| `warnings` | `--display-error-number`, `--Wreorder`, `--Wext-lambda-captures-this`, `--Wdefault-stream-launch` | `/W4` | `-Wall -Wextra` |
| `warnings-as-errors` | `--Werror=all-warnings` | `/WX` | `-Werror` |

Keep the full direct C++ warning lists separate. Pure C++ consumers work without a CUDA toolkit. Consumers own architecture, optimization, floating-point policy and runtime linkage. Validate the CUDA baseline with the CUDA Toolkit 13.5.1 jobs on both hosts before acceptance.

#### Flag review and local probes (proposals, not approved defaults)

- The old Drip `cmake/CompilerWarnings.cmake` at `1af09ae` and Panda's MSVC list agree except for Drip's unconditional `/we4289`. Omit that legacy scope diagnostic override. Keep conformance mode `/permissive-` in the consumer when moving warning policy. Preserve Panda's existing behavior. C4311 already fired under plain `/W4`.
- MSVC x64 toolset 14.51.36231, C++ latest, `/Zs /permissive- /W4`. In a small temporary fixture the Panda list alone missed incomplete enum switches, member initialization order, implicit case fallthrough and an int-to-unsigned return. Adding `/w14061 /w14062 /w15038 /w15262 /w14365` exposed these cases. C4061 diagnosed missing explicit cases even with a default. C4062 diagnosed a missing case without a default. Review C4061 and C4365 on real targets before enforcing them. The diagnostic fixture passed without `/WX` and failed with it.
- Windows NVCC 13.4.92, MSVC x64, CUDA C++20, sm_89, compile only. With the proposed warnings and `-Xcompiler=/W4`, omitting the launch stream produced NVCC #20198-D and an unused host parameter produced MSVC C4100 in separate fixtures. Both compiled in warning mode and failed with both escalation flags. The corrected fixture compiled under escalation.
- Conversion probe on Windows, CMake 4.4.2, Ninja, NVCC 13.4.92 and MSVC 19.51.36260. Compile a kernel assigning a long long to an int with an explicit cast (control), then without it (expected diagnostic). With `--Wconversion --Werror=all-warnings`, the control triggered eight #2463-D errors in the toolkit's `sm_30_intrinsics.hpp`. CMake `SYSTEM` emitted `-isystem` for both toolkit include directories. This, explicit `--system-include` and forwarding `/external:W0` all left the errors in place. `--diag-warn=2463` did not override escalation. `--diag-suppress=2463` hid the genuine kernel finding as well. Keep `--Wconversion` out of the proposed NVCC/MSVC baseline on this version. No global numeric suppression. Repeat both controls on NVCC/GCC and on toolkit upgrades before deciding for those configurations.
- Before acceptance repeat with NVCC and GCC, C++-only, CUDA-only and mixed targets through CMake. Inspect commands, exercise both diagnostic sources, test the pinned Panda consumer and keep its existing NVCC #445-D workaround local. No full-project, Linux or device runtime result is implied by these compiler probes.

References: [MSVC warning levels](https://learn.microsoft.com/en-us/cpp/build/reference/compiler-option-warning-level?view=msvc-170), [additional MSVC diagnostics](https://learn.microsoft.com/en-us/cpp/preprocessor/compiler-warnings-that-are-off-by-default?view=msvc-170), [NVCC options](https://docs.nvidia.com/cuda/cuda-compiler-driver-nvcc/index.html).

### GCC and Clang C++ warnings

**Approved baseline for validation.** Both compilers use the following private C++ options. Enable `-Werror` separately through `warnings-as-errors`. Keep these lists separate from NVCC host options.

```text
-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wold-style-cast
-Wcast-align -Wunused -Woverloaded-virtual -Wconversion -Wsign-conversion
-Wnull-dereference -Wdouble-promotion -Wformat=2 -Wimplicit-fallthrough
-Wswitch-enum -Wundef -Wextra-semi -Wsuggest-override
```

GCC additionally keeps `-Wmisleading-indentation -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wuseless-cast`.

WSL Ubuntu, GCC 16.0.1 experimental and Clang 22.1.2, C++23 syntax-only probe with the Panda C++ warning lists, without escalation. Both baseline builds missed a misspelled macro in `#if DRIP_ENABEL_CUDA`. Both diagnosed it with `-Wundef`. Both diagnosed an extra semicolon after an inline member definition with `-Wextra-semi`. GCC already enabled `-Wsuggest-override` in Panda. Enabling it for Clang also caught a missing override in the fixture.

**Required Panda investigation.** Probe `-Wcast-qual` on both compilers, `-Wmissing-declarations` on GCC and `-Wmissing-prototypes` on Clang. Use the same full-project investigation and reporting rules as for MSVC, first without escalation and then with `-Werror`. Both declaration checks flagged the fixture's externally linked free functions without prior declarations. Check which functions need declarations or internal linkage. The explicit C++ `const_cast` fixture produced no `-Wcast-qual` diagnostic. Do not claim that this flag catches all qualifier removal.

**Additional candidates awaiting owner review.** WSL C++23 probes compared the approved lists against the following changes using syntax-only compilation and an optimized `-O2 -S` compile. No Panda build was run.

| Compiler | Candidate | Additional finding |
| --- | --- | --- |
| GCC | Replace `-Wimplicit-fallthrough` with `-Wimplicit-fallthrough=5` | With code generation, a comment alone no longer excused fallthrough. Prefer `[[fallthrough]]` as in the Clang baseline. |
| GCC | `-Wformat-signedness` | Detected an unsigned argument for `%d`. |
| GCC | Replace `-Wcast-align` with `-Wcast-align=strict` | Flagged a cast from char pointer to int pointer on x86-64. Review actual alignment guarantees. |
| Clang | `-Wconditional-uninitialized` | Detected a read after two conditional assignments that can both be skipped. |
| Clang | `-Wcomma`, `-Wunreachable-code-aggressive` | Flagged a comma expression in a return and a second unreachable return respectively. |

#### Panda audit of `-Wfloat-equal`

Panda dev `48c4f60`, WSL Ubuntu, GCC 16.0.1 experimental and Clang 22.1.2. Compared the mirror's C++ sources and headers with the Windows checkout. Replayed 291 project C++ entries from `build-gcc-quality-Linux/compile_commands.json` per compiler (126 src, 130 tests, 16 examples, 19 benchmarks). Kept language standards, definitions and include paths. Replaced warning options with `-Wfloat-equal` and used `-fsyntax-only` without escalation. All 582 checks completed without errors. This was not a link, test run or CUDA compilation.

Unique file, line and column locations totalled 24 across 11 files. GCC reported 23 and Clang 13, with 12 in common. Repeated diagnostics from including a header count once per location.

| Locations | Source and interpretation |
| --- | --- |
| 5 | `src/core/Material.cpp:22-25` compares instancing keys. Approximate equality can disagree with the existing hash and group distinct materials. |
| 5 | `src/scene/SceneDocumentAdapter.cpp:357-361` checks whether a restored material exactly matches the default before reusing its ID. |
| 2 | `benchmarks/src/Report.cpp:202` and `src/core/vulkan/renderer/MaterialTextureBindings.hpp:40` compare anisotropy settings for report aggregation and sampler reuse. |
| 4 | `src/tools/camera/Navigation.cpp:111` and both `examples/compute` backends check zero input or time delta. An epsilon could discard small real updates. |
| 5 | `src/scene/SceneTransformMath.cpp:78,158,173` checks zero lengths or magnitude. Normalized determinant and reconstruction checks have separate tolerances. |
| 1 | `src/core/vulkan/renderer/RenderViewValidation.cpp:49` tests a nonzero camera determinant and finite inverse. Near-singular camera behavior deserves a separate investigation. A fixed determinant epsilon depends on matrix scale. |
| 1 | `src/core/vulkan/renderer/ShadowView.cpp:172` adjusts the exact upper angle endpoint with nextafter. |
| 1 | `tests/cases/unit/core/Math.cpp:14` checks an exactly representable base-two sample at compile time. |

**Owner decision.** Exclude `-Wfloat-equal` from Bamboo's default GCC and Clang warning sets. Do not add a suppression flag. Consumers can explicitly request the diagnostic through `bamboo_compile_options()`. No confirmed defect surfaced. Use targeted reviews for computed physical values and specify tolerances per quantity. Preserve deliberate equality checks. Never substitute a generic epsilon solely to silence a warning.

References: [GCC warning options](https://gcc.gnu.org/onlinedocs/gcc/Warning-Options.html) and [Clang diagnostics](https://clang.llvm.org/docs/DiagnosticsReference.html).

### Format checks

**Approved checks dependency model.** Expose one public `<lowercase-project-name>_checks` aggregate per participating project. Group checks by their dependency direction. Buildable targets with automatic source checks depend only on the group that checks source files. The public aggregate includes that group and any checks that depend on buildable targets. Keep the public aggregate as the source-check target when it has only source checks. When both groups are present, use at most one additional source-check target per project. Native CMake verification targets are also allowed. Create no Bamboo targets per feature, directory, source file or participating target. Loading Bamboo or selecting flags alone creates no check targets.

**Automatic finalization approved.** On the first registration in each consuming project, schedule one deferred call at the end of that project's root directory using `cmake_language(DEFER DIRECTORY ... CALL ...)`. Use the consumer's project root, not Bamboo's directory or the outermost build root. Collect the completed source lists there. No explicit finalization call from the consumer. Report target name collisions rather than merging unrelated projects.

**Approved partial-build behavior.** Building any target with `format-check` runs the project source checks once over the union of all participating targets' files. A formatting violation in an unrelated participating sibling must fail that build. A target outside the aggregate with no dependency on a checked target must remain unaffected. Preserve nested project isolation. No per-target formatting targets.

**Probe.** A temporary CMake 4.4.2 / Ninja parent and nested project each registered a callback before appending sources. A checked executable and its checked library ran the parent check once. A malformed late-added library header failed both the executable build and the parent check. The child check and an unrelated unchecked target passed. A corrected full build ran each project's check once. Also test repeated registration and a disabled child under an enabled parent.

**File scope agreed with the owner.** Collect project-maintained C, C++, CUDA, GLSL and OpenCL sources and headers automatically from targets selecting `format-check`. Include header file sets and files added later through `target_sources` before finalization. Exclude generated outputs even when present on disk, including SPIR-V and generated C++ shader headers. Register the original shader inputs where the shader helper would otherwise expose only generated files.

Selection is additive. A file qualifies when at least one opted-in target directly lists it. Restrict the check to maintained files within the owning project's source tree, including after resolving symlinks. Files owned by a nested project remain in that project's check. Deduplicate paths within a check group. Do not traverse linked targets, include directories or source directories to discover extra files. A separate target without `format-check` can own files outside the check. It cannot veto another target's registration. No per-file exclusion API in the first release.

**Approved generator-expression policy.** During finalization, reject unresolved generator expressions in source and header file lists of targets selecting `format-check`. Report the target and expression with `FATAL_ERROR` and suggest registering concrete paths where possible.

**Isolation test.** Link a checked executable to an unchecked library in the same directory. Malformed files listed only on the library must not block the executable's format check. Add its malformed header directly to the checked target after feature registration but before finalization. Require the ordinary build to fail on that header. The existing Panda helper was tested with this topology on Windows with Ninja and clang-format 22.1.8, registering the shared header before the check. Late collection still needs verification in Bamboo.

**Regression check.** Register a handwritten header and a deliberately misformatted generated header on the same target. Verify that only the handwritten header reaches clang-format on a clean build and after generation and reconfiguration. A formatting violation in that handwritten header must still fail the build.

**Owner decision.** Selecting `format-check` automatically attaches a read-only `clang-format --dry-run --Werror` check to the normal build of each selected buildable target. A formatting violation fails that build. The consumer controls selection through its own options and presets. Omit the feature from the defaults or exclude it on individual targets. No second `CHECK_ON_BUILD` switch or manual-only mode. Keep the aggregate target available for CI. Developers need only their normal build command.

**Approved style configuration.** A project selecting `format-check` must provide `.clang-format` in its project root. If the file is absent, fail configuration with the project name and expected path. Let clang-format resolve the style per source file so subdirectories can override the root style.

**CTest boundary.** Bamboo does not register formatting tests. Opted-in test and mock targets receive the same build-time checks as production code. Running CTest after a build must not repeat formatting.

**Acceptance.** With checks enabled, introduce a formatting error in a registered source and build its ordinary target directly. Require failure without rewriting the file. Correct the formatting and require the same build command to pass. Repeat for a test target. Disable the feature through the consumer preset, repeat with the malformed file and verify that no format check runs. When no project selects the feature, configuration must not look up clang-format.

**GLSL and OpenCL investigation.** Local clang-format 22.1.8 reported Cpp for .glsl, .vert, .frag, .comp, .cl and .clh. With Panda's style, formatting the three shaders in Panda's compute example twice was stable. glslc produced identical SPIR-V before and after each change. Two short OpenCL C 1.2 kernels passed Clang syntax checking before and after formatting. These samples do not establish language-specific support. Verify formatting stability and shader or kernel compilation on real fixtures.

### Text checks

**Approved project-only scope.** Select `text-check` through `bamboo_configure_project()`. Reject it with `FATAL_ERROR` in both target-level `FEATURES` and `EXCLUDE_FEATURES`. Exercise both errors independently. Verify a project-owned Markdown file outside every target still participates.

**Owner decision.** A separate, read-only `text-check` covers all project-owned text files, including files outside build targets such as CMake, Markdown, JSON, YAML and scripts. Run once per participating project per build, independently of clang-format. Use a Bamboo-supplied Python 3 script with the standard library only. Discover Python only when the check is enabled. Exclude binaries, generated outputs, dependencies and nested consumers' files from the parent's check.

**File discovery.** Use `git -C <project-root> ls-files --cached --others --exclude-standard -z -- .` at check time. Inspect the working-tree bytes of tracked and new non-ignored files. Parse NUL-delimited paths, deduplicate and skip deleted paths, symlinks, submodules and non-regular files. Apply project ownership and binary exclusions separately. Do not treat unreadable files as successful checks. Discover Git only when requested. If Git or the worktree is unavailable, give a clear error with instructions to disable the check for an archive. No fallback directory walker.

**Approved binary classification.** Exclude paths explicitly marked `binary` in the consumer's `.gitattributes`. Query the effective attribute with Git for candidate paths. A standalone `-text` attribute does not exclude a file. Treat all other eligible files as text and apply the encoding and byte checks, including invalid UTF-8 and unexpected control bytes.

**Approved rules**

- Require valid UTF-8 without a BOM and LF line endings. Reject CRLF, bare CR and mixed endings. Allow empty files. Every nonempty file must end with exactly one LF.
- Reject trailing spaces and tabs, including Markdown hard breaks written with two spaces. Use a backslash for an intentional Markdown hard break. Do not enforce a line-length limit.
- Reject literal tabs, including embedded tabs. Allow the leading recipe tab in Makefiles. The two characters backslash and t are ordinary text.
- Detect unresolved Git conflict markers, including diff3 base markers. Test ordinary prose and Markdown separators to prevent false positives.
- Reject characters in Unicode category `Cc`, subject to the LF and Makefile recipe tab rules above. Also reject `U+200B`, `U+202A-U+202E`, `U+2066-U+2069` and `U+FEFF` anywhere in the file. Preserve other Unicode characters under this rule. Report the offending code point.
- Fail the check with the relative file path, line or byte offset and broken rule. Never rewrite a file. Include positive and negative fixtures for each rule. Align checkout and editor settings before enabling enforcement. Review normalization separately.

**Migration constraint.** Panda's WSL synchronization excludes `.git`. Verify text in a real checkout and explicitly choose how the mirror build accounts for that check. Do not silently skip an enabled check, require a second Git repository in the mirror or add a recursive fallback.

**Discovery probe.** A temporary Git repository returned a tracked file, an untracked filename with a space, a binary file and a tracked path deleted on disk. An ignored build directory was omitted. The checker still needs a binary filter and an existence check.

**Windows checkout evidence.** Panda dev `48c4f60`, 533 tracked source, header and shader files inspected by extension. All 533 showed LF in the Git index. On disk 336 had CRLF and one had a UTF-8 BOM (`tests/cases/integration/tools/ImageWriter.cpp`). All decoded as UTF-8, with no missing or doubled final LF or trailing spaces or tabs. These are checkout observations, not a target membership count.

## Execution order

| Step | Repository | Deliverable and exit check |
| --- | --- | --- |
| M2.1 | Bamboo | Review the [proposed task queue](bamboo-implementation.md). Start with the [standalone CTest suite](bamboo-tests.md). Add each feature's acceptance tests alongside it. Verify isolated consumers, negative cases and incremental builds before proposing a package pin. |
| M2.2 | Panda | Follow the [Panda migration handoff](bamboo/M2-consumer-migration.md#m22-panda). Consume the reviewed package revision behind the existing Panda functions. Compare standalone behavior with the pre-migration checkout. Record a Panda revision containing this change. |
| M2.3 | Drip | Follow the [Drip migration handoff](bamboo/M2-consumer-migration.md#m23-drip). Adopt verified Bamboo features on the Drip targets available at migration. Use the reviewed M2.2 Panda revision and the same package pin in the combined build, including the CUDA preset. Keep the M1 results tied to their original release. |
| M2.4 | Bamboo, Panda and Drip | Follow the [approved release procedure](bamboo-implementation.md#m24-bamboo-release). Verify the release tag, final pins and both consumer builds before closing M2. |

Panda 1.0.0 predates the shared package. Testing against that release alone cannot prove simultaneous package use. Review replacement pins with the owner. Never silently follow a branch or change historical M1 instructions.

## Migration constraints from Panda

- Bamboo requires CMake 3.31 for both package consumption and standalone tests. At M2.2 and M2.3 check consumer prerequisites, CI and documentation against this minimum. Preserve the original M1 baseline.

- Inspect `cmake/Targets.cmake`, `CompilerWarnings.cmake` and `Formatting.cmake` at the selected baseline. Keep C++ standard, module scanning, MSVC large-object support, analyzer and sanitizer choices in Panda. Map Panda's existing STL checks to the project-wide `stl-hardening` feature after verifying parity. Verify C++ options on mixed-language targets by inspecting C++ and CUDA commands separately.
- The current format implementation records global groups by source directory. Isolate registrations by consumer as well as directory. Finalizing either project must leave the other's files and targets untouched. Keep Panda's public and private headers, including the explicit headers passed by `panda_add_component`. Avoid accidental registration of generated shader headers and downloaded dependencies.
- In M2.2 remove Panda's `format.*` CTest registrations and `format` label from `cmake/Formatting.cmake`. Replace per-directory format targets and `panda_format_checks` with `panda_checks`. Update Panda's quality workflow, contributor commands, `docs/development/quality.md` and `docs/development/testing.md` together. Exercise each project's aggregate target separately to demonstrate isolation.
- Compare `ctest -N` listings before and after migration for the same built quality preset. Only the formatting entries should disappear. Verify that a malformed test source still fails both its normal build and the aggregate check, then restore it and run the existing tests.

## First release

- Export functions through the package CMakeLists. Loading the package alone neither sets flags nor discovers tools. Select features per target. Unknown features fail configuration. Warnings and warnings-as-errors stay private. Check NVCC diagnostics and forwarded host diagnostics separately.
- Provide format checks with independent target names, file sets and configuration files. Keep Panda's `panda_configure_target()` as its option translator. Drip owns its settings.
- Include [C++ and CUDA static analysis](#static-analysis) and [all five sanitizers](#sanitizers). See [GPU test variants](#nvidia-compute-sanitizer) for the separate runtime checks. Keep project targets, sources, dependencies, tests, mocks, presets, CPM bootstrap, formatting policy and CI local. Share [MSVC initialization](#toolchain-setup) through Bamboo. Defer coverage until a second concrete use. Revisit shader generation using M1 evidence. Built-in shaders stay in Panda.

## Acceptance

Run on MSVC and GCC with Panda standalone, then with the M1 consumer resolving Panda and the same package together. Check both dependency declaration orders. Enable warnings-as-errors on one side only, then invert. Inspect compiler commands and exercise a controlled warning. Check that the other project builds unaffected. A bad feature name must fail. A malformed file in each project must fail only its own format target. Verify a clean build with checks disabled and no formatter lookup.

**Current evidence** - reviewed the two local design notes and Panda target helpers. No package or integration result assumed.
