
#include "depth_scheduler.hpp"

#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <numeric>
#include <pthread.h>
#include <cerrno>
#include <stdint.h>
#include <sys/neutrino.h>
#include <unistd.h>
#include <time.h>

using namespace std;

enum MessageType
{
    SCHEDULER_REQUEST = 1,
    SHUTDOWN_REQUEST = 2
};

struct IPCRequest
{
    int type;
    int frame_count;
    double motion_score;
    double processing_time;
    double target_frame_time;
    int depth_enabled;
};

struct IPCResponse
{
    int status;
    int run_depth_now;
    int high_motion;
    int depth_interval;
    int next_depth_frame;
    unsigned long long fuzzy_calls;
};

struct ServerContext
{
    int channel_id;
};

static uint64_t getTimeNs()
{
    timespec t{};

    clock_gettime(CLOCK_MONOTONIC, &t);

    return static_cast<uint64_t>(t.tv_sec) * 1000000000ULL
         + static_cast<uint64_t>(t.tv_nsec);
}

void* schedulerServer(void* argument)
{
    ServerContext* context =
        static_cast<ServerContext*>(argument);

    DepthScheduler scheduler;

    cout << "[SERVER] IPC benchmark server started."
         << endl;

    while (true)
    {
        IPCRequest request{};

        int rcvid = MsgReceive(
            context->channel_id,
            &request,
            sizeof(request),
            nullptr
        );

        if (rcvid == -1)
        {
            perror("MsgReceive failed");
            break;
        }

        IPCResponse response{};

        if (request.type == SHUTDOWN_REQUEST)
        {
            MsgReply(
                rcvid,
                EOK,
                &response,
                sizeof(response)
            );

            break;
        }

        if (request.type == SCHEDULER_REQUEST)
        {
            SchedulerResult result = scheduler.update(
                request.frame_count,
                request.motion_score,
                request.processing_time,
                request.target_frame_time,
                request.depth_enabled != 0
            );

            response.status = 0;
            response.run_depth_now = result.run_depth_now;
            response.high_motion = result.high_motion;
            response.depth_interval = result.depth_interval;
            response.next_depth_frame = result.next_depth_frame;
            response.fuzzy_calls = scheduler.fuzzy_call_count();

            if (MsgReply(
                    rcvid,
                    EOK,
                    &response,
                    sizeof(response)
                ) == -1)
            {
                perror("MsgReply failed");
                break;
            }
        }
        else
        {
            response.status = -1;

            MsgReply(
                rcvid,
                EOK,
                &response,
                sizeof(response)
            );
        }
    }

    cout << "[SERVER] IPC benchmark server stopped."
         << endl;

    return nullptr;
}

