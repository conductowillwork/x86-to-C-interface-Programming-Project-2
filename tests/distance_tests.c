#include "distance.h"
#include "verification.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Build separately from the application's main. From the repository root in an
 * x64 Native Tools Command Prompt, run:
 *
 *   "C:\Program Files (x86)\SASM\NASM\nasm.exe" -f win64 ^
 *       DistanceKernel\distance_asm.asm -o distance_asm.obj
 *   cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\distance_tests.c ^
 *       DistanceKernel\distance_c.c DistanceKernel\verification.c distance_asm.obj
 *   distance_tests.exe
 *
 * MSVC x64 tests both kernels. Other builds can define TEST_DISTANCE_ASM
 * when linking a compatible assembly implementation.
 */

static void report_mismatch(const char *case_name, const VerificationResult *result) {
    if (result->mismatch_count > 0) {
        fprintf(stderr, "%s[%zu]: expected %.9g, got %.9g\n",
                case_name, result->first_mismatch_index, result->first_expected,
                result->first_actual);
    }
}

static bool run_distance_tests(const char *name, DistanceKernel kernel) {
    SampleVerificationResult result = verify_sample_distances(kernel);
    if (!result.is_correct || result.official_example.checked_count != 4 ||
        result.five_points.checked_count != 5 || result.single_point.checked_count != 1) {
        fprintf(stderr, "%s kernel tests failed.\n", name);
        report_mismatch("official example", &result.official_example);
        report_mismatch("five points", &result.five_points);
        report_mismatch("single point", &result.single_point);
        if (!result.output_guards_intact) {
            fputs("single point: output guard check failed\n", stderr);
        }
        return false;
    }
    printf("%s kernel tests passed (lengths 0, 1, 4 and 5).\n", name);
    return true;
}

/* Test double: a common error must fail even if both kernels would agree. */
static void incorrect_kernel(
    size_t count, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
) {
    calculate_distances_c(count, x1, x2, y1, y2, distances);
    if (count == 4) {
        distances[3] = 0.0f;
    }
}

static bool test_sample_failures(void) {
    SampleVerificationResult missing = verify_sample_distances(NULL);
    SampleVerificationResult wrong = verify_sample_distances(incorrect_kernel);
    return !missing.is_correct && missing.official_example.checked_count == 0 &&
           !wrong.is_correct && wrong.official_example.mismatch_count == 1 &&
           wrong.official_example.first_mismatch_index == 3 &&
           wrong.five_points.is_correct && wrong.single_point.is_correct;
}

static bool test_vector_comparison(void) {
    const float expected[12] = {0};
    float actual[12] = {0};
    VerificationResult result = compare_distances(12, expected, actual);
    if (!result.is_correct || result.checked_count != 12 || result.mismatch_count != 0 ||
        result.max_absolute_error != 0.0f) {
        return false;
    }

    /* Both mismatches are beyond the ten values displayed by the application. */
    actual[10] = 2.0f;
    actual[11] = 7.0f;
    result = compare_distances(12, expected, actual);
    return !result.is_correct && result.checked_count == 12 && result.mismatch_count == 2 &&
           result.first_mismatch_index == 10 && result.first_expected == 0.0f &&
           result.first_actual == 2.0f && result.max_absolute_error == 7.0f;
}

static bool test_tolerance(void) {
    const float expected[] = {0.0f, 1000.0f};
    float actual[] = {1e-5f, 1000.0005f};
    VerificationResult result = compare_distances(2, expected, actual);
    if (!result.is_correct || result.max_absolute_error != actual[1] - expected[1]) {
        return false;
    }

    actual[0] = nextafterf(1e-5f, INFINITY);
    actual[1] = 1000.002f;
    result = compare_distances(2, expected, actual);
    return !result.is_correct && result.mismatch_count == 2;
}

static bool test_nonfinite_values(void) {
    const float expected[] = {NAN, 1.0f, INFINITY, 2.0f, -INFINITY};
    const float actual[] = {0.0f, NAN, INFINITY, -INFINITY, 3.0f};
    VerificationResult result = compare_distances(5, expected, actual);
    return !result.is_correct && result.checked_count == 5 && result.mismatch_count == 5 &&
           result.first_mismatch_index == 0 && isnan(result.first_expected) &&
           result.max_absolute_error == INFINITY;
}

static bool test_empty_and_invalid_vectors(void) {
    const float value = 0.0f;
    VerificationResult empty = compare_distances(0, NULL, NULL);
    VerificationResult missing_reference = compare_distances(1, NULL, &value);
    VerificationResult missing_output = compare_distances(1, &value, NULL);
    VerificationResult oversized = compare_distances(SIZE_MAX, &value, &value);
    return empty.is_correct && empty.checked_count == 0 &&
           !missing_reference.is_correct && missing_reference.checked_count == 0 &&
           !missing_output.is_correct && missing_output.checked_count == 0 &&
           !oversized.is_correct && oversized.checked_count == 0;
}

int main(void) {
    if (!test_vector_comparison() || !test_tolerance() ||
        !test_nonfinite_values() || !test_empty_and_invalid_vectors()) {
        fputs("Vector comparison tests failed.\n", stderr);
        return EXIT_FAILURE;
    }
    puts("Vector comparison tests passed.");

    if (!test_sample_failures()) {
        fputs("Sample verification failure tests failed.\n", stderr);
        return EXIT_FAILURE;
    }
    bool passed = run_distance_tests("C", calculate_distances_c);
#if defined(_M_X64) || defined(TEST_DISTANCE_ASM)
    if (!run_distance_tests("Assembly", calculate_distances_asm)) {
        passed = false;
    }
#else
    puts("Assembly kernel tests skipped (C-only build).");
#endif
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
