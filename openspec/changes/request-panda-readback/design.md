# Panda task P1 - Asynchronous GPU buffer readback

Implement this task in the **Panda repository**. This file is a self-contained assignment from the owner. Work independently of Drip. Do not edit Drip, change its dependency pin, publish a release or commit changes. Follow Panda's current AGENTS.md, workflow, conventions, tests, quality policy and applicable local skills. Preserve unrelated work. Report the starting branch and SHA. The source review used Panda dev `48c4f60e29f3e8681c93c70f36d47a9e5b6da9ff`. Adapt file locations to the current checkout without changing the contract below.

## Deliverable

Add a public, asynchronous byte-range snapshot of an Engine buffer to **Panda::Core**. A headless C++ consumer must be able to upload or compute values, queue a copy, continue using the source, then obtain the earlier bytes. Support several outstanding requests on one Engine, including overlapping ranges of the same source, and consumption in any order. Independent requests are essential for the existing two-cycle CUDA handoff test.

The feature must work without a window, offscreen render, image, CUDA, Tools or test support. CUDA is only an optional producer in one system test. No native handle exposure, file output, typed data interpretation, particle types, GPU algorithm library, new dependency or change to image readback semantics.

## Public contract

Add the following to namespace `panda::submission` under `include/core/panda/submission/`. These are signature requirements. Follow project conventions for attributes, includes, ownership and Doxygen.

```cpp
// SubmissionManager.hpp
auto beginBufferReadback(const resources::BufferRange& source) const
    -> Result<BufferReadbackRequest>;

// BufferReadbackRequest.hpp - public operations of a move-only request
auto getCompletionPoint() const -> CompletionPoint;
auto tryRead() -> Result<std::optional<std::vector<std::byte>>>;
```

- Only a successful begin produces a request. Provide noexcept moves and nonblocking destruction. No public raw mapping, default construction, copying or additional blocking overload. Use the existing manager's pollCompletion and waitCompletion with the copy point.
- Accept only a valid buffer from this Engine with `BufferUsage::TransferSource`. Interpret offsetBytes and sizeBytes in bytes. Support a nonzero arbitrary range, including offset 3 and length 257. Shader binding alignment does not apply. Check offset <= logical size and length <= logical size - offset before any narrowing or allocation. Never expose padding. Return InvalidArgument for bad ranges, empty/foreign buffers or missing usage. Use ResourcesInUse while an external API owns a valid source. Do not consume a handoff token or infer a missing acquire.
- Capture writes already submitted on this Engine before the copy. A staged but unsubmitted upload is not a producer. Never flush another caller's batch implicitly. Subsequent submitted writes must not alter an earlier snapshot. The copy's completion point belongs to the source Engine. No caller-supplied producer token is required. Calls on the Engine remain serialized.
- `tryRead()` never waits. Pending returns success with an empty optional. Ready returns exactly the requested bytes in an owning vector once. Further reads and reads on a moved-from request return InvalidArgument safely. Transfer outstanding state on move. Moving over an unread request abandons its old result safely. A wait timeout or pending poll does not consume a request. Propagate backend errors with context. Never report failed work as pending or return partial data. Use existing allocation and device-loss policies.
- An unread request borrows the Engine. Document the lifetime and follow existing Engine shutdown invariants. Moving the Engine must preserve requests. Returned vectors are independent of the request, source and Engine. Discarding an unread request must neither wait nor invalidate other requests. Reclaim abandoned resources at completion through normal collection and shutdown, including when there are no later readbacks.

## Implementation boundaries

