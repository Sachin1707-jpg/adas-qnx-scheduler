
#include "depth_scheduler.hpp"

#include <iomanip>
#include <iostream>
#include <time.h>

long long get_time_ns()
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000000000LL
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

    const int total_frames = 6;


    long long total_time = 0;
    long long min_time = 0;
    long long max_time = 0;

    std::cout << "QNX C++ Depth Scheduler Timing Test\n\n";

    std::cout
        << "Frame | Motion | Depth Run | High Motion"
        << " | Interval | Next Frame | Time (ns)\n";

    std::cout
        << "------------------------------------------------------------\n";

    for (int i = 0; i < total_frames; ++i) {

        const int frame_count = i + 1;

        long long start_time = get_time_ns();

        SchedulerResult result = scheduler.update(
            frame_count,
            motion[i],
            processing_time[i],
            target_frame_time
        );

        long long end_time = get_time_ns();

        long long elapsed = end_time - start_time;


        total_time += elapsed;

        if (i == 0) {
            min_time = elapsed;
            max_time = elapsed;
        } else {
            if (elapsed < min_time)
                min_time = elapsed;

            if (elapsed > max_time)
                max_time = elapsed;
        }

        std::cout
            << std::setw(5) << frame_count << " | "
            << std::fixed << std::setprecision(2)
            << std::setw(6) << motion[i] << " | "
            << std::setw(9)
            << (result.run_depth_now ? "YES" : "NO")
            << " | "
            << std::setw(11)
            << (result.high_motion ? "YES" : "NO")
            << " | "
            << std::setw(8) << result.depth_interval
            << " | "
            << std::setw(10) << result.next_depth_frame
            << " | "
            << elapsed << '\n';
    }

    double average_time =
        static_cast<double>(total_time) / total_frames;

    std::cout << "\n===== QNX TIMING SUMMARY =====\n";

    std::cout << "Total frames       : " << total_frames << '\n';
    std::cout << "Average time (ns)  : " << average_time << '\n';
    std::cout << "Minimum time (ns)  : " << min_time << '\n';
    std::cout << "Maximum time (ns)  : " << max_time << '\n';

    std::cout << "==============================\n";

    return 0;
}
