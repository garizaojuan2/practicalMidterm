#ifndef TIMING_H
#define TIMING_H

#include <ctime>
#include <chrono>

struct Timings {
    double cpu_ms;
    double wall_ms;
};

static inline void tic(struct timespec& cpu_t0, std::chrono::high_resolution_clock::time_point& w0){
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_t0);
    w0 = std::chrono::high_resolution_clock::now();
}
static inline Timings toc(const struct timespec& cpu_t0, const std::chrono::high_resolution_clock::time_point& w0){
    struct timespec cpu_t1;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_t1);
    long long dns = (cpu_t1.tv_sec - cpu_t0.tv_sec)*1000000000LL + (cpu_t1.tv_nsec - cpu_t0.tv_nsec);
    auto w1 = std::chrono::high_resolution_clock::now();
    double wall = std::chrono::duration<double,std::milli>(w1 - w0).count();
    Timings t{ dns/1e6, wall };
    return t;
}

#endif