1. Start with `src/core/SubmissionManager.cpp`, `src/core/vulkan/SubmissionQueue.hpp`, the upload and compute in-flight retention paths, `src/core/vulkan/resources/BufferResource.cpp` and `src/core/OffscreenRenderer.cpp`. Reuse `BufferResource::createReadback`, mapping and invalidation helpers where applicable. Use the image request as a lifecycle reference. Its one-pending-request limit must not apply here or couple the two APIs.
2. Use the Engine queue and timeline, not a second queue or private fence protocol. Keep source ownership, staging and submitted command resources alive through completion even if the caller drops every handle. Keep unread bytes available after ordinary completion collection. Prepare bookkeeping before queue acceptance. On rejected submission release unpublished resources, issue no point and leave other requests intact. No queue/device idle or per-request host wait in begin, poll or destruction.
3. Audit dependencies in both directions. Prior upload writes, shader writes and a queued external acquire must be visible to the transfer read. The transfer read must finish before later writes or external release reuse that range. Make transfer writes visible to host reads, wait for confirmed completion before CPU access and invalidate noncoherent mapped memory correctly. Verify actual stage/access masks, queue-family ownership and noncoherent atom handling. Submission order alone is insufficient.
4. Choose private class layout, storage and helper names locally. Prefer existing retention machinery. Avoid a new scheduler, generic readback framework or persistent allocation pool. Support multiple in-flight copies subject to real resource limits. Do not impose a one- or two-slot API limit.

## Tests and acceptance

Use the existing test organization. Every test must assert the returned contents or error and relevant lifetime behavior. Use controlled stub completion for deterministic pending and timeout checks. Hardware can finish immediately. Use bounded waits for system tests and report unsupported prerequisites as skipped.

| Area | Required proof |
| --- | --- |
| Public API | Compile the new header independently and exercise the API from a Core-only consumer using public includes. Assert move-only traits. Reject zero size, past-end, overflow-sized length, missing usage, empty handle and a foreign Engine on the same GPU. Accept a range ending exactly at the logical end. |
| Lifetime | Check pending -> ready -> consumed, moved-from calls, move assignment over a pending request, Engine move, timeout then success, early source release, abandonment, cleanup after completion and shutdown. Test rejected submission and a subsequent valid request. No stale point, leaks or unintended waits. |
| Multiple snapshots | Submit pattern A -> copy A -> overwrite with B -> copy B on overlapping ranges, with no intermediate host wait. Receive B before A and verify both byte sequences. Include a third independent request and abandon one without losing the others. |
| Upload | Migrate `tests/cases/system/Upload.cpp` to the public API. Preserve all existing byte checks, especially 257 bytes at offset 3. |
| Compute | In `tests/cases/system/ComputeRendering.cpp`, enable TransferSource for the appropriate fixture. Use the existing compute_write.comp to write (0,1,0,1). Read and verify four floats directly without drawing or waiting for the producer on the CPU. Keep the existing rendered-pixel assertion as independent coverage. |
| External CUDA | Migrate `tests/cases/system/ExternalBufferHandoff.cpp`. Reject reads between release and acquire. After each accepted acquire submit a separate readback before the next overwrite. Keep both requests outstanding. Preserve both reversed-tag expectations and the absence of an intermediate CPU wait. Do not simulate a missing external signal by hanging a real queue. |
| Regression | Check image readback still works with its existing limit. Exercise coexistence of an image request and a buffer request. Run Vulkan validation where available, including synchronization checks. |

Search for all users of `tests/cases/system/VulkanBufferReadback.*`. Remove that private test helper once fully replaced and clean its source/header entries in the system CMake file. Remove internal include privileges only where no longer needed. Keep unrelated test coverage and test names. Register new sources and headers with Core, tests and API documentation. Update the ownership and transfer guarantees in `docs/design/contracts/resources.md` and `compute.md`, the API usage example and affected functional documentation according to Panda conventions. Show begin, bounded wait, timeout handling and one successful read in a minimal headless example.

## Verification and return message

Use Panda's current prescribed presets and scripts. Follow its local build scheduling rules. Run Windows/MSVC and Linux/GCC checks, Core without CUDA, the relevant unit and integration suites, `panda_system_upload`, `panda_system_compute`, offscreen regression tests and `panda_system_external_buffer_handoff` on a compatible GPU. Run the required documentation checker and quality checks. Record actual commands, exit codes, hardware, driver, validation output, skipped cases and blocking failures. Distinguish stub tests, software Vulkan, hardware Vulkan and CUDA interop.

Return the changed files, final signatures, a short consumer snippet, test results and outstanding risks. State whether another project can use the feature from a published or committed revision. An uncommitted working tree has no new dependency pin. Do not update any downstream consumer. If a public contract or dependency change beyond this task is necessary, describe the blocker and options for the owner before changing scope.
