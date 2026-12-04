#include "output.h"

#include <stdio.h>
#include <string.h>

#define DISPLAYED_DISTANCE_COUNT 10
#define TEXT_SIZE 32
#define SAMPLE_ROW "  %-40s %-14s %s\n"
#define RULE "======================================================================"

static const char *format_count(size_t value, char text[TEXT_SIZE]) {
    char digits[TEXT_SIZE];
    snprintf(digits, sizeof(digits), "%zu", value);
    const size_t digit_count = strlen(digits);
    size_t position = 0;
    for (size_t i = 0; i < digit_count; ++i) {
        if (i > 0 && (digit_count - i) % 3 == 0) {
            text[position++] = ',';
        }
        text[position++] = digits[i];
    }
    text[position] = '\0';
    return text;
}

static const char *format_bytes(unsigned long long bytes, char text[TEXT_SIZE]) {
    const double gib = (double)bytes / (1024.0 * 1024.0 * 1024.0);
    if (gib >= 1.0) {
        snprintf(text, TEXT_SIZE, "%.2f GiB", gib);
    } else {
        snprintf(text, TEXT_SIZE, "%.1f MiB", (double)bytes / (1024.0 * 1024.0));
    }
    return text;
}

static const char *format_match(const VerificationResult *result, char text[TEXT_SIZE]) {
    if (result->checked_count == 0) {
        return "not checked";
    }
    snprintf(text, TEXT_SIZE, "%zu/%zu match",
             result->checked_count - result->mismatch_count, result->checked_count);
    return text;
}

static const char *pass_or_fail(bool is_correct) {
    return is_correct ? "PASS" : "FAIL";
}

static void print_memory_reason(unsigned exponent, const VectorMemoryCheck *memory) {
    char required_text[TEXT_SIZE];
    char available_text[TEXT_SIZE];
    if (memory->required_bytes == 0) {
        printf("  The byte count for six vectors at 2^%u does not fit in size_t.\n", exponent);
        return;
    }
    printf("  Six vectors at 2^%u need %s.\n", exponent,
           format_bytes(memory->required_bytes, required_text));
    if (memory->available_bytes == 0) {
        puts("  Windows did not report the available physical memory.");
    } else {
        printf("  Windows reports %s of physical memory available.\n"
               "  The program uses at most %d%% of it to avoid paging.\n",
               format_bytes(memory->available_bytes, available_text),
               VECTOR_MEMORY_LIMIT_PERCENT);
    }
}

void print_program_settings(uint64_t seed) {
    puts("LBYARCH distance kernels in C and x86-64 assembly");
    puts("Z[i] = sqrt((X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2) in single precision");
    printf("Inputs  seed %llu, uniform coordinates in [%.0f, %.0f), same arrays for both kernels\n",
           (unsigned long long)seed, (double)COORDINATE_MIN, (double)COORDINATE_MAX);
    printf("Timing  QueryPerformanceCounter around each kernel call only, one thread,\n"
           "        %d untimed warm-ups and %d timed runs per kernel, alternating which starts\n",
           BENCHMARK_WARMUP_RUNS, BENCHMARK_MEASURED_RUNS);
    puts("Check   every x86-64 output against C: |x86-64 - C| <= 1e-5 + 1e-6 * |C|,");
    puts("        and any NaN or infinity fails");
    puts("");
}

static void print_mismatch_detail(
    const char *kernel_name, const char *case_name, const VerificationResult *result
) {
    if (result->mismatch_count > 0) {
        printf("  %s, %s: first mismatch at index %zu, expected %.9g, got %.9g\n",
               kernel_name, case_name, result->first_mismatch_index,
               (double)result->first_expected, (double)result->first_actual);
    }
}

void print_sample_verification(
    const SampleVerificationResult *c_samples, const SampleVerificationResult *asm_samples
) {
    char c_text[TEXT_SIZE];
    char asm_text[TEXT_SIZE];

    puts("Sample checks against fixed answers (untimed)");
    printf(SAMPLE_ROW, "Case", "C", "x86-64");
    printf(SAMPLE_ROW, "Official example, n = 4",
           format_match(&c_samples->official_example, c_text),
           format_match(&asm_samples->official_example, asm_text));
    printf(SAMPLE_ROW, "Equal, axis and diagonal points, n = 5",
           format_match(&c_samples->five_points, c_text),
           format_match(&asm_samples->five_points, asm_text));
    printf(SAMPLE_ROW, "Single point, n = 1",
           format_match(&c_samples->single_point, c_text),
           format_match(&asm_samples->single_point, asm_text));
    printf(SAMPLE_ROW, "Writes outside the n = 1 output",
           c_samples->output_guards_intact ? "none" : "FOUND",
           asm_samples->output_guards_intact ? "none" : "FOUND");
    printf(SAMPLE_ROW, "Zero length with null pointers", "returned", "returned");
    printf(SAMPLE_ROW, "Result", pass_or_fail(c_samples->is_correct),
           pass_or_fail(asm_samples->is_correct));

    print_mismatch_detail("C", "official example", &c_samples->official_example);
    print_mismatch_detail("C", "five points", &c_samples->five_points);
    print_mismatch_detail("C", "single point", &c_samples->single_point);
    print_mismatch_detail("x86-64", "official example", &asm_samples->official_example);
    print_mismatch_detail("x86-64", "five points", &asm_samples->five_points);
    print_mismatch_detail("x86-64", "single point", &asm_samples->single_point);
}

