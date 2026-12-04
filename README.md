# LBYARCH | Distance between corresponding points

**Group members** · Thaeron Conducto and Qinpei Lu

## Task

Both kernels compute, for each `i` from 0 to `n - 1`,

```text
Z[i] = sqrt((X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2)
```

`n` is an integer and `X1`, `X2`, `Y1`, `Y2` and `Z` are single-precision `float` vectors.

## Implementation

- **C kernel** ([`distance_c.c`](DistanceKernel/distance_c.c)) computes `dx` and `dy`,
  squares them, adds them and takes `sqrtf`.
- **x86-64 kernel** ([`distance_asm.asm`](DistanceKernel/distance_asm.asm)) does the same
  with scalar SIMD registers and instructions. For each element, `movss` loads the
  coordinates into `xmm0` and `xmm1`. `subss` gives `dx` and `dy`, `mulss` squares them,
  `addss` adds them, `sqrtss` takes the square root, and `movss` stores `Z[i]`. Under the
  Windows x64 calling convention, `n`, `X1`, `X2` and `Y1` arrive in `rcx`, `rdx`, `r8` and
  `r9`. `Y2` and `Z` are read from the stack at `[rsp + 28h]` and `[rsp + 30h]`.
- **C main program** ([`main.c`](DistanceKernel/main.c)):
  1. Runs the official example through both kernels and checks them against known answers.
  2. For `n` = 2^20, 2^24 and 2^30, fills the vectors with random values in [-1000, 1000]
     (`srand(42)`). Both kernels get the same inputs.
  3. Times only the kernel calls with `QueryPerformanceCounter`, 30 runs per kernel, and
     prints the average.
  4. Prints the first ten elements of Z from both kernels.
  5. Checks every x86-64 output element against the C output (the answer key) and prints
     whether the x86-64 output is correct.

The six vectors need 24 GiB at 2^30. If that much memory is not free, the program tries
2^29 (12 GiB), then 2^28 (6 GiB), and reports the fallback. If even 2^28 does not fit,
the program reports that the largest case was skipped and exits with an error.

## Build and run

1. Install Visual Studio 2022 with **Desktop development with C++**. This includes MASM.
2. Open `DistanceKernel.sln`.
3. Select **Release** and **x64**.
4. Choose **Debug > Start Without Debugging** (Ctrl+F5).

## Execution times

Machine: pending (CPU, RAM, Windows version).

| n | C average (ms) | x86-64 average (ms) | x86-64 correct? |
|---|---|---|---|
| 2^20 | Pending | Pending | Pending |
| 2^24 | Pending | Pending | Pending |
| 2^30 | Pending | Pending | Pending |

**Analysis.** Pending measured results.

## Program output

- C output with correctness check: screenshot pending.
- x86-64 output with correctness check: screenshot pending.

## Video

Pending: 5–10 minute video showing the source code, compilation and execution.
