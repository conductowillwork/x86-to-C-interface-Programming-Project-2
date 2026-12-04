#include "benchmark.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

double measure_average_time_ms(
    DistanceKernel kernel, const DistanceVectors *vectors, float *distances
) {
    LARGE_INTEGER frequency;
    LARGE_INTEGER start;
    LARGE_INTEGER stop;
    double total_time_ms = 0.0;

    QueryPerformanceFrequency(&frequency);
    for (int run = 0; run < BENCHMARK_RUNS; ++run) {
        QueryPerformanceCounter(&start);
        kernel(vectors->vector_length, vectors->x1, vectors->x2, vectors->y1, vectors->y2,
               distances);
        QueryPerformanceCounter(&stop);
        total_time_ms +=
            (double)(stop.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
    }
    return total_time_ms / BENCHMARK_RUNS;
}
