#ifndef DISTANCE_H
#define DISTANCE_H

#include <stddef.h>

/*
 * Both kernels write the Euclidean distance from (x1[i], y1[i]) to
 * (x2[i], y2[i]) into distances[i] for each index below vector_length.
 *
 * The caller owns all buffers. The kernels borrow them for the call and
 * treat x1, x2, y1 and y2 as read-only. If vector_length is zero, both
 * kernels return without accessing any buffer. All pointers may then be NULL.
 *
 * For positive lengths, the caller must check the allocation size for
 * overflow and validate that each pointer is non-null and spans at least
 * vector_length floats. The output range must be writable and must not
 * overlap any input range. Input ranges may overlap one another.
 *
 * Windows x64 argument order and locations at entry, before RSP changes
 *
 *   1. vector_length   RCX           (64-bit size_t)
 *   2. x1              RDX
 *   3. x2              R8
 *   4. y1              R9
 *   5. y2              [RSP + 28h]   (40 bytes)
 *   6. distances       [RSP + 30h]   (48 bytes)
 *
 * Export calculate_distances_asm with C linkage. Use 64-bit addressing
 * with 4-byte float elements. Preserve nonvolatile registers and account
 * for any stack adjustment when locating arguments and aligning the stack.
 */
void calculate_distances_c(
    size_t vector_length,
    const float *x1,
    const float *x2,
    const float *y1,
    const float *y2,
    float *distances
);

void calculate_distances_asm(
    size_t vector_length,
    const float *x1,
    const float *x2,
    const float *y1,
    const float *y2,
    float *distances
);

#endif
