#include "vectors.h"

#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define VECTOR_COUNT 6
#define RANDOM_SEED 42

size_t calculate_vectors_bytes(size_t vector_length) {
    return VECTOR_COUNT * vector_length * sizeof(float);
}

unsigned long long query_available_memory(void) {
    MEMORYSTATUSEX status = {0};
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return status.ullAvailPhys;
}

bool allocate_vectors(DistanceVectors *vectors, size_t vector_length) {
    const size_t bytes = vector_length * sizeof(float);
    vectors->vector_length = vector_length;
    vectors->x1 = malloc(bytes);
    vectors->x2 = malloc(bytes);
    vectors->y1 = malloc(bytes);
    vectors->y2 = malloc(bytes);
    vectors->c_distances = malloc(bytes);
    vectors->asm_distances = malloc(bytes);

    if (vectors->x1 == NULL || vectors->x2 == NULL || vectors->y1 == NULL ||
        vectors->y2 == NULL || vectors->c_distances == NULL || vectors->asm_distances == NULL) {
        free_vectors(vectors);
        return false;
    }
    return true;
}

static float random_coordinate(void) {
    return (float)rand() / (float)RAND_MAX * 2000.0f - 1000.0f;
}

void initialize_vectors(DistanceVectors *vectors) {
    srand(RANDOM_SEED);
    for (size_t i = 0; i < vectors->vector_length; ++i) {
        vectors->x1[i] = random_coordinate();
        vectors->x2[i] = random_coordinate();
        vectors->y1[i] = random_coordinate();
        vectors->y2[i] = random_coordinate();
    }

    /* Writing Z once here keeps first-use memory setup out of the timed runs. */
    memset(vectors->c_distances, 0, vectors->vector_length * sizeof(float));
    memset(vectors->asm_distances, 0, vectors->vector_length * sizeof(float));
}

void free_vectors(DistanceVectors *vectors) {
    free(vectors->x1);
    free(vectors->x2);
    free(vectors->y1);
    free(vectors->y2);
    free(vectors->c_distances);
    free(vectors->asm_distances);
    vectors->x1 = NULL;
    vectors->x2 = NULL;
    vectors->y1 = NULL;
    vectors->y2 = NULL;
    vectors->c_distances = NULL;
    vectors->asm_distances = NULL;
}
