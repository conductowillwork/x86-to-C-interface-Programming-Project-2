#include "vectors.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Build separately from the application's main. From the repository root in an
 * x64 Native Tools Command Prompt, run:
 *
 *   cl /std:c17 /W4 /O2 /fp:strict /IDistanceKernel tests\vectors_tests.c ^
 *       DistanceKernel\vectors.c
 *   vectors_tests.exe
 */

/* Deliberately not a multiple of four so no case relies on a round length. */
#define TEST_LENGTH 100003u

static bool is_reset(const DistanceVectors *vectors) {
    return vectors->vector_length == 0 && vectors->x1 == NULL && vectors->x2 == NULL &&
           vectors->y1 == NULL && vectors->y2 == NULL && vectors->c_distances == NULL &&
           vectors->asm_distances == NULL;
}

static bool test_byte_counts(void) {
    const size_t bytes_per_element = DISTANCE_VECTOR_COUNT * sizeof(float);
    return calculate_vectors_bytes(0) == 0 &&
           calculate_vectors_bytes((size_t)1 << 20) == (size_t)24 << 20 &&
           calculate_vectors_bytes(SIZE_MAX / bytes_per_element) != 0 &&
           calculate_vectors_bytes(SIZE_MAX / bytes_per_element + 1) == 0 &&
           calculate_vectors_bytes(SIZE_MAX) == 0;
}

static bool test_memory_check(void) {
    const VectorMemoryCheck small = check_vector_memory(1024);
    const VectorMemoryCheck overflow = check_vector_memory(SIZE_MAX);
    return small.required_bytes == 1024 * DISTANCE_VECTOR_COUNT * sizeof(float) &&
           small.available_bytes > 0 && small.is_sufficient &&
           overflow.required_bytes == 0 && !overflow.is_sufficient;
}

static bool test_invalid_allocations(void) {
    DistanceVectors vectors;
    memset(&vectors, 0xFF, sizeof(vectors));
    const bool rejects_zero = !allocate_vectors(&vectors, 0) && is_reset(&vectors);

    memset(&vectors, 0xFF, sizeof(vectors));
    const bool rejects_overflow = !allocate_vectors(&vectors, SIZE_MAX) && is_reset(&vectors);

    return rejects_zero && rejects_overflow && !allocate_vectors(NULL, TEST_LENGTH);
}

static bool test_free_resets(void) {
    DistanceVectors vectors = {0};
    free_vectors(&vectors);
    free_vectors(NULL);
    if (!is_reset(&vectors) || !allocate_vectors(&vectors, TEST_LENGTH)) {
        return false;
    }
    const bool allocated = vectors.vector_length == TEST_LENGTH && vectors.x1 != NULL &&
                           vectors.x2 != NULL && vectors.y1 != NULL && vectors.y2 != NULL &&
                           vectors.c_distances != NULL && vectors.asm_distances != NULL;
    free_vectors(&vectors);
    const bool reset = is_reset(&vectors);
    free_vectors(&vectors);
    return allocated && reset;
}

static bool inputs_equal(const DistanceVectors *a, const DistanceVectors *b) {
    const size_t bytes = a->vector_length * sizeof(float);
    return a->vector_length == b->vector_length && memcmp(a->x1, b->x1, bytes) == 0 &&
           memcmp(a->x2, b->x2, bytes) == 0 && memcmp(a->y1, b->y1, bytes) == 0 &&
           memcmp(a->y2, b->y2, bytes) == 0;
}

static bool test_seeded_repeatability(void) {
    DistanceVectors first = {0};
    DistanceVectors second = {0};
    DistanceVectors other_seed = {0};
    bool passed = allocate_vectors(&first, TEST_LENGTH) &&
                  allocate_vectors(&second, TEST_LENGTH) &&
                  allocate_vectors(&other_seed, TEST_LENGTH);
    if (passed) {
        initialize_vectors(&first, 42);
        initialize_vectors(&second, 42);
        initialize_vectors(&other_seed, 43);
        passed = inputs_equal(&first, &second) && !inputs_equal(&first, &other_seed);
    }
    free_vectors(&first);
    free_vectors(&second);
    free_vectors(&other_seed);
    return passed;
}

static bool check_coordinates(const float *coordinates, size_t vector_length) {
    float minimum = INFINITY;
    float maximum = -INFINITY;
    double sum = 0.0;
    for (size_t i = 0; i < vector_length; ++i) {
        const float value = coordinates[i];
        if (!isfinite(value) || value < COORDINATE_MIN || value >= COORDINATE_MAX) {
            fprintf(stderr, "coordinate[%zu] = %.9g is out of range\n", i, value);
            return false;
        }
        minimum = fminf(minimum, value);
        maximum = fmaxf(maximum, value);
        sum += value;
    }
    /* With 100003 uniform values these hold by a wide margin for any sound generator. */
    const double mean = sum / (double)vector_length;
    return minimum < -990.0f && maximum > 990.0f && fabs(mean) < 20.0;
}

static bool test_initialized_values(void) {
    DistanceVectors vectors = {0};
    if (!allocate_vectors(&vectors, TEST_LENGTH)) {
        return false;
    }
    const size_t bytes = TEST_LENGTH * sizeof(float);
    memset(vectors.c_distances, 0x7F, bytes);
    memset(vectors.asm_distances, 0x7F, bytes);
    initialize_vectors(&vectors, 42);

    bool passed = check_coordinates(vectors.x1, TEST_LENGTH) &&
                  check_coordinates(vectors.x2, TEST_LENGTH) &&
                  check_coordinates(vectors.y1, TEST_LENGTH) &&
                  check_coordinates(vectors.y2, TEST_LENGTH);

    /* Each input is filled from its own draws, not copied from another. */
    passed = passed && memcmp(vectors.x1, vectors.x2, bytes) != 0 &&
             memcmp(vectors.x1, vectors.y1, bytes) != 0 &&
             memcmp(vectors.y1, vectors.y2, bytes) != 0;

    for (size_t i = 0; passed && i < TEST_LENGTH; ++i) {
        passed = vectors.c_distances[i] == 0.0f && vectors.asm_distances[i] == 0.0f;
    }
    free_vectors(&vectors);
    return passed;
}

int main(void) {
    const struct {
        const char *name;
        bool (*run)(void);
    } tests[] = {
        {"byte counts and overflow", test_byte_counts},
        {"available memory check", test_memory_check},
        {"invalid allocations", test_invalid_allocations},
        {"free and reset", test_free_resets},
        {"seeded repeatability", test_seeded_repeatability},
        {"coordinate range and zeroed outputs", test_initialized_values},
    };

    bool all_passed = true;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        const bool passed = tests[i].run();
        printf("%s: %s\n", passed ? "PASS" : "FAIL", tests[i].name);
        all_passed = all_passed && passed;
    }
    puts(all_passed ? "Vector tests passed." : "Vector tests failed.");
    return all_passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
