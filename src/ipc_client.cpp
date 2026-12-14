
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <numeric>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <spawn.h>
#include <sys/neutrino.h>
#include <sys/wait.h>
#include <sys/dispatch.h>
#include <unistd.h>
#include <signal.h>
#include <string>

extern char **environ;

static const char* SERVER_NAME = "adas_scheduler";

enum RequestType {
    SCHEDULER_REQUEST = 1,
    SHUTDOWN_REQUEST = 2
};

struct IPCRequest {
    int type;
    int frame_count;
    double motion_score;
    double processing_time;
    double target_frame_time;
    bool depth_enabled;
};

struct IPCResponse {
    int status;
    bool run_depth_now;
    bool high_motion;
    int depth_interval;
    int next_depth_frame;
    std::uint64_t fuzzy_calls;
};

static std::uint64_t getTimeNs()
{
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return static_cast<std::uint64_t>(ts.tv_sec) *
           1000000000ULL + ts.tv_nsec;
}

int main()
{
    const int WARMUP_REQUESTS = 100;
    const int TOTAL_REQUESTS = 10000;

    // Server executable uploaded to QNX VM.
    const std::string serverPath = "/tmp/adas_ipc_server";

    std::cout << "QNX SEPARATE-PROCESS IPC TEST\n";
    std::cout << "====================================\n";

    // Launch server as a separate process.
    pid_t serverPid = -1;

    char* childArgs[] = {
        const_cast<char*>(serverPath.c_str()),
        nullptr
    };

    int spawnResult = posix_spawn(
        &serverPid,
        serverPath.c_str(),
        nullptr,
        nullptr,
        childArgs,
        environ
    );

    if (spawnResult != 0) {
        std::cerr << "Server launch failed: "
                  << strerror(spawnResult) << "\n";
        return 1;
    }

    std::cout << "Server launched. PID: "
              << serverPid << "\n";

    // Wait for the server to register its name.
    int coid = -1;

    for (int attempt = 0; attempt < 50; ++attempt) {
        coid = name_open(SERVER_NAME, 0);

        if (coid != -1)
            break;

        timespec delay{0, 100000000};
        nanosleep(&delay, nullptr);
    }

    if (coid == -1) {
        std::cerr << "Could not connect to server: "
                  << strerror(errno) << "\n";

        kill(serverPid, SIGTERM);
        waitpid(serverPid, nullptr, 0);
        return 1;
    }

    std::cout << "Client PID: " << getpid() << "\n";
    std::cout << "Connected to QNX IPC server.\n";

    IPCRequest request{};
    IPCResponse response{};

    request.type = SCHEDULER_REQUEST;
    request.depth_enabled = true;
    request.target_frame_time = 0.033;
    request.processing_time = 0.020;

    int failedRequests = 0;

    // Warm-up.
    std::cout << "Warm-up requests: "
              << WARMUP_REQUESTS << "\n";

    for (int i = 1; i <= WARMUP_REQUESTS; ++i) {
        request.frame_count = i;
        request.motion_score = 0.08;

        if (MsgSend(coid, &request, sizeof(request),
                    &response, sizeof(response)) == -1 ||
            response.status != 0) {
            ++failedRequests;
        }
    }

    // Measured benchmark.
    std::vector<std::uint64_t> latencies;
    latencies.reserve(TOTAL_REQUESTS);

    std::cout << "Starting " << TOTAL_REQUESTS
              << " measured requests...\n";

    std::uint64_t benchmarkStart = getTimeNs();

    for (int i = 1; i <= TOTAL_REQUESTS; ++i) {
        request.frame_count = i;
        request.motion_score = (i % 10 == 0) ? 0.16 : 0.08;

        std::uint64_t start = getTimeNs();

        int result = MsgSend(
            coid,
            &request,
            sizeof(request),
            &response,
            sizeof(response)
        );

        std::uint64_t end = getTimeNs();

        if (result == -1 || response.status != 0) {
            ++failedRequests;
        } else {
            latencies.push_back(end - start);
        }
    }

    std::uint64_t benchmarkEnd = getTimeNs();

    // Ask server to stop.
    IPCRequest shutdownRequest{};
    IPCResponse shutdownResponse{};
    shutdownRequest.type = SHUTDOWN_REQUEST;

    int shutdownResult = MsgSend(
        coid,
        &shutdownRequest,
        sizeof(shutdownRequest),
        &shutdownResponse,
        sizeof(shutdownResponse)
    );

    name_close(coid);

    // Wait until the separate server process exits.
    int serverStatus = 0;
    pid_t waitResult = waitpid(serverPid, &serverStatus, 0);

    std::sort(latencies.begin(), latencies.end());

    const std::size_t successful = latencies.size();

    const double totalSeconds =
        (benchmarkEnd - benchmarkStart) / 1e9;

    std::cout << "\n====================================\n";
    std::cout << "SEPARATE PROCESS IPC RESULTS\n";
    std::cout << "====================================\n";

    std::cout << "Client PID: " << getpid() << "\n";
    std::cout << "Server PID: " << serverPid << "\n";
    std::cout << "Total requests: " << TOTAL_REQUESTS << "\n";
    std::cout << "Successful requests: " << successful << "\n";
    std::cout << "Failed requests: " << failedRequests << "\n";

    if (successful > 0) {
        std::uint64_t totalNs =
            std::accumulate(
                latencies.begin(),
                latencies.end(),
                std::uint64_t(0)
            );

        std::size_t p95Index =
            (95 * successful + 99) / 100 - 1;

        std::cout << std::fixed << std::setprecision(3);

        std::cout << "Average latency: "
                  << (totalNs / static_cast<double>(successful)) / 1000.0
                  << " microseconds\n";

        std::cout << "Minimum latency: "
                  << latencies.front() / 1000.0
                  << " microseconds\n";

        std::cout << "Maximum latency: "
                  << latencies.back() / 1000.0
                  << " microseconds\n";

        std::cout << "P95 latency: "
                  << latencies[p95Index] / 1000.0
                  << " microseconds\n";

        std::cout << "Total benchmark time: "
                  << totalSeconds << " seconds\n";

        std::cout << "IPC throughput: "
                  << successful / totalSeconds
                  << " requests/second\n";
    }

    std::cout << "Shutdown request: "
              << (shutdownResult == 0 ? "SUCCESS" : "FAILED")
              << "\n";

    std::cout << "Server process exit: "
              << (waitResult == serverPid ? "CONFIRMED" : "NOT CONFIRMED")
              << "\n";

    std::cout << "====================================\n";

    if (successful != TOTAL_REQUESTS ||
        failedRequests != 0 ||
        shutdownResult == -1 ||
        waitResult != serverPid) {
        return 1;
    }

    return 0;
}
