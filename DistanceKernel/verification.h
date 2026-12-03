#ifndef VERIFICATION_H
#define VERIFICATION_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    bool is_correct;
    size_t checked_count;
    size_t mismatch_count;
    /* The first mismatch fields are valid only when mismatch_count > 0. */
    size_t first_mismatch_index;
    float first_expected;
    float first_actual;
    float max_absolute_error;
} VerificationResult;

/*
 * Compare every pair outside the timed region. Pass the C reference as
 * expected and the assembly output as actual. Both arrays are borrowed
 * and must contain at least vector_length floats.
 *
 * A finite pair matches if |actual - expected| <= 1e-5f + 1e-6f * |expected|.
 * Any nonfinite value counts as a mismatch with infinite absolute error.
 * The maximum includes all checked pairs, even those within tolerance.
 *
 * Zero length matches without accessing either array. For positive lengths,
 * a null pointer or impossible byte size fails with checked_count == 0.
 * Use is_correct for pass/fail, including when no pairs could be checked.
 */
VerificationResult compare_distances(
    size_t vector_length, const float *expected, const float *actual
);

#endif
