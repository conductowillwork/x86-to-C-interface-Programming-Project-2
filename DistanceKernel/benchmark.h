#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "vectors.h"
#include "verification.h"

#define BENCHMARK_RUNS 30

/*
 * Runs the kernel BENCHMARK_RUNS times on the vectors, writing into distances,
 * and returns the average time of one call in milliseconds. Only the kernel
 * call is timed.
 */
double measure_average_time_ms(
    DistanceKernel kernel, const DistanceVectors *vectors, float *distances
);

#endif
