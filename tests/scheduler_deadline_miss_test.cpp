
#include "depth_scheduler.hpp"

#include <iostream>
#include <time.h>
#include <vector>
#include <algorithm>
#include <cstring>

double timeDiffMs(const timespec& start, const timespec& end)
{
    long long sec = end.tv_sec - start.tv_sec;
    long long nsec = end.tv_nsec - start.tv_nsec;

    return sec * 1000.0 + nsec / 1000000.0;
}

timespec addPeriod(timespec t, long nanoseconds)
{
    t.tv_nsec += nanoseconds;

    while (t.tv_nsec >= 1000000000L)
    {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }

    return t;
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
    const int total_frames = 100;
    const long period_ns = 100000000L;

    int on_time = 0;
    int deadline_misses = 0;
    double max_lateness_ms = 0.0;

    timespec next_release;
    clock_gettime(CLOCK_MONOTONIC, &next_release);

    std::cout << "QNX DEADLINE MISS DETECTION TEST\n";
    std::cout << "Period: 100 ms\n";
    std::cout << "Frames: " << total_frames << "\n\n";

    for (int i = 0; i < total_frames; i++)
    {
        next_release = addPeriod(next_release, period_ns);

        int result;
        do
        {
            result = clock_nanosleep(
                CLOCK_MONOTONIC,
                TIMER_ABSTIME,
                &next_release,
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

        int index = i % 6;

        scheduler.update(
            i + 1,
            motion[index],
            processing_time[index],
            target_frame_time
        );

        timespec completion;
        clock_gettime(CLOCK_MONOTONIC, &completion);

        timespec deadline = addPeriod(next_release, period_ns);

        double lateness = timeDiffMs(deadline, completion);

        if (lateness > 0.0)
        {
            deadline_misses++;
            max_lateness_ms =
                std::max(max_lateness_ms, lateness);
        }
        else
        {
            on_time++;
        }
    }

    double miss_percentage =
        (deadline_misses * 100.0) / total_frames;

    std::cout << "\n===== DEADLINE SUMMARY =====\n";
    std::cout << "Total frames: " << total_frames << '\n';
    std::cout << "On-time frames: " << on_time << '\n';
    std::cout << "Deadline misses: " << deadline_misses << '\n';
    std::cout << "Miss percentage: "
              << miss_percentage << "%\n";
    std::cout << "Maximum lateness: "
              << max_lateness_ms << " ms\n";

    return 0;
}
