# Final checks

T14 · Thaeron Conducto and Qinpei Lu · Pending integration and submission evidence.

## Build and behavior

- [ ] Build the complete solution from a clean checkout on Windows x64.
- [ ] Verify argument passing, register preservation and zero-length behavior.
- [ ] Inspect the scalar C loop and confirm that scalar XMM instructions compute each distance.
- [ ] Confirm identical inputs, safe allocation, overflow handling and cleanup on failure.
- [ ] Check both kernels against the official four-point example and deterministic cases.
- [ ] Reject nonfinite values and report mismatches across every output element.
- [ ] Build and pass `distance_tests`, `vectors_tests` and `benchmark_tests` on Windows x64.

## Measurements

- [ ] Run both kernels at 2^20 and 2^24 and at 2^30 or a documented safe fallback.
- [ ] Time only the full kernel calls with 3 warm-ups and at least 30 measured runs each.
- [ ] Show both sets of first ten outputs, full comparison status and run settings per size.
- [ ] Check means, extrema, population standard deviations, speedup and reduction.
- [ ] Record hardware, actual tool settings, measured times and comparative analysis.

## Submission

- [ ] Preserve the first assigned specification screenshots. Publish only with permission.
- [ ] Include both members' names and both correctness screenshots in the README.
- [ ] Link the 5–10 minute video showing source, compilation and execution of both versions.
- [ ] Include the complete portable Visual Studio project and verify instructor access.
- [ ] Confirm the leader and partner roles and communicate the assignment requirements.
- [ ] Have the leader submit the repository link and the partner check the partner-grade task.
- [ ] Submit the peer evaluation.
