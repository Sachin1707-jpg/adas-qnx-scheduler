
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <ctime>
#include <pthread.h>
#include <atomic>
#include <unistd.h>
#include <sched.h>

#include "depth_scheduler.hpp"

static std::atomic<bool> stopWorkers(false);
static std::atomic<std::uint64_t> workerCounter(0);

static std::uint64_t getTimeNs()
{
    timespec ts{};

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return static_cast<std::uint64_t>(ts.tv_sec) *
           1000000000ULL + ts.tv_nsec;
}

// Controlled background CPU workload.
void* cpuWorker(void*)
{
    volatile std::uint64_t value = 1;

    while (!stopWorkers.load()) {

        for (int i = 0; i < 1000; ++i) {
            value = value * 1664525ULL + 1013904223ULL;
        }

        workerCounter.fetch_add(1000);

        // Allow other threads to execute.
        sched_yield();
    }

    return nullptr;
}

struct TestResults {
    double average;
    double minimum;
    double maximum;
    double p95;
    double p99;
    double duration;
};

TestResults runTest(bool enableLoad)
{
    const int TOTAL_FRAMES = 10000;

    DepthScheduler scheduler;

    std::vector<std::uint64_t> latencies;
    latencies.reserve(TOTAL_FRAMES);

    pthread_t worker;
    bool workerStarted = false;

    stopWorkers.store(false);

    if (enableLoad) {

        workerCounter.store(0);

        std::cout << "\nStarting 1 controlled CPU worker...\n";

        int result = pthread_create(
            &worker,
            nullptr,
            cpuWorker,
            nullptr
        );

        if (result != 0) {
            std::cerr << "Worker creation failed: "
                      << result << "\n";

            return TestResults{};
        }

        workerStarted = true;

        // Allow the worker to begin its workload.
        sleep(1);
    }

    // Warm-up.
    for (int i = 1; i <= 1000; ++i) {
        scheduler.update(
            i,
            0.08,
            0.020,
            0.033,
            true
        );
    }

    // Measured test.
    std::uint64_t testStart = getTimeNs();

    for (int i = 1; i <= TOTAL_FRAMES; ++i) {

        double motion = (i % 10 == 0) ? 0.16 : 0.08;

        std::uint64_t start = getTimeNs();

        scheduler.update(
            i,
            motion,
            0.020,
            0.033,
            true
        );

        std::uint64_t end = getTimeNs();

        latencies.push_back(end - start);
    }

    std::uint64_t testEnd = getTimeNs();

    // Stop and join background worker.
    if (workerStarted) {

        stopWorkers.store(true);

        pthread_join(worker, nullptr);

    }

    std::sort(latencies.begin(), latencies.end());

    std::uint64_t total = 0;

    for (std::uint64_t value : latencies) {
        total += value;
    }

    std::size_t count = latencies.size();

    TestResults results{};

    results.average =
        total / static_cast<double>(count) / 1000.0;

    results.minimum =
        latencies.front() / 1000.0;

    results.maximum =
        latencies.back() / 1000.0;

    results.p95 =
        latencies[(95 * count + 99) / 100 - 1] / 1000.0;

    results.p99 =
        latencies[(99 * count + 99) / 100 - 1] / 1000.0;

    results.duration =
        (testEnd - testStart) / 1e9;

    return results;
}

void printResults(
    const char* title,
    const TestResults& r
)
{
    std::cout << "\n====================================\n";
    std::cout << title << "\n";
    std::cout << "====================================\n";

    std::cout << std::fixed << std::setprecision(3);

    std::cout << "Average latency : "
              << r.average << " us\n";

    std::cout << "Minimum latency : "
              << r.minimum << " us\n";

    std::cout << "Maximum latency : "
              << r.maximum << " us\n";

    std::cout << "P95 latency     : "
              << r.p95 << " us\n";

    std::cout << "P99 latency     : "
              << r.p99 << " us\n";

    std::cout << "Test duration   : "
              << r.duration << " sec\n";
}

int main()
{
    std::cout << "QNX ADAS CPU LOAD IMPACT TEST\n";
    std::cout << "Scheduler iterations: 10000\n";

    std::cout << "\nTEST A: BASELINE\n";

    TestResults baseline = runTest(false);

    printResults("BASELINE RESULTS", baseline);

    std::cout << "\nTEST B: CPU LOAD\n";

    TestResults loaded = runTest(true);

    if (loaded.duration <= 0.0) {
        std::cerr << "CPU load test failed.\n";
        return 1;
    }

    printResults("CPU LOAD RESULTS", loaded);

    double increase = 0.0;

    if (baseline.average > 0.0) {

        increase =
            ((loaded.average - baseline.average) /
             baseline.average) * 100.0;
    }

    std::cout << "\n====================================\n";
    std::cout << "CPU LOAD IMPACT SUMMARY\n";
    std::cout << "====================================\n";

    std::cout << "Baseline average : "
              << baseline.average << " us\n";

    std::cout << "Loaded average   : "
              << loaded.average << " us\n";

    std::cout << "Latency change   : "
              << increase << " %\n";

    std::cout << "Worker operations: "
              << workerCounter.load() << "\n";

    std::cout << "====================================\n";

    return 0;
}
