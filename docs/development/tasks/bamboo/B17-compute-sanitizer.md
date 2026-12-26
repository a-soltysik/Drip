# B17 NVIDIA Compute Sanitizer

[Task queue](../bamboo-implementation.md) · [Approved feature contract](../shared-cmake.md#nvidia-compute-sanitizer) · [Test design](../bamboo-tests.md)

**Handoff draft.** Execution depends on acceptance of B04 and B02 and implementation authorization.

Register the four approved target-only CUDA diagnostics from the contract. For each selected tool add one CTest test for the full executable named `<target>.<tool>`, with exactly the two approved labels. Invoke Compute Sanitizer directly at test time and use a nonzero diagnostic exit code distinct from skip codes.

- Without hardware, list a fixture with three ordinary tests and two diagnostics. Compare counts and names under the approved filters and verify the feature-off fixture retains just the ordinary tests.
- On a GPU host, run the clean control, a case with a tool finding where the executable succeeds, and an ordinary assertion failure. Verify `ctest --rerun-failed` retries only the failing variant and runs the full binary.
- Record the actual Compute Sanitizer version, device and outcomes. Keep hardware evidence separate from B03.

Record the tool versions, commands and observed results with the acceptance evidence.
