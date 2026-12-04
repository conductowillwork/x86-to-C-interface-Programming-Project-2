#include "benchmark.h"
#include "distance.h"
#include "vectors.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Build separately from the application's main. This file supplies stand-in
 * kernels that record each call, so do not link distance_c.c or the assembly.
 * From the repository root in an x64 Native Tools Command Prompt, run:
 *
 *   cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\benchmark_tests.c ^
 *       DistanceKernel\benchmark.c DistanceKernel\vectors.c
 *   benchmark_tests.exe
 */

#define EXPECTED_CALLS (2 * (BENCHMARK_WARMUP_RUNS + BENCHMARK_MEASURED_RUNS))

static char call_log[EXPECTED_CALLS + 1];
static size_t call_count;
static const DistanceVectors *expected_vectors;
static bool arguments_match = true;

static void record_call(
    char kernel, size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, const float *distances, const float *expected_output
) {
    if (call_count < EXPECTED_CALLS) {
        call_log[call_count] = kernel;
    }
    ++call_count;
    if (expected_vectors == NULL || vector_length != expected_vectors->vector_length ||
        x1 != expected_vectors->x1 || x2 != expected_vectors->x2 ||
        y1 != expected_vectors->y1 || y2 != expected_vectors->y2 ||
        distances != expected_output) {
        arguments_match = false;
    }
}

void calculate_distances_c(
    size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
) {
    record_call('C', vector_length, x1, x2, y1, y2, distances,
                expected_vectors ? expected_vectors->c_distances : NULL);
}

void calculate_distances_asm(
    size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
) {
    record_call('A', vector_length, x1, x2, y1, y2, distances,
                expected_vectors ? expected_vectors->asm_distances : NULL);
}

static void reset_call_log(const DistanceVectors *vectors) {
    memset(call_log, 0, sizeof(call_log));
    call_count = 0;
    expected_vectors = vectors;
    arguments_match = true;
}

static bool is_close(double actual, double expected) {
    return fabs(actual - expected) <= 1e-12 * fmax(1.0, fabs(expected));
}

static bool test_known_timings(void) {
    const double times_ms[] = {4.0, 1.0, 3.0, 2.0};
    const TimingSummary summary = summarize_timings(times_ms, 4);
    const double single_time_ms = 7.5;
    const TimingSummary single = summarize_timings(&single_time_ms, 1);
    const TimingSummary empty = summarize_timings(times_ms, 0);
    const TimingSummary missing = summarize_timings(NULL, 4);

    /* Hand calculation: mean 2.5, squared deviations 2.25 + 2.25 + 0.25 + 0.25 = 5. */
    return summary.run_count == 4 && is_close(summary.mean_ms, 2.5) &&
           summary.minimum_ms == 1.0 && summary.maximum_ms == 4.0 &&
           is_close(summary.standard_deviation_ms, sqrt(5.0 / 4.0)) &&
           single.run_count == 1 && single.mean_ms == 7.5 && single.minimum_ms == 7.5 &&
           single.maximum_ms == 7.5 && single.standard_deviation_ms == 0.0 &&
           empty.run_count == 0 && empty.mean_ms == 0.0 &&
           missing.run_count == 0 && missing.mean_ms == 0.0;
}

static bool test_speedup_and_reduction(void) {
    double speedup = -1.0;
    double reduction = -1.0;
    const bool faster = calculate_speedup(10.0, 4.0, &speedup) && is_close(speedup, 2.5) &&
                        calculate_time_reduction(10.0, 4.0, &reduction) &&
                        is_close(reduction, 60.0);
    const bool slower = calculate_speedup(4.0, 10.0, &speedup) && is_close(speedup, 0.4) &&
                        calculate_time_reduction(4.0, 10.0, &reduction) &&
                        is_close(reduction, -150.0);

    speedup = -1.0;
    reduction = -1.0;
    const bool zero_denominators = !calculate_speedup(10.0, 0.0, &speedup) &&
                                   !calculate_time_reduction(0.0, 4.0, &reduction) &&
                                   !calculate_speedup(10.0, NAN, &speedup) &&
                                   speedup == -1.0 && reduction == -1.0 &&
                                   !calculate_speedup(10.0, 4.0, NULL);
    return faster && slower && zero_denominators;
}

static void build_expected_order(char *expected) {
    size_t position = 0;
    for (int run = 0; run < BENCHMARK_WARMUP_RUNS; ++run) {
        expected[position++] = 'C';
        expected[position++] = 'A';
    }
    for (int round = 0; round < BENCHMARK_MEASURED_RUNS; ++round) {
        const char *round_order = round % 2 == 0 ? "CA" : "AC";
        expected[position++] = round_order[0];
        expected[position++] = round_order[1];
    }
    expected[position] = '\0';
}

static bool test_run_counts_and_order(void) {
    DistanceVectors vectors = {0};
    if (!allocate_vectors(&vectors, 7)) {
        return false;
    }
    initialize_vectors(&vectors, 42);
    reset_call_log(&vectors);

    BenchmarkResult result;
    const bool ran = benchmark_kernels(&vectors, &result);

    char expected_order[EXPECTED_CALLS + 1];
    build_expected_order(expected_order);
    const bool passed =
        ran && call_count == EXPECTED_CALLS && strcmp(call_log, expected_order) == 0 &&
        arguments_match && result.c_timing.run_count == BENCHMARK_MEASURED_RUNS &&
        result.asm_timing.run_count == BENCHMARK_MEASURED_RUNS &&
        result.c_timing.minimum_ms >= 0.0 &&
        result.c_timing.minimum_ms <= result.c_timing.mean_ms &&
        result.c_timing.mean_ms <= result.c_timing.maximum_ms &&
        result.asm_timing.minimum_ms >= 0.0 &&
        result.asm_timing.minimum_ms <= result.asm_timing.mean_ms &&
        result.asm_timing.mean_ms <= result.asm_timing.maximum_ms;
    if (!passed) {
        fprintf(stderr, "calls %zu, order %s\n", call_count, call_log);
    }
    free_vectors(&vectors);
    return passed;
}

static bool test_invalid_arguments(void) {
    DistanceVectors vectors = {0};
    BenchmarkResult result;
    reset_call_log(NULL);
    bool passed = !benchmark_kernels(NULL, &result) && !benchmark_kernels(&vectors, &result);

    if (passed && allocate_vectors(&vectors, 7)) {
        float *saved_output = vectors.asm_distances;
        vectors.asm_distances = NULL;
        passed = !benchmark_kernels(&vectors, &result) && !benchmark_kernels(&vectors, NULL);
        vectors.asm_distances = saved_output;
        passed = passed && !benchmark_kernels(&vectors, NULL);
    } else {
        passed = false;
    }
    free_vectors(&vectors);
    return passed && call_count == 0;
}

int main(void) {
    const struct {
        const char *name;
        bool (*run)(void);
    } tests[] = {
        {"statistics from known timings", test_known_timings},
        {"speedup, reduction and zero denominators", test_speedup_and_reduction},
        {"warm-ups, measured runs and alternating order", test_run_counts_and_order},
        {"invalid arguments call no kernel", test_invalid_arguments},
    };

    bool all_passed = true;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        const bool passed = tests[i].run();
        printf("%s: %s\n", passed ? "PASS" : "FAIL", tests[i].name);
        all_passed = all_passed && passed;
    }
    puts(all_passed ? "Benchmark tests passed." : "Benchmark tests failed.");
    return all_passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
