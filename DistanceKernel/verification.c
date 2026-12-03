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