void print_size_heading(const SizeReport *report) {
    char count_text[TEXT_SIZE];
    const size_t vector_length = (size_t)1 << report->tested_exponent;
    printf("\n%s\nVector length 2^%u = %s elements\n%s\n", RULE, report->tested_exponent,
           format_count(vector_length, count_text), RULE);
    if (report->tested_exponent != report->target_exponent) {
        printf("Reduced from the target 2^%u:\n", report->target_exponent);
        print_memory_reason(report->target_exponent, &report->target_memory);
    }
}

void print_size_skipped(const SizeReport *report) {
    printf("\n%s\nVector length 2^%u was not run\n%s\n", RULE, report->target_exponent, RULE);
    print_memory_reason(report->target_exponent, &report->target_memory);
}

void print_progress(const char *message) {
    printf("%s...\n", message);
    fflush(stdout);
}

void print_size_failure(const char *message) {
    printf("ERROR: %s\n", message);
}

void print_distances(
    const float *c_distances, const float *asm_distances, size_t vector_length
) {
    const size_t shown_count = vector_length < DISPLAYED_DISTANCE_COUNT
                                   ? vector_length
                                   : DISPLAYED_DISTANCE_COUNT;
    printf("\n%s %zu distances\n", shown_count < vector_length ? "First" : "All", shown_count);
    printf("  %5s  %16s  %16s\n", "Index", "C", "x86-64");
    for (size_t i = 0; i < shown_count; ++i) {
        printf("  %5zu  %16.9g  %16.9g\n", i, (double)c_distances[i], (double)asm_distances[i]);
    }
}

void print_comparison(const VerificationResult *comparison) {
    char checked_text[TEXT_SIZE];
    char mismatch_text[TEXT_SIZE];
    printf("\nFull-vector check, x86-64 against C: %s\n", pass_or_fail(comparison->is_correct));
    if (comparison->checked_count == 0) {
        puts("  No elements were compared.");
        return;
    }
    format_count(comparison->checked_count, checked_text);
    if (comparison->mismatch_count == 0) {
        printf("  %s of %s elements match, max absolute error %.9g\n", checked_text,
               checked_text, (double)comparison->max_absolute_error);
    } else {
        printf("  %s of %s elements differ, max absolute error %.9g\n",
               format_count(comparison->mismatch_count, mismatch_text), checked_text,
               (double)comparison->max_absolute_error);
        printf("  First mismatch at index %zu: C %.9g, x86-64 %.9g\n",
               comparison->first_mismatch_index, (double)comparison->first_expected,
               (double)comparison->first_actual);
    }
}

static void print_timing_row(const char *kernel_name, const TimingSummary *timing) {
    printf("  %-8s %12.4f %12.4f %12.4f %12.4f\n", kernel_name, timing->mean_ms,
           timing->minimum_ms, timing->maximum_ms, timing->standard_deviation_ms);
}

void print_benchmark_results(const BenchmarkResult *result) {
    printf("\nKernel time in milliseconds over %zu timed runs each\n",
           result->c_timing.run_count);
    printf("  %-8s %12s %12s %12s %12s\n", "Kernel", "Mean", "Min", "Max", "Std dev");
    print_timing_row("C", &result->c_timing);
    print_timing_row("x86-64", &result->asm_timing);

    if (result->has_speedup) {
        printf("C mean / x86-64 mean: %.3fx", result->speedup);
    } else {
        printf("C mean / x86-64 mean: undefined (x86-64 mean is zero)");
    }
    if (result->has_time_reduction) {
        printf(" | time reduction: %.2f%%\n", result->time_reduction_percent);
    } else {
        puts(" | time reduction: undefined (C mean is zero)");
    }
}

static bool report_passed(const SizeReport *report) {
    return report->is_complete && report->comparison.is_correct;
}

