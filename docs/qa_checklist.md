# Final checks

T14 · Thaeron Conducto and Qinpei Lu · Pending integration and submission evidence.

## Build and behavior

- [ ] Build the complete solution from a clean checkout on Windows x64.
- [ ] Verify argument passing, register preservation and zero-length behavior.
- [ ] Inspect the scalar C loop and confirm that scalar XMM instructions compute each distance.
- [ ] Confirm identical inputs, allocation failure handling and cleanup.
- [ ] Check both kernels against the official four-point example and deterministic cases.
- [ ] Reject nonfinite values and report mismatches across every output element.

## Measurements

- [ ] Run both kernels at 2^20 and 2^24 and at 2^30 or a documented safe fallback.
- [ ] Time only the kernel calls, with 30 runs each, and report the average.
- [ ] Show the first ten elements of Z for both kernels and the correctness check per size.
- [ ] Record hardware, actual tool settings, measured times and comparative analysis.

## Submission

- [ ] Preserve the first assigned specification screenshots. Publish only with permission.
- [ ] Include both members' names and both correctness screenshots in the README.
- [ ] Link the 5–10 minute video showing source, compilation and execution of both versions.
- [ ] Include the complete portable Visual Studio project and verify instructor access.
- [ ] Confirm the leader and partner roles and communicate the assignment requirements.
- [ ] Have the leader submit the repository link and the partner check the partner-grade task.
- [ ] Submit the peer evaluation.
