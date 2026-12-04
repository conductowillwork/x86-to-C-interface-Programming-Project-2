#include "benchmark.h"
#include "distance.h"
#include "output.h"
#include "vectors.h"
#include "verification.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define INPUT_SEED 42u

/* Official sizes 2^20, 2^24 and 2^30. Only the largest may be reduced, never below 2^25. */
static const unsigned TARGET_EXPONENTS[] = {20, 24, 30};
#define TARGET_SIZE_COUNT (sizeof(TARGET_EXPONENTS) / sizeof(TARGET_EXPONENTS[0]))
#define LOWEST_REDUCED_EXPONENT 25u

/* Returns the largest exponent from the target downward whose vectors fit, or 0. */
static unsigned choose_tested_exponent(unsigned target_exponent, bool allows_reduction) {
    const unsigned lowest_exponent = allows_reduction ? LOWEST_REDUCED_EXPONENT : target_exponent;
    for (unsigned exponent = target_exponent; exponent >= lowest_exponent; --exponent) {
        if (check_vector_memory((size_t)1 << exponent).is_sufficient) {
            return exponent;
        }
    }
    return 0;
}

/* Sets up one size, times both kernels, compares every output and reports it. */
static SizeReport run_size(unsigned target_exponent, bool allows_reduction) {
    SizeReport report = {0};
    report.target_exponent = target_exponent;
    report.target_memory = check_vector_memory((size_t)1 << target_exponent);
    report.tested_exponent = choose_tested_exponent(target_exponent, allows_reduction);
    if (report.tested_exponent == 0) {
        report.failure_reason = "not enough available memory";
        print_size_skipped(&report);
        return report;
    }
    print_size_heading(&report);

    DistanceVectors vectors;
    if (!allocate_vectors(&vectors, (size_t)1 << report.tested_exponent)) {
        report.failure_reason = "vector allocation failed";
        print_size_failure("Could not allocate the six vectors for this size.");
        return report;
    }

    print_progress("Initializing input vectors");
    initialize_vectors(&vectors, INPUT_SEED);

    print_progress("Running warm-ups and timed runs");
    if (!benchmark_kernels(&vectors, &report.benchmark)) {
        report.failure_reason = "timing failed";
        print_size_failure("The kernels could not be timed.");
        free_vectors(&vectors);
        return report;
    }

    /* Each output buffer holds its kernel's last result. Every element is compared. */
    report.comparison = compare_distances(
        vectors.vector_length, vectors.c_distances, vectors.asm_distances);
    report.is_complete = true;

    print_distances(vectors.c_distances, vectors.asm_distances, vectors.vector_length);
    print_comparison(&report.comparison);
    print_benchmark_results(&report.benchmark);
    free_vectors(&vectors);
    return report;
}

int main(void) {
    print_program_settings(INPUT_SEED);

    const SampleVerificationResult c_samples = verify_sample_distances(calculate_distances_c);
    const SampleVerificationResult asm_samples = verify_sample_distances(calculate_distances_asm);
    print_sample_verification(&c_samples, &asm_samples);
    if (!c_samples.is_correct || !asm_samples.is_correct) {
        print_size_failure("A sample check failed, so no benchmarks were run.");
        return EXIT_FAILURE;
    }

    SizeReport reports[TARGET_SIZE_COUNT];
    bool all_passed = true;
    for (size_t i = 0; i < TARGET_SIZE_COUNT; ++i) {
        reports[i] = run_size(TARGET_EXPONENTS[i], i == TARGET_SIZE_COUNT - 1);
        all_passed = all_passed && reports[i].is_complete && reports[i].comparison.is_correct;
    }

    print_summary(reports, TARGET_SIZE_COUNT, INPUT_SEED, c_samples.is_correct,
                  asm_samples.is_correct);
    return all_passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
