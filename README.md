# LBYARCH | Distance between corresponding points

**Group members** · Thaeron Conducto and Qinpei Lu

Both kernels, the checks and the benchmark program are implemented. The Windows
build, measured results, output screenshots and demonstration video are pending.
No measurements are reported yet.

## Calculation

For each index `i` from 0 through `n - 1`, both kernels compute

```text
Z[i] = sqrt((X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2)
```

Every input and output is a single-precision `float`. Each index gives one distance
between the points `(X1[i], Y1[i])` and `(X2[i], Y2[i])`. For the official example,
`X1 = [1.5, 4.0, 3.5, 2.0]`, `X2 = [3.0, 2.5, 2.5, 1.0]`, `Y1 = [4.0, 3.0, 3.5, 3.0]`
and `Y2 = [2.0, 2.5, 1.0, 1.5]` give `Z ≈ [2.5, 1.58113883, 2.692582404, 1.802775638]`.

## Implementation

Both kernels share one interface in [`distance.h`](DistanceKernel/distance.h):

```c
void calculate_distances_c(size_t vector_length, const float *x1, const float *x2,
                           const float *y1, const float *y2, float *distances);
void calculate_distances_asm(size_t vector_length, const float *x1, const float *x2,
                             const float *y1, const float *y2, float *distances);
```

**C kernel** ([`distance_c.c`](DistanceKernel/distance_c.c)). A loop computes
`dx` and `dy` once, squares each, adds them and calls `sqrtf`. `#pragma loop(no_vector)`
keeps MSVC from vectorizing the loop, so both kernels process one element at a time.

**x86-64 kernel** ([`distance_asm.asm`](DistanceKernel/distance_asm.asm)). A MASM leaf
function performs the calculation with scalar SIMD instructions on the low 32 bits of XMM
registers. It changes no nonvolatile register and leaves `rsp` unchanged.

| Register | Role under the Windows x64 calling convention |
|---|---|
| `rcx` | `vector_length`, the loop limit |
| `rdx`, `r8`, `r9` | `x1`, `x2`, `y1` |
| `r10` | `y2`, loaded from `[rsp + 28h]` |
| `r11` | `distances`, loaded from `[rsp + 30h]` |
| `rax` | index `i`, scaled by 4 bytes per float in each address |
| `xmm0`, `xmm1` | `dx` and `dy`, then the squared terms; `xmm0` ends with the distance |

Per element, `movss` loads, `subss` forms `dx` and `dy`, `mulss` squares them, `addss`
adds them, `sqrtss` takes the root and `movss` stores `distances[i]`. A zero length returns
before any memory access.

**Program** ([`main.c`](DistanceKernel/main.c)). The program first checks both kernels
against fixed answers. These cases are the official example, equal points, horizontal,
vertical and negative-coordinate diagonal pairs, a single point with guard values, and a
zero-length call. For each vector size it then allocates the vectors, fills the inputs once,
times both kernels on the same arrays and compares every x86-64 output with the C output.
Finally it prints the results and a summary.

| Module | Responsibility |
|---|---|
| [`vectors`](DistanceKernel/vectors.c) | Memory checks, heap allocation, seeded inputs and cleanup |
| [`benchmark`](DistanceKernel/benchmark.c) | Warm-ups, timed runs and timing statistics |
| [`verification`](DistanceKernel/verification.c) | Fixed-answer checks and full-vector comparison |
| [`output`](DistanceKernel/output.c) | Distances, checks, timings, summary and CSV rows |

## Build and run on Windows x64

Install Visual Studio 2022 with **Desktop development with C++**. That workload includes
MSVC v143 x64 tools with MASM and a Windows SDK. Open `DistanceKernel.sln`, select
**Release | x64**, build the solution and choose **Debug > Start Without Debugging**.
From the repository root in an x64 Native Tools Command Prompt, the equivalent is

```bat
msbuild DistanceKernel.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64
.\x64\Release\DistanceKernel.exe
echo %ERRORLEVEL%
```

The program exits with status 0 only if every check passes and every size runs.
The project uses C17, `/W4`, `/fp:strict` and, in Release, `/O2`. Release also writes
`DistanceKernel\x64\Release\distance_c.cod`, a listing in which the C loop's generated
instructions can be inspected.

The three test programs build separately, each with its own `main`, from an
x64 Native Tools Command Prompt at the repository root:

```bat
ml64 /c DistanceKernel\distance_asm.asm
cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\distance_tests.c DistanceKernel\distance_c.c DistanceKernel\verification.c distance_asm.obj
cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\vectors_tests.c DistanceKernel\vectors.c
cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\benchmark_tests.c DistanceKernel\benchmark.c DistanceKernel\vectors.c
distance_tests.exe && vectors_tests.exe && benchmark_tests.exe
```

## Benchmark method

- **Inputs.** Four input vectors are filled independently with uniform coordinates in
  [-1000, 1000) from seed 42. The generator is SplitMix64, so the inputs are the same with
  any compiler. Both kernels read the same arrays, and each writes its own output vector.
- **Timing.** `QueryPerformanceCounter` brackets each full-vector kernel call and nothing
  else. Allocation, initialization, checks and printing are outside the timed interval.
  Each kernel gets 3 untimed warm-ups and then 30 timed runs per size. The kernel that
  starts each round alternates. The program uses one thread.
- **Statistics.** The program reports the mean, minimum, maximum and population standard
  deviation in milliseconds. It also reports `C mean / x86-64 mean` and
  `(C mean - x86-64 mean) / C mean * 100`.
- **Correctness.** All `n` x86-64 outputs are compared with C. A value matches if
  `|x86-64 - C| <= 1e-5 + 1e-6 * |C|`, and any NaN or infinity counts as a mismatch.
- **Sizes and memory.** The target sizes are 2^20, 2^24 and 2^30. Six vectors need 24 MiB,
  384 MiB and 24 GiB. A size runs only if it fits in 90% of the physical memory that
  Windows reports as available, which avoids paging. If 2^30 does not fit, the program
  tries 2^29 and then smaller sizes down to 2^25. It prints the tested size and the reason
  for the reduction. Any reduction will be recorded below.

## Results

Benchmark environment: CPU, RAM, Windows version, Visual Studio, MSVC and MASM versions
are pending.

| Target size | Tested size | Runs per kernel | C mean (ms) | x86-64 mean (ms) | C / x86-64 | Correctness |
|---|---|---|---|---|---|---|
| 2^20 | Pending | Pending | Pending | Pending | Pending | Pending |
| 2^24 | Pending | Pending | Pending | Pending | Pending | Pending |
| 2^30 | Pending | Pending | Pending | Pending | Pending | Pending |

The program ends by printing CSV rows for
[`results/benchmark_results.csv`](results/benchmark_results.csv).

**Analysis.** Pending measured results. See [`results/analysis.md`](results/analysis.md).

## Correctness evidence and demonstration

- C output and correctness check screenshot: pending.
- x86-64 output and correctness check screenshot: pending.
- 5–10 minute demonstration video: pending. See the [outline](docs/demo.md).

See the [QA checklist](docs/qa_checklist.md) for the remaining checks.

## Responsibilities

| Member | Work |
|---|---|
| Thaeron Conducto | C kernel, x86-64 kernel, verification and distance tests |
| Qinpei Lu | Project setup, vectors, main program, benchmarking, output, vector and benchmark tests, measurements and analysis |
| Both | Kernel interface, documentation, video and final checks |
