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

typedef void (*DistanceKernel)(
    size_t vector_length, const float *x1, const float *x2,
    const float *y1, const float *y2, float *distances
);

typedef struct {
    bool is_correct;
    bool output_guards_intact;
    VerificationResult official_example;
    VerificationResult five_points;
    VerificationResult single_point;
} SampleVerificationResult;

/*
 * Before timing, call once with calculate_distances_c and once with
 * calculate_distances_asm. Each is checked against fixed reference answers.
 * Mismatch indices are local to each case. Guards surround the single output.
 * The zero-length call must return safely with null pointers.
 * A null kernel fails with all checked counts zero.
 */
SampleVerificationResult verify_sample_distances(DistanceKernel kernel);

#endif
