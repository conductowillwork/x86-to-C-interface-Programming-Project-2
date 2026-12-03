# LBYARCH | Distance between corresponding points

**Team** · Thaeron Conducto and Qinpei Lu

**Scaffold only.** The application prints `Project scaffold only` and exits with a
failure status. The kernels, checks and benchmarks are pending. No measurements
are available.

## Calculation

For each index from 0 through `n - 1`, the two implementations will compute

```text
Z[i] = sqrt((X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2)
```

Each element is a single-precision float. The C kernel will use `sqrtf`.
The Windows x64 assembly kernel must perform the arithmetic in XMM registers
with scalar single-precision instructions. Both versions will read the same inputs.

## Build and run on Windows x64

Install Visual Studio 2022 with **Desktop development with C++**, MSVC v143 x64
tools (including MASM) and a Windows SDK. Open `DistanceKernel.sln`, select
**Release | x64**, build the solution and run without debugging. Alternatively,
from the repository root in an x64 Native Tools Command Prompt, use

```bat
msbuild DistanceKernel.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64
.\x64\Release\DistanceKernel.exe
echo %ERRORLEVEL%
```

The scaffold should build and the program should exit nonzero. Windows build
verification is pending. The project requests C17, `/W4`, `/fp:strict` and
Release `/O2`. Disable loop vectorization for the future C kernel and inspect
the generated instructions before timing. Test placeholders are outside the
application project.

## Responsibilities

| Member | Work |
|---|---|
| Thaeron Conducto | T03 C kernel, T04 assembly kernel, T08 verification and distance tests |
| Qinpei Lu | T01 build, T05 vectors, T06 main, T07 timing, T09 output, T10 runs, T11 analysis and vector and timing tests |
| Both | T02 kernel interface, T12 documentation, T13 video and T14 final checks |

## Benchmark plan and results

Plan for one thread, seed 42, 3 untimed warm-ups and 30 measured calls per
kernel per size. Alternate the starting kernel and time only the calls with
QueryPerformanceCounter. Six float buffers at 2^30 elements require 24 GiB
before overhead. Record the actual size and reason if the largest size is unsafe.

CPU, RAM, OS, tool versions, effective build settings and tested sizes are pending.

| Target size | Actual size | Runs per kernel | C mean (ms) | ASM mean (ms) | C / ASM | Correctness |
|---|---|---|---|---|---|---|
| 2^20 | Pending | Pending | Pending | Pending | Pending | Pending |
| 2^24 | Pending | Pending | Pending | Pending | Pending | Pending |
| 2^30 | Pending | Pending | Pending | Pending | Pending | Pending |

**Comparative analysis** · Pending verified [measurements](results/benchmark_results.csv).
Summarize the [analysis](results/analysis.md) here after the runs.

## Correctness and demonstration

Check both versions against the four-point example and deterministic cases.
Compare every assembly output with C, rejecting nonfinite values. The allowed
absolute error is `1e-5f + 1e-6f * fabsf(expected)`.

- C output and correctness screenshot — pending.
- Assembly output and correctness screenshot — pending.
- Accessible 5–10 minute demonstration link — pending.

See the [demo outline](docs/demo.md) and [QA checklist](docs/qa_checklist.md).
