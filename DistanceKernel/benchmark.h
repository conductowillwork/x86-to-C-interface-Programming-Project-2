#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "vectors.h"

#include <stdbool.h>
#include <stddef.h>

#define BENCHMARK_WARMUP_RUNS 3
#define BENCHMARK_MEASURED_RUNS 30

/* Elapsed kernel times in milliseconds. The deviation is the population form. */
typedef struct {
    size_t run_count;
    double mean_ms;
    double minimum_ms;
    double maximum_ms;
    double standard_deviation_ms;
} TimingSummary;

typedef struct {
    TimingSummary c_timing;
    TimingSummary asm_timing;
    bool has_speedup;               /* false when the x86-64 mean is zero */
    double speedup;                 /* C mean / x86-64 mean */
    bool has_time_reduction;        /* false when the C mean is zero */
    double time_reduction_percent;  /* (C mean - x86-64 mean) / C mean * 100 */
} BenchmarkResult;

/*
 * Times calculate_distances_c into vectors->c_distances and
 * calculate_distances_asm into vectors->asm_distances on the same inputs.
 * Each kernel first runs BENCHMARK_WARMUP_RUNS untimed calls, then
 * BENCHMARK_MEASURED_RUNS timed rounds. Even rounds start with C and odd
 * rounds with x86-64. QueryPerformanceCounter brackets each call alone.
 *
 * Returns false without calling a kernel if an argument or buffer is missing,
 * the length is zero or the performance counter is unavailable. The outputs
 * hold each kernel's last result for the caller to verify.
 */
bool benchmark_kernels(const DistanceVectors *vectors, BenchmarkResult *result);

/* Mean, extremes and population deviation. A zero count gives an all-zero summary. */
TimingSummary summarize_timings(const double *elapsed_times_ms, size_t run_count);

/* Each returns false, leaving the output unchanged, when its denominator is not positive. */
bool calculate_speedup(double c_mean_ms, double asm_mean_ms, double *speedup);
bool calculate_time_reduction(double c_mean_ms, double asm_mean_ms, double *reduction_percent);

#endif
