
#include "depth_scheduler.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>
#include <time.h>

long long get_time_ns()
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        std::perror("clock_gettime failed");
        std::exit(EXIT_FAILURE);
    }

    return static_cast<long long>(ts.tv_sec) * 1000000000LL
           + ts.tv_nsec;
}

int main()
{
    DepthScheduler scheduler;

    const double target_frame_time = 0.1;

    const double motion[] = {
        0.00, 0.05, 0.06, 0.15, 0.04, 0.03
    };

    const double processing_time[] = {
        0.40, 0.20, 0.22, 0.30, 0.25, 0.20
    };

    const int pattern_size = 6;
    const int warmup_iterations = 1000;
    const int measured_iterations = 10000;

    std::cout << "QNX ADAS Scheduler Benchmark\n";
    std::cout << "============================\n";

    // Warm-up phase
    for (int i = 0; i < warmup_iterations; ++i) {
        int index = i % pattern_size;

        scheduler.update(
            i + 1,
            motion[index],
            processing_time[index],
            target_frame_time
        );
    }

    std::cout << "Warm-up iterations    : "
              << warmup_iterations << '\n';

    std::cout << "Measured iterations   : "
              << measured_iterations << '\n';

    std::vector<long long> execution_times;
    execution_times.reserve(measured_iterations);

    long double total_time = 0;

    // Measurement phase
    for (int i = 0; i < measured_iterations; ++i) {
        int index = i % pattern_size;

        long long start_time = get_time_ns();

        scheduler.update(
            warmup_iterations + i + 1,
            motion[index],
            processing_time[index],
            target_frame_time
        );

        long long end_time = get_time_ns();

        long long elapsed = end_time - start_time;

        execution_times.push_back(elapsed);
        total_time += elapsed;
    }

    // Sort measurements for percentile calculations
    std::sort(execution_times.begin(), execution_times.end());

    long long minimum_time = execution_times.front();
    long long maximum_time = execution_times.back();

    double average_time =
        static_cast<double>(total_time / measured_iterations);

    double median_time =
        (execution_times[4999] + execution_times[5000]) / 2.0;

    long long p95_time = execution_times[9499];

    std::cout << "\n===== QNX BENCHMARK RESULTS =====\n";

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Average time (ns)     : "
              << average_time << '\n';

    std::cout << "Minimum time (ns)     : "
              << minimum_time << '\n';

    std::cout << "Maximum time (ns)     : "
              << maximum_time << '\n';

    std::cout << "Median / P50 (ns)     : "
              << median_time << '\n';

    std::cout << "P95 time (ns)         : "
              << p95_time << '\n';

    std::cout << "\n===== MICROSECONDS =====\n";

    std::cout << "Average time (us)     : "
              << average_time / 1000.0 << '\n';

    std::cout << "Median time (us)      : "
              << median_time / 1000.0 << '\n';

    std::cout << "P95 time (us)         : "
              << p95_time / 1000.0 << '\n';

    std::cout << "================================\n";

    return 0;
}
