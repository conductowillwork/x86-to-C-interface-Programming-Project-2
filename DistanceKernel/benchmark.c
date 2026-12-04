#include "benchmark.h"

#include "distance.h"

#include <math.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef void (*KernelFunction)(
    size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
);

static bool has_buffers(const DistanceVectors *vectors) {
    return vectors->vector_length > 0 && vectors->x1 != NULL && vectors->x2 != NULL &&
           vectors->y1 != NULL && vectors->y2 != NULL && vectors->c_distances != NULL &&
           vectors->asm_distances != NULL;
}

/* Only the kernel call lies between the two counter reads. */
static double time_kernel_ms(
    KernelFunction kernel, const DistanceVectors *vectors, float *distances, double counts_per_ms
) {
    LARGE_INTEGER start;
    LARGE_INTEGER stop;
    QueryPerformanceCounter(&start);
    kernel(vectors->vector_length, vectors->x1, vectors->x2, vectors->y1, vectors->y2, distances);
    QueryPerformanceCounter(&stop);
    return (double)(stop.QuadPart - start.QuadPart) / counts_per_ms;
}

bool benchmark_kernels(const DistanceVectors *vectors, BenchmarkResult *result) {
    LARGE_INTEGER frequency;
    if (vectors == NULL || result == NULL || !has_buffers(vectors) ||
        !QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0) {
        return false;
    }
    const double counts_per_ms = (double)frequency.QuadPart / 1000.0;

    for (int run = 0; run < BENCHMARK_WARMUP_RUNS; ++run) {
        calculate_distances_c(vectors->vector_length, vectors->x1, vectors->x2,
                              vectors->y1, vectors->y2, vectors->c_distances);
        calculate_distances_asm(vectors->vector_length, vectors->x1, vectors->x2,
                                vectors->y1, vectors->y2, vectors->asm_distances);
    }

    /* Alternating the first kernel spreads any ordering effect over both. */
    double c_times_ms[BENCHMARK_MEASURED_RUNS];
    double asm_times_ms[BENCHMARK_MEASURED_RUNS];
    for (size_t round = 0; round < BENCHMARK_MEASURED_RUNS; ++round) {
        if (round % 2 == 0) {
            c_times_ms[round] = time_kernel_ms(
                calculate_distances_c, vectors, vectors->c_distances, counts_per_ms);
            asm_times_ms[round] = time_kernel_ms(
                calculate_distances_asm, vectors, vectors->asm_distances, counts_per_ms);
        } else {
            asm_times_ms[round] = time_kernel_ms(
                calculate_distances_asm, vectors, vectors->asm_distances, counts_per_ms);
            c_times_ms[round] = time_kernel_ms(
                calculate_distances_c, vectors, vectors->c_distances, counts_per_ms);
        }
    }

    *result = (BenchmarkResult){0};
    result->c_timing = summarize_timings(c_times_ms, BENCHMARK_MEASURED_RUNS);
    result->asm_timing = summarize_timings(asm_times_ms, BENCHMARK_MEASURED_RUNS);
    result->has_speedup = calculate_speedup(
        result->c_timing.mean_ms, result->asm_timing.mean_ms, &result->speedup);
    result->has_time_reduction = calculate_time_reduction(
        result->c_timing.mean_ms, result->asm_timing.mean_ms, &result->time_reduction_percent);
    return true;
}

TimingSummary summarize_timings(const double *elapsed_times_ms, size_t run_count) {
    TimingSummary summary = {0};
    if (elapsed_times_ms == NULL || run_count == 0) {
        return summary;
    }

    double sum = 0.0;
    summary.minimum_ms = elapsed_times_ms[0];
    summary.maximum_ms = elapsed_times_ms[0];
    for (size_t i = 0; i < run_count; ++i) {
        sum += elapsed_times_ms[i];
        summary.minimum_ms = fmin(summary.minimum_ms, elapsed_times_ms[i]);
        summary.maximum_ms = fmax(summary.maximum_ms, elapsed_times_ms[i]);
    }
    summary.mean_ms = sum / (double)run_count;

    double squared_deviation_sum = 0.0;
    for (size_t i = 0; i < run_count; ++i) {
        const double deviation = elapsed_times_ms[i] - summary.mean_ms;
        squared_deviation_sum += deviation * deviation;
    }
    summary.standard_deviation_ms = sqrt(squared_deviation_sum / (double)run_count);
    summary.run_count = run_count;
    return summary;
}

bool calculate_speedup(double c_mean_ms, double asm_mean_ms, double *speedup) {
    if (speedup == NULL || !(asm_mean_ms > 0.0)) {
        return false;
    }
    *speedup = c_mean_ms / asm_mean_ms;
    return true;
}

bool calculate_time_reduction(double c_mean_ms, double asm_mean_ms, double *reduction_percent) {
    if (reduction_percent == NULL || !(c_mean_ms > 0.0)) {
        return false;
    }
    *reduction_percent = (c_mean_ms - asm_mean_ms) / c_mean_ms * 100.0;
    return true;
}
