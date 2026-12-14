
#include "depth_scheduler.hpp"

#include <iostream>
#include <time.h>
#include <unistd.h>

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

    std::cout << "QNX ADAS RESOURCE MONITOR TEST\n";
    std::cout << "PID: " << getpid() << '\n';
    std::cout << "Monitoring duration: 120 seconds\n";
    std::cout << "Scheduler running continuously...\n";
    std::cout.flush();

    struct timespec delay;
    delay.tv_sec = 0;
    delay.tv_nsec = 1000000; // 1 millisecond

    long long iteration = 0;

    const long long total_iterations = 120000;

    while (iteration < total_iterations)
    {
        int index = iteration % pattern_size;

        scheduler.update(
            static_cast<int>(iteration + 1),
            motion[index],
            processing_time[index],
            target_frame_time
        );

        iteration++;

        nanosleep(&delay, nullptr);

        if (iteration % 10000 == 0)
        {
            std::cout << "Iterations completed: "
                      << iteration << '\n';
            std::cout.flush();
        }
    }

    std::cout << "Monitoring test completed.\n";

    return 0;
}
