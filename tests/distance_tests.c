#include "distance.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Standalone C kernel tests. Build separately from the application's main.
 * TODO T04 - Thaeron Conducto: Run the same cases on the assembly kernel once linked.
 * TODO T08 - Thaeron Conducto: Check that verification rejects late mismatches and
 * nonfinite values once the verification module is available.
 */

static bool check_distances(
    const char *case_name, size_t count, const float *actual, const float *expected
) {
    for (size_t i = 0; i < count; ++i) {
        const float tolerance = 1e-5f + 1e-6f * fabsf(expected[i]);
        if (!isfinite(actual[i]) || fabsf(actual[i] - expected[i]) > tolerance) {
            fprintf(stderr, "%s[%zu]: expected %.9g, got %.9g\n",
                    case_name, i, expected[i], actual[i]);
            return false;
        }
    }
    return true;
}

static bool test_official_example(void) {
    const float x1[] = {1.5f, 4.0f, 3.5f, 2.0f};
    const float x2[] = {3.0f, 2.5f, 2.5f, 1.0f};
    const float y1[] = {4.0f, 3.0f, 3.5f, 3.0f};
    const float y2[] = {2.0f, 2.5f, 1.0f, 1.5f};
    const float expected[] = {2.5f, 1.58113883f, 2.692582404f, 1.802775638f};
    float actual[4] = {0};

    calculate_distances_c(4, x1, x2, y1, y2, actual);
    return check_distances("official example", 4, actual, expected);
}

static bool test_five_points(void) {
    /* Equal points, horizontal, vertical, and two diagonals with negative coordinates. */
    const float x1[] = {-2, -3,  2, -4,  5};
    const float x2[] = {-2,  4,  2, -1,  0};
    const float y1[] = { 1,  2,  3, -6,  4};
    const float y2[] = { 1,  2, -5, -2, -8};
    const float expected[] = {0, 7, 8, 5, 13};
    float actual[5] = {-1, -1, -1, -1, -1};

    calculate_distances_c(5, x1, x2, y1, y2, actual);
    return check_distances("five points", 5, actual, expected);
}

static bool test_single_point(void) {
    /* Both coordinates of the first point share one read-only input. */
    const float origin = 0.0f;
    const float x2 = 3.0f;
    const float y2 = 4.0f;
    const float expected = 5.0f;
    float guarded[] = {-1, -1, -1};

    calculate_distances_c(1, &origin, &x2, &origin, &y2, &guarded[1]);
    if (guarded[0] != -1.0f || guarded[2] != -1.0f) {
        fputs("single point: wrote outside the output range\n", stderr);
        return false;
    }
    return check_distances("single point", 1, &guarded[1], &expected);
}

int main(void) {
    calculate_distances_c(0, NULL, NULL, NULL, NULL, NULL);
    if (!test_official_example() || !test_five_points() || !test_single_point()) {
        return EXIT_FAILURE;
    }
    puts("C kernel tests passed (lengths 0, 1, 4 and 5).");
    return EXIT_SUCCESS;
}
