
#include "depth_scheduler.hpp"

#include <iostream>
#include <pthread.h>
#include <sched.h>
#include <cstring>

void* scheduler_worker(void* arg)
{
    DepthScheduler scheduler;

    // Request real-time round-robin scheduling
    sched_param param;
    param.sched_priority = 20;

    int result = pthread_setschedparam(
        pthread_self(),
        SCHED_RR,
        &param
    );

    if (result == 0)
    {
        std::cout << "Real-time scheduling enabled.\n";
    }
    else
    {
        std::cout << "Priority change failed: "
                  << strerror(result) << '\n';
    }

    // Read back the actual scheduling policy and priority
    int policy;
    sched_param actual_param;

    result = pthread_getschedparam(
        pthread_self(),
        &policy,
        &actual_param
    );

    if (result == 0)
    {
        std::cout << "Thread priority: "
                  << actual_param.sched_priority << '\n';

        std::cout << "Scheduling policy: "
                  << (policy == SCHED_RR ? "SCHED_RR" :
                      policy == SCHED_FIFO ? "SCHED_FIFO" :
                      "OTHER") << '\n';
    }

    const double motion[] = {
        0.00, 0.05, 0.06, 0.15, 0.04, 0.03
    };

    const double processing_time[] = {
        0.40, 0.20, 0.22, 0.30, 0.25, 0.20
    };

    const double target_frame_time = 0.1;

    std::cout << "\nQNX REAL-TIME SCHEDULER TEST\n";

    for (int i = 0; i < 6; i++)
    {
        scheduler.update(
            i + 1,
            motion[i],
            processing_time[i],
            target_frame_time
        );

        std::cout << "Frame " << i + 1
                  << " processed by scheduler.\n";
    }

    return nullptr;
}

int main()
{
    pthread_t worker;

    std::cout << "Starting QNX scheduler thread...\n";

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

    std::cout << "\nTest completed.\n";

    return 0;
}