int main()
{
    const int WARMUP_REQUESTS = 100;
    const int TOTAL_REQUESTS = 10000;

    cout << "====================================\n";
    cout << "QNX ADAS IPC PERFORMANCE BENCHMARK\n";
    cout << "====================================\n";

    cout << "Process ID: " << getpid() << endl;
    cout << "Warm-up requests: "
         << WARMUP_REQUESTS << endl;
    cout << "Measured requests: "
         << TOTAL_REQUESTS << endl;

    int channel_id = ChannelCreate(0);

    if (channel_id == -1)
    {
        perror("ChannelCreate failed");
        return 1;
    }

    ServerContext context{channel_id};

    pthread_t server_thread;

    int thread_result = pthread_create(
        &server_thread,
        nullptr,
        schedulerServer,
        &context
    );

    if (thread_result != 0)
    {
        cerr << "pthread_create failed: "
             << thread_result << endl;

        ChannelDestroy(channel_id);
        return 1;
    }

    int connection_id = ConnectAttach(
        0,
        getpid(),
        channel_id,
        _NTO_SIDE_CHANNEL,
        0
    );

    if (connection_id == -1)
    {
        perror("ConnectAttach failed");

        pthread_cancel(server_thread);
        pthread_join(server_thread, nullptr);
        ChannelDestroy(channel_id);

        return 1;
    }

    cout << "[CLIENT] Connected successfully."
         << endl;

    const double motions[] = {
        0.03, 0.08, 0.13, 0.16, 0.05, 0.10
    };

    const double processing_times[] = {
        0.04, 0.07, 0.09, 0.12, 0.05, 0.08
    };

    const double target_frame_time = 0.10;

    IPCRequest request{};
    IPCResponse response{};

    int successful_requests = 0;
    int failed_requests = 0;

    // Warm-up phase
    cout << "\nRunning warm-up..." << endl;

    for (int i = 0; i < WARMUP_REQUESTS; i++)
    {
        request.type = SCHEDULER_REQUEST;
        request.frame_count = i + 1;
        request.motion_score = motions[i % 6];
        request.processing_time = processing_times[i % 6];
        request.target_frame_time = target_frame_time;
        request.depth_enabled = 1;

        if (MsgSend(
                connection_id,
                &request,
                sizeof(request),
                &response,
                sizeof(response)
            ) == -1)
        {
            perror("Warm-up MsgSend failed");
            failed_requests++;
        }
    }

    // Measurement phase
    cout << "Starting 10000-request benchmark..."
         << endl;

    vector<uint64_t> latencies;
    latencies.reserve(TOTAL_REQUESTS);

    uint64_t benchmark_start = getTimeNs();

    for (int i = 0; i < TOTAL_REQUESTS; i++)
    {
        request.type = SCHEDULER_REQUEST;
        request.frame_count = i + 1;
        request.motion_score = motions[i % 6];
        request.processing_time = processing_times[i % 6];
        request.target_frame_time = target_frame_time;
        request.depth_enabled = 1;

        uint64_t start = getTimeNs();

        int result = MsgSend(
            connection_id,
            &request,
            sizeof(request),
            &response,
            sizeof(response)
        );

        uint64_t end = getTimeNs();

        if (result == -1 || response.status != 0)
        {
            failed_requests++;
            continue;
        }

        latencies.push_back(end - start);
        successful_requests++;
    }

    uint64_t benchmark_end = getTimeNs();

    // Send shutdown request
    IPCRequest shutdown_request{};
    shutdown_request.type = SHUTDOWN_REQUEST;

    IPCResponse shutdown_response{};

    MsgSend(
        connection_id,
        &shutdown_request,
        sizeof(shutdown_request),
        &shutdown_response,
        sizeof(shutdown_response)
    );

    pthread_join(server_thread, nullptr);

    ConnectDetach(connection_id);
    ChannelDestroy(channel_id);

    // Calculate statistics
    if (!latencies.empty())
    {
        sort(latencies.begin(), latencies.end());

        double total_ns = accumulate(
            latencies.begin(),
            latencies.end(),
            0.0
        );

        double average_ns =
            total_ns / latencies.size();

        uint64_t min_ns = latencies.front();
        uint64_t max_ns = latencies.back();

        size_t p95_index =
            (latencies.size() * 95 + 99) / 100 - 1;

        uint64_t p95_ns = latencies[p95_index];

        double total_time_seconds =
            static_cast<double>(
                benchmark_end - benchmark_start
            ) / 1e9;

        double throughput =
            successful_requests / total_time_seconds;

        cout << fixed << setprecision(3);

        cout << "\n====================================\n";
        cout << "IPC BENCHMARK RESULTS\n";
        cout << "====================================\n";

        cout << "Process ID: "
             << getpid() << endl;

        cout << "Total requests: "
             << TOTAL_REQUESTS << endl;

        cout << "Successful requests: "
             << successful_requests << endl;

        cout << "Failed requests: "
             << failed_requests << endl;

        cout << "Average latency: "
             << average_ns / 1000.0
             << " microseconds\n";

        cout << "Minimum latency: "
             << min_ns / 1000.0
             << " microseconds\n";

        cout << "Maximum latency: "
             << max_ns / 1000.0
             << " microseconds\n";

        cout << "P95 latency: "
             << p95_ns / 1000.0
             << " microseconds\n";

        cout << "Total benchmark time: "
             << total_time_seconds
             << " seconds\n";

        cout << "IPC throughput: "
             << throughput
             << " requests/second\n";

        cout << "====================================\n";
    }
    else
    {
        cout << "No successful requests measured."
             << endl;
    }

    return (successful_requests == TOTAL_REQUESTS &&
            failed_requests == 0) ? 0 : 1;
}
