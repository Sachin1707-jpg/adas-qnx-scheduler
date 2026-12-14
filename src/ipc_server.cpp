
#include "depth_scheduler.hpp"

#include <iostream>
#include <cerrno>
#include <cstring>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <unistd.h>

using namespace std;

static const char* SERVER_NAME = "adas_scheduler";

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

int main()
{
    cout << "====================================\n";
    cout << "QNX ADAS SEPARATE IPC SERVER\n";
    cout << "====================================\n";
    cout << "Server PID: " << getpid() << endl;

    // Create a named QNX channel
    name_attach_t* attachment = name_attach(
        nullptr,
        SERVER_NAME,
        0
    );

    if (attachment == nullptr)
    {
        perror("name_attach failed");
        return 1;
    }

    cout << "[SERVER] Named channel created.\n";
    cout << "[SERVER] Server name: "
         << SERVER_NAME << endl;
    cout << "[SERVER] Waiting for client requests...\n";

    DepthScheduler scheduler;

    int successful_requests = 0;
    bool running = true;

    while (running)
    {
        IPCRequest request{};

        int rcvid = MsgReceive(
            attachment->chid,
            &request,
            sizeof(request),
            nullptr
        );

        if (rcvid == -1)
        {
            if (errno == EINTR)
                continue;

            perror("MsgReceive failed");
            break;
        }

        IPCResponse response{};

        if (request.type == SHUTDOWN_REQUEST)
        {
            response.status = 0;

            if (MsgReply(
                    rcvid,
                    EOK,
                    &response,
                    sizeof(response)
                ) == -1)
            {
                perror("Shutdown MsgReply failed");
            }

            cout << "[SERVER] Shutdown request received.\n";
            running = false;
            continue;
        }

        if (request.type != SCHEDULER_REQUEST)
        {
            response.status = -1;

            MsgReply(
                rcvid,
                EOK,
                &response,
                sizeof(response)
            );

            continue;
        }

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

        successful_requests++;
    }

    cout << "\n[SERVER] Successful requests: "
         << successful_requests << endl;

    cout << "[SERVER] Detaching named channel...\n";

    if (name_detach(attachment, 0) == -1)
    {
        perror("name_detach failed");
        return 1;
    }

    cout << "[SERVER] Server stopped.\n";

    return 0;
}
