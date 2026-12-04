#include "vectors.h"

#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

size_t calculate_vectors_bytes(size_t vector_length) {
    const size_t bytes_per_element = DISTANCE_VECTOR_COUNT * sizeof(float);
    if (vector_length > SIZE_MAX / bytes_per_element) {
        return 0;
    }
    return vector_length * bytes_per_element;
}

VectorMemoryCheck check_vector_memory(size_t vector_length) {
    VectorMemoryCheck check = {0};
    check.required_bytes = calculate_vectors_bytes(vector_length);

    MEMORYSTATUSEX status = {0};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        check.available_bytes = status.ullAvailPhys;
    }

    const unsigned long long usable_bytes =
        check.available_bytes / 100 * VECTOR_MEMORY_LIMIT_PERCENT;
    check.is_sufficient = check.required_bytes > 0 && check.required_bytes <= usable_bytes;
    return check;
}

bool allocate_vectors(DistanceVectors *vectors, size_t vector_length) {
    if (vectors == NULL) {
        return false;
    }
    *vectors = (DistanceVectors){0};
    if (vector_length == 0 || calculate_vectors_bytes(vector_length) == 0) {
        return false;
    }

    float **buffers[DISTANCE_VECTOR_COUNT] = {
        &vectors->x1, &vectors->x2, &vectors->y1, &vectors->y2,
        &vectors->c_distances, &vectors->asm_distances,
    };
    const size_t buffer_bytes = vector_length * sizeof(float);
    for (size_t i = 0; i < DISTANCE_VECTOR_COUNT; ++i) {
        *buffers[i] = malloc(buffer_bytes);
        if (*buffers[i] == NULL) {
            free_vectors(vectors);
            return false;
        }
    }
    vectors->vector_length = vector_length;
    return true;
}

/*
 * SplitMix64 (Steele, Lea and Flood, 2014). Integer-only, so a seed gives
 * the same sequence with any compiler, unlike rand(), whose range and
 * sequence differ between C libraries (MSVC's RAND_MAX is only 32767).
 */
static uint64_t next_random(uint64_t *state) {
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

static float next_coordinate(uint64_t *state) {
    /* The top 24 bits fit a float mantissa exactly, giving a value in [0, 1). */
    const float unit = (float)(next_random(state) >> 40) * (1.0f / 16777216.0f);
    return COORDINATE_MIN + (COORDINATE_MAX - COORDINATE_MIN) * unit;
}

static void fill_coordinates(float *coordinates, size_t vector_length, uint64_t *state) {
    for (size_t i = 0; i < vector_length; ++i) {
        coordinates[i] = next_coordinate(state);
    }
}

void initialize_vectors(DistanceVectors *vectors, uint64_t seed) {
    if (vectors == NULL || vectors->vector_length == 0) {
        return;
    }

    const size_t vector_length = vectors->vector_length;
    uint64_t state = seed;
    fill_coordinates(vectors->x1, vector_length, &state);
    fill_coordinates(vectors->x2, vector_length, &state);
    fill_coordinates(vectors->y1, vector_length, &state);
    fill_coordinates(vectors->y2, vector_length, &state);

    /* Writing the outputs now keeps first-touch page faults out of the timed calls. */
    memset(vectors->c_distances, 0, vector_length * sizeof(float));
    memset(vectors->asm_distances, 0, vector_length * sizeof(float));
}

void free_vectors(DistanceVectors *vectors) {
    if (vectors == NULL) {
        return;
    }
    free(vectors->x1);
    free(vectors->x2);
    free(vectors->y1);
    free(vectors->y2);
    free(vectors->c_distances);
    free(vectors->asm_distances);
    *vectors = (DistanceVectors){0};
}
