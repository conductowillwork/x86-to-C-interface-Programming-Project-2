# Performance analysis

T10 and T11 · Qinpei Lu · Pending an integrated Windows build and successful correctness checks.

## Recording a run

1. Build **Release | x64** from a clean checkout and close other heavy programs.
2. Run `x64\Release\DistanceKernel.exe` and keep the complete output for the screenshots.
3. Use results only if the overall status is PASS. Copy the printed CSV rows into
   [benchmark_results.csv](benchmark_results.csv) below its header.
4. Record the run conditions below and copy the means and ratios into the README table.

## Run conditions

Record the CPU, installed and available RAM, Windows version, Visual Studio, MSVC and
MASM versions, and the effective flags (C17, `/W4`, `/fp:strict`, `/O2`). Also record the
instructions seen in `distance_c.cod`, the timer, the seed, the warm-ups and the measured
runs. If the program reduced the largest size, copy its stated reason.

## Observations

Add one row per actual size to [benchmark_results.csv](benchmark_results.csv).
Report elapsed times in milliseconds and use population standard deviations.
Compute speedup as C mean divided by assembly mean and percent reduction as
100 × (C mean − assembly mean) / C mean. Leave ratios undefined for zero denominators.
Report failed checks explicitly and exclude failed runs from performance conclusions.

## Interpretation

Compare the measured means and variation across sizes. Separate observations
from possible explanations such as compiler optimizations or memory bandwidth.
Summarize the findings in the README.
