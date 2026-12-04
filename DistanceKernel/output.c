#include "output.h"

#include <stdio.h>

#define BYTES_PER_GIB (1024.0 * 1024.0 * 1024.0)

void print_official_example(
    const double *expected_z, const float *c_z, const float *asm_z, size_t vector_length
) {
    puts("Official example (n = 4)");
    printf("  %5s  %14s  %14s  %14s\n", "Index", "Expected Z", "C Z", "x86-64 Z");
    for (size_t i = 0; i < vector_length; ++i) {
        printf("  %5zu  %14.10g  %14.9g  %14.9g\n", i, expected_z[i], (double)c_z[i],
               (double)asm_z[i]);
    }
}

void print_known_answer_checks(
    const SampleVerificationResult *c_check, const SampleVerificationResult *asm_check
) {
    puts("\nCorrectness check against known answers (official example and test cases)");
    printf("  C kernel output is %s.\n", c_check->is_correct ? "correct" : "NOT correct");
    printf("  x86-64 kernel output is %s.\n", asm_check->is_correct ? "correct" : "NOT correct");
}

void print_size_reduction(
    unsigned tested_exponent, size_t needed_bytes, unsigned long long available_bytes
) {
    printf("\nNote: n = 2^30 needs %.1f GiB for the six vectors, but only %.1f GiB of memory\n"
           "is free, so the largest size is reduced to n = 2^%u.\n",
           (double)needed_bytes / BYTES_PER_GIB, (double)available_bytes / BYTES_PER_GIB,
           tested_exponent);
}

void print_size_heading(unsigned exponent, size_t vector_length) {
    printf("\n========== n = 2^%u (%zu elements) ==========\n", exponent, vector_length);
}

void print_first_ten(const float *c_distances, const float *asm_distances, size_t vector_length) {
    const size_t shown_count = vector_length < 10 ? vector_length : 10;
    puts("First 10 elements of Z");
    printf("  %5s  %14s  %14s\n", "Index", "C", "x86-64");
    for (size_t i = 0; i < shown_count; ++i) {
        printf("  %5zu  %14.9g  %14.9g\n", i, (double)c_distances[i], (double)asm_distances[i]);
    }
}

void print_correctness(const VerificationResult *comparison) {
    if (comparison->is_correct) {
        printf("Correctness check: the x86-64 kernel output is correct "
               "(all %zu elements match the C output).\n", comparison->checked_count);
    } else {
        printf("Correctness check: the x86-64 kernel output is NOT correct "
               "(%zu of %zu elements differ from the C output; first at index %zu).\n",
               comparison->mismatch_count, comparison->checked_count,
               comparison->first_mismatch_index);
    }
}

void print_average_times(double c_time_ms, double asm_time_ms, int run_count) {
    printf("Average execution time over %d runs\n", run_count);
    printf("  C:      %10.4f ms\n", c_time_ms);
    printf("  x86-64: %10.4f ms\n", asm_time_ms);
    if (asm_time_ms > 0.0) {
        printf("  C time / x86-64 time = %.2f\n", c_time_ms / asm_time_ms);
    }
}

void print_error(const char *message) {
    printf("ERROR: %s\n", message);
}
