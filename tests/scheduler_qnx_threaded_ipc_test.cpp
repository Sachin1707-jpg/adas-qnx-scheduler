
#include "depth_scheduler.hpp"

#include <iostream>
#include <iomanip>
#include <pthread.h>
#include <cstring>
#include <cerrno>
#include <sys/neutrino.h>
#include <unistd.h>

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

// QNX IPC server
void* schedulerServer(void* argument)
{
    ServerContext* context =
        static_cast<ServerContext*>(argument);

    DepthScheduler scheduler;

    cout << "[SERVER] QNX IPC server started."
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
            perror("[SERVER] MsgReceive failed");
            break;
        }

        IPCResponse response{};

        if (request.type == SHUTDOWN_REQUEST)
        {
            response.status = 0;

            MsgReply(
                rcvid,
                EOK,
                &response,
                sizeof(response)
            );

            cout << "[SERVER] Shutdown request received."
                 << endl;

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
                perror("[SERVER] MsgReply failed");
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

    cout << "[SERVER] Server stopped." << endl;

    return nullptr;
}

int main()
{
    cout << "====================================\n";
    cout << "QNX ADAS IPC SCHEDULER TEST\n";
    cout << "====================================\n";

    // Step 1: Create QNX communication channel
    int channel_id = ChannelCreate(0);

    if (channel_id == -1)
    {
        perror("ChannelCreate failed");
        return 1;
    }

    cout << "[MAIN] Channel created: "
         << channel_id << endl;

    ServerContext context;
    context.channel_id = channel_id;

    // Step 2: Start scheduler server thread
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

    // Step 3: Connect client to server channel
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

    cout << "[CLIENT] Connected to scheduler server."
         << endl;

    const double motions[] = {
        0.03, 0.08, 0.13, 0.16, 0.05,
        0.10, 0.15, 0.04, 0.12, 0.18
    };

    const double processing_times[] = {
        0.04, 0.07, 0.09, 0.12, 0.05,
        0.08, 0.11, 0.03, 0.10, 0.14
    };

    const double target_frame_time = 0.10;

    int successful_requests = 0;

    cout << "\n========== IPC TEST RESULTS ==========\n";

    // Step 4: Send scheduler requests
    for (int frame = 1; frame <= 10; frame++)
    {
        IPCRequest request{};

        request.type = SCHEDULER_REQUEST;
        request.frame_count = frame;
        request.motion_score = motions[frame - 1];
        request.processing_time =
            processing_times[frame - 1];

        request.target_frame_time =
            target_frame_time;

        request.depth_enabled = 1;

        IPCResponse response{};

        int result = MsgSend(
            connection_id,
            &request,
            sizeof(request),
            &response,
            sizeof(response)
        );

        if (result == -1)
        {
            perror("[CLIENT] MsgSend failed");
            continue;
        }

        if (response.status != 0)
        {
            cout << "[CLIENT] Invalid server response."
                 << endl;
            continue;
        }

        successful_requests++;

        cout << "Frame: " << frame
             << " | Motion: " << request.motion_score
             << " | Depth: "
             << (response.run_depth_now ? "RUN" : "SKIP")
             << " | High Motion: "
             << (response.high_motion ? "YES" : "NO")
             << " | Interval: "
             << response.depth_interval
             << " | Next Frame: "
             << response.next_depth_frame
             << endl;
    }

    // Step 5: Send shutdown request
    IPCRequest shutdown_request{};
    shutdown_request.type = SHUTDOWN_REQUEST;

    IPCResponse shutdown_response{};

    if (MsgSend(
            connection_id,
            &shutdown_request,
            sizeof(shutdown_request),
            &shutdown_response,
            sizeof(shutdown_response)
        ) == -1)
    {
        perror("[CLIENT] Shutdown MsgSend failed");
    }

    pthread_join(server_thread, nullptr);

    // Step 6: Release QNX IPC resources
    ConnectDetach(connection_id);
    ChannelDestroy(channel_id);

    cout << "\n====================================\n";
    cout << "QNX IPC TEST COMPLETED\n";
    cout << "====================================\n";

    cout << "Successful IPC requests: "
         << successful_requests << "/10" << endl;

    cout << "Channel ID: "
         << channel_id << endl;

    cout << "IPC mechanism: QNX MsgSend/MsgReceive/MsgReply"
         << endl;

    cout << "====================================\n";

    return (successful_requests == 10) ? 0 : 1;
}
