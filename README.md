# LBYARCH x86-to-C Interface Programming Project

## Members

- Thaeron Conducto
- Qinpei Lu

## About

This program computes the distance between pairs of points stored in vectors. Point i of the first set is (X1[i], Y1[i]) and point i of the second set is (X2[i], Y2[i]). Each distance is stored in Z:

```
Z[i] = sqrt((X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2)
```

n is the length of the vectors, and X1, X2, Y1, Y2 and Z all hold single-precision floats. We wrote the same kernel twice, once in C and once in x86-64 assembly, plus a C main program that calls both and compares their results.

Using the example from the specs:

| i | X1 | X2 | Y1 | Y2 | Z |
| --- | --- | --- | --- | --- | --- |
| 0 | 1.5 | 3.0 | 4.0 | 2.0 | 2.5 |
| 1 | 4.0 | 2.5 | 3.0 | 2.5 | 1.58113883 |
| 2 | 3.5 | 2.5 | 3.5 | 1.0 | 2.692582404 |
| 3 | 2.0 | 1.0 | 3.0 | 1.5 | 1.802775638 |

## C kernel

`calculate_distances_c` in `DistanceKernel/distance_c.c` goes through each element, gets dx and dy, squares them, adds them and takes the square root with `sqrtf`.

## x86-64 kernel

`calculate_distances_asm` in `DistanceKernel/distance_asm.asm` is written in NASM syntax (the assembler that comes with SASM) and follows the Windows x64 calling convention. The first four arguments come in through registers. Y2 and Z are the 5th and 6th arguments, so they are read from the stack, past the return address and the 32-byte shadow space.

| Argument | Where it is |
| --- | --- |
| n | rcx |
| X1 | rdx |
| X2 | r8 |
| Y1 | r9 |
| Y2 | [rsp+28h] |
| Z | [rsp+30h] |

The calculation uses scalar SIMD floating-point instructions on xmm0 and xmm1. This is the loop body for one element:

```asm
movss  xmm0, dword [r8 + rax*4]    ; X2[i]
subss  xmm0, dword [rdx + rax*4]   ; dx = X2[i] - X1[i]
movss  xmm1, dword [r10 + rax*4]   ; Y2[i]
subss  xmm1, dword [r9 + rax*4]    ; dy = Y2[i] - Y1[i]
mulss  xmm0, xmm0                  ; dx^2
mulss  xmm1, xmm1                  ; dy^2
addss  xmm0, xmm1                  ; dx^2 + dy^2
sqrtss xmm0, xmm0                  ; square root
movss  dword [r11 + rax*4], xmm0   ; store Z[i]
```

rax holds the index i. Each float is 4 bytes, so element i is at the base address plus rax*4. If n is 0, the function returns without touching any of the vectors.

## Main program

`main.c` does the following:

1. Runs the example above through both kernels and prints Z from each one next to the expected answer.
2. Checks both kernels against known answers. Besides the example, these include equal points, horizontal and vertical distances, negative coordinates, n = 1 and n = 0.
3. For n = 2^20, 2^24 and 2^30, it:
   - allocates X1, X2, Y1, Y2 and a separate Z for each kernel on the heap
   - fills the inputs with random values between -1000 and 1000 using `srand(42)`, so both kernels work on the same data
   - runs each kernel 30 times, timing only the kernel call with `QueryPerformanceCounter`, and prints the average time in milliseconds
   - prints the first 10 elements of Z for the C and x86-64 versions
   - compares every element of the x86-64 output with the C output and prints whether the x86-64 output is correct

The C output is the answer key for the x86-64 version. Two values are counted as a match if they are within 1e-5 + 1e-6 × |C value| of each other, so tiny rounding differences don't fail the check.

At n = 2^30 the six vectors take up 24 GiB. If the computer doesn't have that much free memory, the program uses n = 2^29 (12 GiB) or n = 2^28 (6 GiB) instead and prints a note explaining why. If even 2^28 doesn't fit, it skips that case and prints an error.

## Building and running

You need:

- Visual Studio 2022 with the "Desktop development with C++" workload
- SASM, installed in its default folder. The project assembles `distance_asm.asm` with the NASM that comes with it, `C:\Program Files (x86)\SASM\NASM\nasm.exe`. If SASM is somewhere else, change `NasmPath` in `DistanceKernel/DistanceKernel.vcxproj`.

1. Open `DistanceKernel.sln`.
2. Set the configuration to Release and the platform to x64.
3. Build the solution and run it with Ctrl+F5.

## Files

| File | What it has |
| --- | --- |
| `DistanceKernel/distance.h` | declarations for both kernels |
| `DistanceKernel/distance_c.c` | C kernel |
| `DistanceKernel/distance_asm.asm` | x86-64 kernel |
| `DistanceKernel/main.c` | main program |
| `DistanceKernel/vectors.c` | allocates and fills the vectors |
| `DistanceKernel/benchmark.c` | times the kernels |
| `DistanceKernel/verification.c` | correctness checks |
| `DistanceKernel/output.c` | prints the results |
| `tests/distance_tests.c` | small standalone test for both kernels |
