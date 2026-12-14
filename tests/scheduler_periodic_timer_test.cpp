
#include "depth_scheduler.hpp"

#include <iostream>
#include <pthread.h>
#include <time.h>
#include <cstring>

void* scheduler_worker(void*)
{
    DepthScheduler scheduler;

    const double motion[] = {
        0.00, 0.05, 0.06, 0.15, 0.04, 0.03
    };

    const double processing_time[] = {
        0.40, 0.20, 0.22, 0.30, 0.25, 0.20
    };

    const double target_frame_time = 0.1;
    const int total_frames = 20;

    struct timespec next_time;
    clock_gettime(CLOCK_MONOTONIC, &next_time);

    std::cout << "\nQNX PERIODIC TIMER TEST\n";
    std::cout << "Period: 100 ms\n";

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
            return nullptr;
        }

        int index = i % 6;

        scheduler.update(
            i + 1,
            motion[index],
            processing_time[index],
            target_frame_time
        );

        std::cout << "Frame " << i + 1
                  << " executed at periodic interval.\n";
    }

    std::cout << "Periodic timer test completed.\n";
    return nullptr;
}

int main()
{
    pthread_t worker;

    int result = pthread_create(
        &worker,
        nullptr,
        scheduler_worker,
        nullptr
    );

    if (result != 0)
    {
        std::cerr << "Thread creation failed: "
                  << strerror(result) << '\n';
        return 1;
    }

    pthread_join(worker, nullptr);

    return 0;
}
