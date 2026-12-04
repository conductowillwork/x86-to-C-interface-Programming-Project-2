#ifndef OUTPUT_H
#define OUTPUT_H

#include "verification.h"

#include <stddef.h>

void print_official_example(
    const double *expected_z, const float *c_z, const float *asm_z, size_t vector_length
);
void print_known_answer_checks(
    const SampleVerificationResult *c_check, const SampleVerificationResult *asm_check
);
void print_size_reduction(
    unsigned tested_exponent, size_t needed_bytes, unsigned long long available_bytes
);
void print_size_heading(unsigned exponent, size_t vector_length);
void print_first_ten(const float *c_distances, const float *asm_distances, size_t vector_length);
void print_correctness(const VerificationResult *comparison);
void print_average_times(double c_time_ms, double asm_time_ms, int run_count);
void print_error(const char *message);

#endif
