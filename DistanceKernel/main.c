#include "benchmark.h"
#include "distance.h"
#include "output.h"
#include "vectors.h"
#include "verification.h"

#include <stdbool.h>
#include <stdlib.h>

/* Runs the specification's example (n = 4) through both kernels and shows Z. */
static void run_official_example(void) {
    const float x1[4] = {1.5f, 4.0f, 3.5f, 2.0f};
    const float x2[4] = {3.0f, 2.5f, 2.5f, 1.0f};
    const float y1[4] = {4.0f, 3.0f, 3.5f, 3.0f};
    const float y2[4] = {2.0f, 2.5f, 1.0f, 1.5f};
    const double expected_z[4] = {2.5, 1.58113883, 2.692582404, 1.802775638};
    float c_z[4];
    float asm_z[4];

    calculate_distances_c(4, x1, x2, y1, y2, c_z);
    calculate_distances_asm(4, x1, x2, y1, y2, asm_z);
    print_official_example(expected_z, c_z, asm_z, 4);
}

/* Returns the largest supported exponent that fits, or zero if none fits. */
static unsigned choose_largest_exponent(void) {
    const unsigned long long available_bytes = query_available_memory();
    unsigned exponent = 30;
    while (calculate_vectors_bytes((size_t)1 << exponent) > available_bytes) {
        if (exponent == 28) {
            print_error("Largest case skipped: n = 2^28 requires 6 GiB of free memory.");
            return 0;
        }
        --exponent;
    }
    if (exponent < 30) {
        print_size_reduction(exponent, calculate_vectors_bytes((size_t)1 << 30), available_bytes);
    }
    return exponent;
}

/* Times both kernels on the same random vectors of length 2^exponent and checks the result. */
static bool run_vector_size(unsigned exponent) {
    const size_t vector_length = (size_t)1 << exponent;
    DistanceVectors vectors;

    print_size_heading(exponent, vector_length);
    if (!allocate_vectors(&vectors, vector_length)) {
        print_error("Not enough memory for this vector size.");
        return false;
    }
    initialize_vectors(&vectors);

    const double c_time_ms =
        measure_average_time_ms(calculate_distances_c, &vectors, vectors.c_distances);
    const double asm_time_ms =
        measure_average_time_ms(calculate_distances_asm, &vectors, vectors.asm_distances);

    /* The C output is the answer key for every element of the x86-64 output. */
    const VerificationResult comparison =
        compare_distances(vector_length, vectors.c_distances, vectors.asm_distances);

    print_first_ten(vectors.c_distances, vectors.asm_distances, vector_length);
    print_correctness(&comparison);
    print_average_times(c_time_ms, asm_time_ms, BENCHMARK_RUNS);

    free_vectors(&vectors);
    return comparison.is_correct;
}

int main(void) {
    run_official_example();

    const SampleVerificationResult c_check = verify_sample_distances(calculate_distances_c);
    const SampleVerificationResult asm_check = verify_sample_distances(calculate_distances_asm);
    print_known_answer_checks(&c_check, &asm_check);

    bool all_correct = c_check.is_correct && asm_check.is_correct;
    all_correct = run_vector_size(20) && all_correct;
    all_correct = run_vector_size(24) && all_correct;
    const unsigned largest_exponent = choose_largest_exponent();
    if (largest_exponent == 0) {
        return EXIT_FAILURE;
    }
    all_correct = run_vector_size(largest_exponent) && all_correct;

    return all_correct ? EXIT_SUCCESS : EXIT_FAILURE;
}
