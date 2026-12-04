#ifndef VECTORS_H
#define VECTORS_H

#include <stdbool.h>
#include <stddef.h>

/* Inputs X1, X2, Y1, Y2 and one output vector Z for each kernel. */
typedef struct {
    size_t vector_length;
    float *x1;
    float *x2;
    float *y1;
    float *y2;
    float *c_distances;
    float *asm_distances;
} DistanceVectors;

/* Bytes needed for all six vectors of the given length. */
size_t calculate_vectors_bytes(size_t vector_length);

/* Free physical memory reported by Windows, in bytes. */
unsigned long long query_available_memory(void);

/* Allocates the six vectors on the heap. Returns false if any allocation fails. */
bool allocate_vectors(DistanceVectors *vectors, size_t vector_length);

/* Fills X1, X2, Y1 and Y2 with random values in [-1000, 1000] and clears both Z vectors. */
void initialize_vectors(DistanceVectors *vectors);

void free_vectors(DistanceVectors *vectors);

#endif
