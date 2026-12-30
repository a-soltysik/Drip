# Project conventions

These conventions apply to Drip source, tests, and examples. Use the checked-in
[clang-format](../../.clang-format) and [clang-tidy](../../.clang-tidy)
configurations for automated style and analysis checks. Apply these conventions
to the code being changed. A concrete correctness or API requirement takes
precedence over a style rule.

## Text and markup

Use English and ASCII in documentation, source comments, and diagram labels.
Use Markdown for structure and Mermaid for diagrams. Use plain quotes, hyphens,
and three periods for ellipses. Use ASCII notation for mathematical expressions.

## Names and declarations

- Use PascalCase for files named after types, such as `Solver.hpp` and
  `Solver.cpp`. Keep conventional file names such as `main.cpp`.
- Access members without `this->` except when the language requires it.
- Use full words in names. Keep established domain names such as CUDA and SPH,
  and use `id` for identifiers, as in `allocationId` and `getId()`.
- Name boolean queries as questions, such as `isValid()` and `hasPendingWork()`.
  Use `get` and `set` for properties and action verbs for operations such as
  `create()`, `submitSteps()`, and `wait()`.
- Write `void reset()` for void functions. Use `typename` for template type parameters.

## Initialization and types

- Use `auto` for locals, including loop variables and declarations in conditions.
  Borrow deliberately with `const auto&` or `auto&`. Specify the type in the
  initializer when it affects the value or satisfies an API, as in
  `const auto width = std::uint32_t {1280};`.
- Use `=` to initialize `auto` locals and prefer braces for constructing values
  and initializing members. Use parentheses when braces would select an
  unintended `initializer_list` overload.
- Use class template argument deduction when the initializer makes the type
  clear. Spell out template arguments when deduction is unavailable or the
  type choice needs to be explicit.
- Keep public data records as aggregates. Give optional members meaningful
  default initializers and leave required members without defaults. Check
  trivial construction and binary layout before changing defaults on shared
  records.
- Use `std::size_t` for host sizes and indices, fixed-width integers for
  defined representations, and pointer-sized types for pointer-derived values.
  Use signed types when negative values are meaningful and match native API
  types at call boundaries. Check range before narrowing.
- Keep constants in the narrowest scope. Prefer `constexpr` for compile-time
  values. Give a local table static storage only when it needs to persist
  across calls.
- Use GLM types directly for vector, matrix, and quaternion math. Use
  `std::array` for fixed collections and raw data.

## Files and interfaces

- Use `#pragma once` for owned headers and target-relative include paths without
  parent-directory components. Keep implementation include paths private.
- Put implementation in the matching `.cpp` or `.cu`. Keep definitions in
  headers when templates or constant evaluation require them. Keep all
  out-of-line member definitions for a type in its matching implementation file.
- Use subsystem namespaces. Reserve `detail` for opaque implementation
  types and internal helpers shared across files. Use an anonymous namespace
  for helpers local to one translation unit.
- Use `struct` for plain data and `class` for encapsulated state and lifetime.
  Put public declarations before private declarations. In each section, group
  static functions first, then constructors and the destructor, then other
  functions. Keep overloads together and separate declaration groups with blank lines.
- Use `std::unique_ptr<Impl>` for exclusive opaque state that must keep a stable
  address across moves. Define its `Impl` in the matching implementation file.
  Use shared ownership only when multiple consumers must extend the lifetime.

## Functions and control flow

- Split longer work at responsibility or phase boundaries.
- Use default arguments for straightforward defaults. Require explicit
  absence when callers must make that choice. Name a separate operation when
  absence expresses a distinct intent.
- Use lambdas for predicates and callbacks. Use regular functions for named helpers.
- Use monadic `std::expected` operations for sequential fallible work when
  the steps have the same recovery path. Use direct branching when recovery
  differs and straightforward loops when order matters.
- Check documented programmer preconditions using project checks that run in
  every build. Return recoverable failures through the result contract of the API.

## Comments and unused results

- Document every public API function with `///`. Describe its contract,
  including units, errors, ownership, lifetime, thread requirements,
  synchronization, and side effects where applicable.
- Use `//` for internal explanations. Omit closing namespace comments.
- Use `std::ignore = expression` with `<tuple>` when discarding a result is
  intentional and safe. Use `[[maybe_unused]]` for an intentionally unused
  declaration. Handle recoverable errors through the API contract.

## Solver and GPU boundaries

- Use SI units and GLM vector types at the public solver boundary. Keep device
  storage and renderer records separate. Verify size, alignment, and offsets
  whenever host, device, or shader code shares a record.
- Use the Drip-owned result and completion types defined by the solver contract.
  Validate input before submitting work. Keep submission, completion, timeout,
  and failure distinguishable. Use RAII and make stream, resource, and borrowed
  data lifetimes explicit.
- Keep numerical method logic in the owning strategy and time advancement in
  the shared loop. Keep rendering and interaction in the optional application.

## Build and verification

- Use native CMake targets and presets. Keep options and dependencies scoped
  to the targets that need them.
  Pin external dependencies to the revisions reviewed for the milestone.
- Format changed source with `clang-format --style=file`. For a check without
  rewriting files, use `clang-format --dry-run --Werror --style=file <files>`.
- Use GoogleTest with CTest for solver tests. Resolve GoogleTest only
  with tests enabled. Verify numerical operations against independent fixtures
  and run CUDA kernel checks on the production kernels with explicit inputs.
- Follow the milestone's acceptance checks and record the actual environment
  and results in its OpenSpec change.
