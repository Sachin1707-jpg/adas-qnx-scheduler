
#include "depth_scheduler.hpp"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>
#include <time.h>

long long get_time_ns()
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        std::cerr << "clock_gettime failed\n";
        std::exit(EXIT_FAILURE);
    }

    return static_cast<long long>(ts.tv_sec) * 1000000000LL
           + ts.tv_nsec;
}

long long percentile(const std::vector<long long>& values,
                     double p)
{
    size_t index = static_cast<size_t>(
        p * values.size() + 0.999999
    );

    if (index == 0)
        index = 1;

    if (index > values.size())
        index = values.size();

    return values[index - 1];
}

int main()
{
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
    const int total_runs = 3;

    std::cout << "QNX ADAS REPEATED BENCHMARK\n";
    std::cout << "===========================\n";
    std::cout << "Runs                 : " << total_runs << '\n';
    std::cout << "Warm-up per run      : "
              << warmup_iterations << '\n';
    std::cout << "Measured per run     : "
              << measured_iterations << '\n';

    for (int run = 1; run <= total_runs; ++run)
    {
        DepthScheduler scheduler;

        // Warm-up
        for (int i = 0; i < warmup_iterations; ++i)
        {
            int index = i % pattern_size;

            scheduler.update(
                i + 1,
                motion[index],
                processing_time[index],
                target_frame_time
            );
        }

        std::vector<long long> times;
        times.reserve(measured_iterations);

        long double total_time = 0;
        int over_1ms = 0;

        // Measured benchmark
        for (int i = 0; i < measured_iterations; ++i)
        {
            int index = i % pattern_size;

            long long start = get_time_ns();

            scheduler.update(
                warmup_iterations + i + 1,
                motion[index],
                processing_time[index],
                target_frame_time
            );

            long long end = get_time_ns();

            long long elapsed = end - start;

            times.push_back(elapsed);
            total_time += elapsed;

            if (elapsed > 1000000LL)
                over_1ms++;
        }

        std::sort(times.begin(), times.end());

        double average =
            static_cast<double>(
                total_time / measured_iterations
            );

        long long p50 = percentile(times, 0.50);
        long long p95 = percentile(times, 0.95);
        long long p99 = percentile(times, 0.99);

        std::cout << "\n===== RUN " << run << " =====\n";

        std::cout << std::fixed << std::setprecision(2);

        std::cout << "Average (ns)         : " << average << '\n';
        std::cout << "Minimum (ns)         : " << times.front() << '\n';
        std::cout << "P50 (ns)             : " << p50 << '\n';
        std::cout << "P95 (ns)             : " << p95 << '\n';
        std::cout << "P99 (ns)             : " << p99 << '\n';
        std::cout << "Maximum (ns)         : " << times.back() << '\n';
        std::cout << "Calls above 1 ms     : " << over_1ms << '\n';
    }

    std::cout << "\n===== BENCHMARK COMPLETE =====\n";

    return 0;
}
