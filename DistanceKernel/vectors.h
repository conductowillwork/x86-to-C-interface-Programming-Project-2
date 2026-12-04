#ifndef VECTORS_H
#define VECTORS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define COORDINATE_MIN (-1000.0f)
#define COORDINATE_MAX 1000.0f

/* Six float buffers per size: four coordinate inputs and one output per kernel. */
#define DISTANCE_VECTOR_COUNT 6

/* A size runs only if its buffers fit in this share of available physical memory. */
#define VECTOR_MEMORY_LIMIT_PERCENT 90

/*
 * The inputs shared by both kernels and a separate output for each kernel.
 * Every buffer holds vector_length floats. The caller owns the struct and
 * releases it with free_vectors.
 */
typedef struct {
    size_t vector_length;
    float *x1;
    float *x2;
    float *y1;
    float *y2;
    float *c_distances;
    float *asm_distances;
} DistanceVectors;

typedef struct {
    size_t required_bytes;               /* 0 if the total would overflow size_t */
    unsigned long long available_bytes;  /* 0 if Windows could not report it */
    bool is_sufficient;
} VectorMemoryCheck;

/* Bytes for DISTANCE_VECTOR_COUNT float buffers, or 0 if the total overflows. */
size_t calculate_vectors_bytes(size_t vector_length);

/*
 * Compares the bytes needed for vector_length with the physical memory
 * Windows reports as available, keeping VECTOR_MEMORY_LIMIT_PERCENT as the
 * ceiling so the benchmark does not depend on paging.
 */
VectorMemoryCheck check_vector_memory(size_t vector_length);

/*
 * Allocates all six buffers on the heap. Returns false, leaving every pointer
 * NULL and vector_length 0, if vector_length is zero, the byte count overflows
 * or any allocation fails. Buffers allocated before a failure are freed.
 */
bool allocate_vectors(DistanceVectors *vectors, size_t vector_length);

/*
 * Fills x1, x2, y1 and y2, in that order, with uniform pseudorandom
 * coordinates in [COORDINATE_MIN, COORDINATE_MAX) from one seeded generator,
 * then zeroes both outputs so every page is in use before timing starts.
 * The same seed and length always produce the same inputs on any platform.
 */
void initialize_vectors(DistanceVectors *vectors, uint64_t seed);

/* Frees every buffer and resets the struct. Safe to call more than once. */
void free_vectors(DistanceVectors *vectors);

#endif
