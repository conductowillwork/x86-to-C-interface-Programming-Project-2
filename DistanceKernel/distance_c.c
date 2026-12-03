#include "distance.h"

#include <math.h>

void calculate_distances_c(
    size_t vector_length,
    const float *x1,
    const float *x2,
    const float *y1,
    const float *y2,
    float *distances
) {
    /* Keep the MSVC loop scalar for comparison with the assembly kernel. */
#if defined(_MSC_VER) && !defined(__clang__)
#pragma loop(no_vector)
#endif
    for (size_t i = 0; i < vector_length; ++i) {
        const float dx = x2[i] - x1[i];
        const float dy = y2[i] - y1[i];
        distances[i] = sqrtf(dx * dx + dy * dy);
    }
}
