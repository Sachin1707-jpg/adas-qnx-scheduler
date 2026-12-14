
#include "depth_scheduler.hpp"

#include <iostream>
#include <iomanip>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <signal.h>
#include <errno.h>
#include <sys/procmgr.h>

using namespace std;

static double toSeconds(const timespec& t)
{
    return static_cast<double>(t.tv_sec) +
           static_cast<double>(t.tv_nsec) / 1e9;
}

int main()
{
    const int MONITOR_DURATION = 60;
    const int SAMPLE_INTERVAL = 5;

    const pid_t process_id = getpid();

    cout << "====================================\n";
    cout << "QNX ADAS CPU & MEMORY MONITOR TEST\n";
    cout << "====================================\n";

    cout << "Process ID: " << process_id << endl;
    cout << "Monitoring duration: "
         << MONITOR_DURATION << " seconds\n";
    cout << "Workload: Synthetic scheduler stress test\n";

    // Register private-memory measurement for this process.
    struct sigevent event;
    SIGEV_NONE_INIT(&event);

    int memory_handle = procmgr_value_notify_add(
        PROCMGR_VALUE_PRIVATE_MEM,
        static_cast<int>(process_id),
        0,
        &event
    );

    if (memory_handle == -1)
    {
        perror("Memory monitoring registration failed");
        return 1;
    }

    DepthScheduler scheduler;

    const double motions[] = {
        0.03, 0.08, 0.13, 0.16, 0.05, 0.10
    };

    const double processing_times[] = {
        0.04, 0.07, 0.09, 0.12, 0.05, 0.08
    };

    const double target_frame_time = 0.10;

    timespec wall_start{}, wall_now{};
    timespec cpu_start{}, cpu_now{};

    if (clock_gettime(CLOCK_MONOTONIC, &wall_start) == -1 ||
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_start) == -1)
    {
        perror("clock_gettime");
        procmgr_event_notify_delete(memory_handle);
        return 1;
    }

    int frame = 0;
    int next_sample = SAMPLE_INTERVAL;

    cout << fixed << setprecision(3);

    while (true)
    {
        clock_gettime(CLOCK_MONOTONIC, &wall_now);

        double elapsed =
            toSeconds(wall_now) - toSeconds(wall_start);

        if (elapsed >= MONITOR_DURATION)
            break;

        int index = frame % 6;

        scheduler.update(
            frame + 1,
            motions[index],
            processing_times[index],
            target_frame_time
        );

        frame++;

        if (elapsed >= next_sample)
        {
            clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_now);

            double wall_elapsed =
                toSeconds(wall_now) - toSeconds(wall_start);

            double cpu_elapsed =
                toSeconds(cpu_now) - toSeconds(cpu_start);

            double cpu_percent =
                (wall_elapsed > 0.0)
                ? (cpu_elapsed / wall_elapsed) * 100.0
                : 0.0;

            uint64_t private_memory =
                procmgr_value_current(memory_handle);

            cout << "\n--- Sample at "
                 << elapsed << " seconds ---\n";

            cout << "Process ID: "
                 << process_id << endl;

            cout << "CPU utilization: "
                 << cpu_percent
                 << " % (one-core basis)\n";

            cout << "Process CPU time: "
                 << cpu_elapsed << " seconds\n";

            if (private_memory != UINT64_MAX)
            {
                double memory_kb =
                    static_cast<double>(private_memory) / 1024.0;

                double memory_mb =
                    memory_kb / 1024.0;

                cout << "Private memory reservation: "
                     << private_memory << " bytes\n";

                cout << "Private memory: "
                     << memory_kb << " KB ("
                     << memory_mb << " MB)\n";
            }
            else
            {
                cout << "Private memory reading failed\n";
            }

            cout << "Fuzzy calls: "
                 << scheduler.fuzzy_call_count() << endl;

            next_sample += SAMPLE_INTERVAL;
        }

        timespec pause_time{};
        pause_time.tv_sec = 0;
        pause_time.tv_nsec = 1000000;

        nanosleep(&pause_time, nullptr);
    }

    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_now);

    double total_cpu =
        toSeconds(cpu_now) - toSeconds(cpu_start);

    double average_cpu =
        (total_cpu / MONITOR_DURATION) * 100.0;

    uint64_t final_memory =
        procmgr_value_current(memory_handle);

    cout << "\n====================================\n";
    cout << "MONITORING TEST COMPLETED\n";
    cout << "====================================\n";

    cout << "Process ID: "
         << process_id << endl;

    cout << "Total scheduler iterations: "
         << frame << endl;

    cout << "Fuzzy function calls: "
         << scheduler.fuzzy_call_count() << endl;

    cout << "Total CPU time: "
         << total_cpu << " seconds\n";

    cout << "Average CPU utilization: "
         << average_cpu
         << " % (one-core basis)\n";

    if (final_memory != UINT64_MAX)
    {
        cout << "Final private memory: "
             << final_memory / 1024.0
             << " KB\n";
    }
    else
    {
        cout << "Final private memory: unavailable\n";
    }

    cout << "Monitoring duration: "
         << MONITOR_DURATION << " seconds\n";

    procmgr_event_notify_delete(memory_handle);

    cout << "====================================\n";

    return 0;
}
