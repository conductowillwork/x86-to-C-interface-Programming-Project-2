#ifndef OUTPUT_H
#define OUTPUT_H

#include "benchmark.h"
#include "vectors.h"
#include "verification.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What one target size produced, for its section and for the closing summary. */
typedef struct {
    unsigned target_exponent;
    unsigned tested_exponent;          /* the target unless reduced; 0 if no size fit */
    VectorMemoryCheck target_memory;   /* the reason for a reduction or a skipped size */
    const char *failure_reason;        /* set when the size stopped before finishing */
    bool is_complete;                  /* both kernels were timed and fully compared */
    VerificationResult comparison;     /* x86-64 output against the C output */
    BenchmarkResult benchmark;
} SizeReport;

void print_program_settings(uint64_t seed);

void print_sample_verification(
    const SampleVerificationResult *c_samples, const SampleVerificationResult *asm_samples
);

/* Starts a size's section and explains any reduction from the target size. */
void print_size_heading(const SizeReport *report);

/* Explains why no size could run for this target. */
void print_size_skipped(const SizeReport *report);

void print_progress(const char *message);
void print_size_failure(const char *message);

/* Shows the first ten pairs side by side, or every pair for shorter vectors. */
void print_distances(
    const float *c_distances, const float *asm_distances, size_t vector_length
);

void print_comparison(const VerificationResult *comparison);
void print_benchmark_results(const BenchmarkResult *result);

/* Ends the run with a table of every size, the overall status and CSV rows. */
void print_summary(
    const SizeReport *reports, size_t report_count, uint64_t seed,
    bool c_samples_passed, bool asm_samples_passed
);

#endif
