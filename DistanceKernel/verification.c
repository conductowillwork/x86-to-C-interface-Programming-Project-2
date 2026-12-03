#include "verification.h"

#include <math.h>
#include <stdint.h>

VerificationResult compare_distances(
    size_t vector_length, const float *expected, const float *actual
) {
    VerificationResult result = {0};
    if (vector_length > SIZE_MAX / sizeof(float) ||
        (vector_length > 0 && (expected == NULL || actual == NULL))) {
        return result;
    }

    for (size_t i = 0; i < vector_length; ++i) {
        const float reference = expected[i];
        const float observed = actual[i];
        const bool finite = isfinite(reference) && isfinite(observed);
        const float error = finite ? fabsf(observed - reference) : INFINITY;
        if (error > result.max_absolute_error) {
            result.max_absolute_error = error;
        }

        if (!finite || error > 1e-5f + 1e-6f * fabsf(reference)) {
            if (result.mismatch_count == 0) {
                result.first_mismatch_index = i;
                result.first_expected = reference;
                result.first_actual = observed;
            }
            ++result.mismatch_count;
        }
    }
    result.checked_count = vector_length;
    result.is_correct = result.mismatch_count == 0;
    return result;
}

static VerificationResult verify_official_example(DistanceKernel kernel) {
    const float x1[] = {1.5f, 4.0f, 3.5f, 2.0f};
    const float x2[] = {3.0f, 2.5f, 2.5f, 1.0f};
    const float y1[] = {4.0f, 3.0f, 3.5f, 3.0f};
    const float y2[] = {2.0f, 2.5f, 1.0f, 1.5f};
    const float expected[] = {2.5f, 1.58113883f, 2.692582404f, 1.802775638f};
    float actual[4] = {0};

    kernel(4, x1, x2, y1, y2, actual);
    return compare_distances(4, expected, actual);
}

static VerificationResult verify_five_points(DistanceKernel kernel) {
    /* Equal points, horizontal, vertical, and two diagonals with negative coordinates. */
    const float x1[] = {-2, -3,  2, -4,  5};
    const float x2[] = {-2,  4,  2, -1,  0};
    const float y1[] = { 1,  2,  3, -6,  4};
    const float y2[] = { 1,  2, -5, -2, -8};
    const float expected[] = {0, 7, 8, 5, 13};
    float actual[5] = {-1, -1, -1, -1, -1};

    kernel(5, x1, x2, y1, y2, actual);
    return compare_distances(5, expected, actual);
}

SampleVerificationResult verify_sample_distances(DistanceKernel kernel) {
    SampleVerificationResult result = {0};
    if (kernel == NULL) {
        return result;
    }

    result.official_example = verify_official_example(kernel);
    result.five_points = verify_five_points(kernel);
    kernel(0, NULL, NULL, NULL, NULL, NULL);

    /* Both coordinates of the first point share one read-only input. */
    const float origin = 0.0f;
    const float x2 = 3.0f;
    const float y2 = 4.0f;
    const float expected = 5.0f;
    float guarded[] = {-1, -1, -1};

    kernel(1, &origin, &x2, &origin, &y2, &guarded[1]);
    result.output_guards_intact = guarded[0] == -1.0f && guarded[2] == -1.0f;
    result.single_point = compare_distances(1, &expected, &guarded[1]);

    result.is_correct = result.official_example.is_correct && result.five_points.is_correct &&
                        result.single_point.is_correct && result.output_guards_intact;
    return result;
}
