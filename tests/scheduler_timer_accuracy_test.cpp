
#include "depth_scheduler.hpp"

#include <iostream>
#include <time.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstring>

double timeDiffMs(
    const timespec& start,
    const timespec& end)
{
    long long seconds = end.tv_sec - start.tv_sec;
    long long nanoseconds = end.tv_nsec - start.tv_nsec;

    return seconds * 1000.0 + nanoseconds / 1000000.0;
}

int main()
{
    DepthScheduler scheduler;

    const double motion[] = {
        0.00, 0.05, 0.06, 0.15, 0.04, 0.03
    };

    const double processing_time[] = {
        0.40, 0.20, 0.22, 0.30, 0.25, 0.20
    };

    const double target_frame_time = 0.1;
    const double target_period_ms = 100.0;
    const int total_frames = 20;

    std::vector<double> intervals;

    timespec next_time;
    timespec previous_time;

    clock_gettime(CLOCK_MONOTONIC, &next_time);
    previous_time = next_time;

    std::cout << "QNX TIMER ACCURACY TEST\n";
    std::cout << "Target interval: 100 ms\n\n";

    for (int i = 0; i < total_frames; i++)
    {
        next_time.tv_nsec += 100000000;

        if (next_time.tv_nsec >= 1000000000)
        {
            next_time.tv_sec++;
            next_time.tv_nsec -= 1000000000;
        }

        int result;

        do
        {
            result = clock_nanosleep(
                CLOCK_MONOTONIC,
                TIMER_ABSTIME,
                &next_time,
                nullptr
            );
        }
        while (result == EINTR);

        if (result != 0)
        {
            std::cerr << "Timer error: "
                      << strerror(result) << '\n';
            return 1;
        }

        timespec current_time;
        clock_gettime(CLOCK_MONOTONIC, &current_time);

        double interval = timeDiffMs(
            previous_time,
            current_time
        );

        intervals.push_back(interval);
        previous_time = current_time;

        int index = i % 6;

        scheduler.update(
            i + 1,
            motion[index],
            processing_time[index],
            target_frame_time
        );

        std::cout << "Frame " << i + 1
                  << " | Interval: " << interval
                  << " ms | Jitter: "
                  << std::abs(interval - target_period_ms)
                  << " ms\n";
    }

    double total = 0.0;
    double min_interval = intervals[0];
    double max_interval = intervals[0];

    for (double value : intervals)
    {
        total += value;
        min_interval = std::min(min_interval, value);
        max_interval = std::max(max_interval, value);
    }

    double average = total / intervals.size();

    std::cout << "\n===== TIMER SUMMARY =====\n";
    std::cout << "Frames measured: " << intervals.size() << '\n';
    std::cout << "Average interval: " << average << " ms\n";
    std::cout << "Minimum interval: " << min_interval << " ms\n";
    std::cout << "Maximum interval: " << max_interval << " ms\n";
    std::cout << "Average absolute jitter: "
              << [&]() {
                    double sum = 0.0;
                    for (double value : intervals)
                        sum += std::abs(value - target_period_ms);
                    return sum / intervals.size();
                 }() << " ms\n";

    return 0;
}
