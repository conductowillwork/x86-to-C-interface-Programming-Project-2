# Performance analysis

T10 and T11 · Qinpei Lu · Pending an integrated build and successful correctness checks.

## Run conditions

Record the CPU, available RAM, OS, MSVC and MASM versions, effective flags,
generated-code inspection, timer, seed, warm-ups and measured runs. Explain
any reduction in the largest vector size.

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