static void print_summary_row(const SizeReport *report) {
    char size_text[TEXT_SIZE];
    char count_text[TEXT_SIZE];
    const bool is_reduced = report->tested_exponent != 0 &&
                            report->tested_exponent != report->target_exponent;
    snprintf(size_text, sizeof(size_text), "2^%u%s",
             report->tested_exponent != 0 ? report->tested_exponent : report->target_exponent,
             is_reduced ? "*" : "");

    if (!report->is_complete) {
        printf("  %-6s %-14s not run: %s\n", size_text, "-",
               report->failure_reason != NULL ? report->failure_reason : "unknown error");
        return;
    }

    const BenchmarkResult *benchmark = &report->benchmark;
    format_count((size_t)1 << report->tested_exponent, count_text);
    printf("  %-6s %-14s %12.4f %12.4f", size_text, count_text, benchmark->c_timing.mean_ms,
           benchmark->asm_timing.mean_ms);
    if (benchmark->has_speedup) {
        printf(" %9.3fx", benchmark->speedup);
    } else {
        printf(" %10s", "undefined");
    }
    printf("  %s\n", pass_or_fail(report->comparison.is_correct));
}

static void print_csv_row(
    const SizeReport *report, uint64_t seed, bool c_samples_passed, bool asm_samples_passed
) {
    const BenchmarkResult *benchmark = &report->benchmark;
    const TimingSummary *c_timing = &benchmark->c_timing;
    const TimingSummary *asm_timing = &benchmark->asm_timing;

    printf("%zu,%llu,%d,%zu,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,",
           (size_t)1 << report->tested_exponent, (unsigned long long)seed,
           BENCHMARK_WARMUP_RUNS, c_timing->run_count, c_timing->mean_ms,
           c_timing->minimum_ms, c_timing->maximum_ms, c_timing->standard_deviation_ms,
           asm_timing->mean_ms, asm_timing->minimum_ms, asm_timing->maximum_ms,
           asm_timing->standard_deviation_ms);
    if (benchmark->has_speedup) {
        printf("%.6f", benchmark->speedup);
    }
    putchar(',');
    if (benchmark->has_time_reduction) {
        printf("%.4f", benchmark->time_reduction_percent);
    }
    printf(",%s,%s,%zu,%zu,%s,", pass_or_fail(c_samples_passed),
           pass_or_fail(asm_samples_passed), report->comparison.checked_count,
           report->comparison.mismatch_count, pass_or_fail(report->comparison.is_correct));

    if (report->tested_exponent != report->target_exponent) {
        char required_text[TEXT_SIZE];
        char available_text[TEXT_SIZE];
        printf("\"2^%u needs %s for six vectors; %s physical memory available; limit %d%%\"",
               report->target_exponent,
               format_bytes(report->target_memory.required_bytes, required_text),
               format_bytes(report->target_memory.available_bytes, available_text),
               VECTOR_MEMORY_LIMIT_PERCENT);
    }
    putchar('\n');
}

void print_summary(
    const SizeReport *reports, size_t report_count, uint64_t seed,
    bool c_samples_passed, bool asm_samples_passed
) {
    bool all_passed = c_samples_passed && asm_samples_passed && report_count > 0;
    bool any_reduced = false;
    for (size_t i = 0; i < report_count; ++i) {
        all_passed = all_passed && report_passed(&reports[i]);
        any_reduced = any_reduced || (reports[i].tested_exponent != 0 &&
                                      reports[i].tested_exponent != reports[i].target_exponent);
    }

    printf("\n%s\nSummary: mean kernel time in ms over %d timed runs, seed %llu\n%s\n", RULE,
           BENCHMARK_MEASURED_RUNS, (unsigned long long)seed, RULE);
    printf("  %-6s %-14s %12s %12s %10s  %s\n", "Size", "Elements", "C", "x86-64",
           "C/x86-64", "Check");
    for (size_t i = 0; i < report_count; ++i) {
        print_summary_row(&reports[i]);
    }
    for (size_t i = 0; any_reduced && i < report_count; ++i) {
        if (reports[i].tested_exponent != 0 &&
            reports[i].tested_exponent != reports[i].target_exponent) {
            printf("  * Reduced from 2^%u because of available memory; see that section.\n",
                   reports[i].target_exponent);
        }
    }

    printf("\nSample checks: C %s, x86-64 %s\n", pass_or_fail(c_samples_passed),
           pass_or_fail(asm_samples_passed));
    if (all_passed) {
        puts("Overall: PASS. Every tested size ran, and every x86-64 output matched C.");
    } else {
        puts("Overall: FAIL. See the errors and checks above.");
    }

    puts("\nRows for results/benchmark_results.csv");
    for (size_t i = 0; i < report_count; ++i) {
        if (reports[i].is_complete) {
            print_csv_row(&reports[i], seed, c_samples_passed, asm_samples_passed);
        }
    }
}
