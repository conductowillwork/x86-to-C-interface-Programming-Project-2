# Demonstration outline

T13 · Thaeron Conducto and Qinpei Lu · Pending the integrated Windows build and verified runs.

Aim for 5–10 minutes. Record the actual source, compilation and execution of both kernels.

1. Introduce the coordinate pairs and explain the shared C interface.
2. Trace the C calculation and the scalar single-precision XMM calculation. Show how
   arguments reach the assembly function under the Windows x64 calling convention.
3. Rebuild Release x64 in Visual Studio and run the program. Show independent sample
   checks and the first ten distances from each version.
4. Explain the full-vector comparison, measured times and any change to the largest size.

Link the recording in the README and check instructor access.
