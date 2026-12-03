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
 *   ml64 /c DistanceKernel\distance_asm.asm
 *   cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\distance_tests.c ^
 *       DistanceKernel\distance_c.c DistanceKernel\verification.c distance_asm.obj
 *   distance_tests.exe
 *
 * MSVC x64 tests both kernels. Other builds can define TEST_DISTANCE_ASM
 * when linking a compatible assembly implementation.
 */

typedef void (*DistanceKernel)(
    size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
);

static bool check_distances(
    const char *case_name, size_t count, const float *actual, const float *expected
) {
    VerificationResult result = compare_distances(count, expected, actual);
    if (result.mismatch_count > 0) {
        fprintf(stderr, "%s[%zu]: expected %.9g, got %.9g\n",
                case_name, result.first_mismatch_index, result.first_expected, result.first_actual);
    }
    return result.is_correct;
}

static bool test_official_example(DistanceKernel kernel) {
    const float x1[] = {1.5f, 4.0f, 3.5f, 2.0f};
    const float x2[] = {3.0f, 2.5f, 2.5f, 1.0f};
    const float y1[] = {4.0f, 3.0f, 3.5f, 3.0f};
    const float y2[] = {2.0f, 2.5f, 1.0f, 1.5f};
    const float expected[] = {2.5f, 1.58113883f, 2.692582404f, 1.802775638f};
    float actual[4] = {0};

    kernel(4, x1, x2, y1, y2, actual);
    return check_distances("official example", 4, actual, expected);
}

static bool test_five_points(DistanceKernel kernel) {
    /* Equal points, horizontal, vertical, and two diagonals with negative coordinates. */
    const float x1[] = {-2, -3,  2, -4,  5};
    const float x2[] = {-2,  4,  2, -1,  0};
    const float y1[] = { 1,  2,  3, -6,  4};
    const float y2[] = { 1,  2, -5, -2, -8};
    const float expected[] = {0, 7, 8, 5, 13};
    float actual[5] = {-1, -1, -1, -1, -1};

    kernel(5, x1, x2, y1, y2, actual);
    return check_distances("five points", 5, actual, expected);
}

static bool test_single_point(DistanceKernel kernel) {
    /* Both coordinates of the first point share one read-only input. */
    const float origin = 0.0f;
    const float x2 = 3.0f;
    const float y2 = 4.0f;
    const float expected = 5.0f;
    float guarded[] = {-1, -1, -1};

    kernel(1, &origin, &x2, &origin, &y2, &guarded[1]);
    if (guarded[0] != -1.0f || guarded[2] != -1.0f) {
        fputs("single point: wrote outside the output range\n", stderr);
        return false;
    }
    return check_distances("single point", 1, &guarded[1], &expected);
}

static bool run_distance_tests(const char *name, DistanceKernel kernel) {
    kernel(0, NULL, NULL, NULL, NULL, NULL);
    if (!test_official_example(kernel) || !test_five_points(kernel) || !test_single_point(kernel)) {
        fprintf(stderr, "%s kernel tests failed.\n", name);
        return false;
    }
    printf("%s kernel tests passed (lengths 0, 1, 4 and 5).\n", name);
    return true;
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
