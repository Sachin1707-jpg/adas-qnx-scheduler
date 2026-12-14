
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <numeric>
#include <cstdint>
#include <ctime>
#include <cerrno>
#include <pthread.h>
#include <sched.h>

using namespace std;

// Timer configuration
static const uint64_t NS_PER_SEC = 1000000000ULL;
static const uint64_t PERIOD_NS = 100000000ULL;
static const uint64_t TOLERANCE_NS = 1000000ULL;

static const int TOTAL_INTERVALS = 1000;
static const int RR_PRIORITY = 20;

// Store measurements from each test
struct TimerResults
{
    double avg_interval;
    double avg_jitter;
    double avg_lateness;
    double max_lateness;

    double p50;
    double p95;
    double p99;

    double min_interval;
    double max_interval;

    int deadline_misses;
    int max_consecutive_misses;

    double duration;
};

// Read monotonic clock in nanoseconds
static uint64_t getTimeNs()
{
    timespec t{};

    if (clock_gettime(CLOCK_MONOTONIC, &t) == -1)
        return 0;

    return static_cast<uint64_t>(t.tv_sec) * NS_PER_SEC
         + static_cast<uint64_t>(t.tv_nsec);
}

// Convert nanoseconds into timespec
static timespec toTimespec(uint64_t ns)
{
    timespec t{};

    t.tv_sec = static_cast<time_t>(ns / NS_PER_SEC);
    t.tv_nsec = static_cast<long>(ns % NS_PER_SEC);

    return t;
}

// Calculate nearest-rank percentile
static uint64_t percentile(
    const vector<uint64_t>& values,
    int percent
)
{
    size_t index =
        (values.size() * percent + 99) / 100 - 1;

    return values[index];
}

// Run one timer experiment
static bool runTimerTest(
    const char* testName,
    TimerResults& results
)
{
    vector<uint64_t> intervals;
    vector<uint64_t> jitters;
    vector<uint64_t> latenessValues;

    intervals.reserve(TOTAL_INTERVALS);
    jitters.reserve(TOTAL_INTERVALS);
    latenessValues.reserve(TOTAL_INTERVALS);

    int misses = 0;
    int currentStreak = 0;
    int maxStreak = 0;

    cout << "\n====================================\n";
    cout << testName << "\n";
    cout << "====================================\n";

    uint64_t start = getTimeNs();

    if (start == 0)
    {
        cerr << "clock_gettime failed\n";
        return false;
    }

    uint64_t previousWake = start;
    uint64_t nextDeadline = start + PERIOD_NS;

    for (int i = 0; i < TOTAL_INTERVALS; i++)
    {
        timespec deadline = toTimespec(nextDeadline);

        int rc;

        do
        {
            rc = clock_nanosleep(
                CLOCK_MONOTONIC,
                TIMER_ABSTIME,
                &deadline,
                nullptr
            );
        }
        while (rc == EINTR);

        if (rc != 0)
        {
            cerr << "clock_nanosleep failed: "
                 << rc << "\n";
            return false;
        }

        uint64_t actualWake = getTimeNs();

        if (actualWake == 0 || actualWake < previousWake)
        {
            cerr << "Invalid clock measurement\n";
            return false;
        }

        // Actual interval between consecutive wake-ups
        uint64_t interval = actualWake - previousWake;

        // Absolute interval jitter
        uint64_t jitter =
            interval > PERIOD_NS
            ? interval - PERIOD_NS
            : PERIOD_NS - interval;

        // Lateness relative to absolute deadline
        uint64_t lateness =
            actualWake > nextDeadline
            ? actualWake - nextDeadline
            : 0;

        intervals.push_back(interval);
        jitters.push_back(jitter);
        latenessValues.push_back(lateness);

        // Deadline miss tracking
        if (lateness > TOLERANCE_NS)
        {
            misses++;
            currentStreak++;

            if (currentStreak > maxStreak)
                maxStreak = currentStreak;
        }
        else
        {
            currentStreak = 0;
        }

        previousWake = actualWake;
        nextDeadline += PERIOD_NS;

        if ((i + 1) % 100 == 0)
        {
            cout << "Completed intervals: "
                 << i + 1 << "/" << TOTAL_INTERVALS
                 << "\n";
        }
    }

    uint64_t end = getTimeNs();

    if (end == 0)
    {
        cerr << "Final clock measurement failed\n";
        return false;
    }

    // Sort measurements for min/max and percentiles
    sort(intervals.begin(), intervals.end());
    sort(jitters.begin(), jitters.end());
    sort(latenessValues.begin(), latenessValues.end());

    double totalInterval =
        accumulate(intervals.begin(), intervals.end(), 0.0);

    double totalJitter =
        accumulate(jitters.begin(), jitters.end(), 0.0);

    double totalLateness =
        accumulate(latenessValues.begin(), latenessValues.end(), 0.0);

    results.avg_interval =
        totalInterval / TOTAL_INTERVALS / 1000000.0;

    results.avg_jitter =
        totalJitter / TOTAL_INTERVALS / 1000000.0;

    results.avg_lateness =
        totalLateness / TOTAL_INTERVALS / 1000000.0;

    results.max_lateness =
        latenessValues.back() / 1000000.0;

    results.p50 =
        percentile(latenessValues, 50) / 1000000.0;

    results.p95 =
        percentile(latenessValues, 95) / 1000000.0;

    results.p99 =
        percentile(latenessValues, 99) / 1000000.0;

    results.min_interval =
        intervals.front() / 1000000.0;

    results.max_interval =
        intervals.back() / 1000000.0;

    results.deadline_misses = misses;
    results.max_consecutive_misses = maxStreak;

    results.duration =
        static_cast<double>(end - start) / NS_PER_SEC;

    // Display individual test results
    cout << fixed << setprecision(3);

    cout << "\nAverage interval       : "
         << results.avg_interval << " ms\n";

    cout << "Minimum interval       : "
         << results.min_interval << " ms\n";

    cout << "Maximum interval       : "
         << results.max_interval << " ms\n";

    cout << "Average interval jitter: "
         << results.avg_jitter << " ms\n";

    cout << "Average wake lateness  : "
         << results.avg_lateness << " ms\n";

    cout << "Maximum wake lateness  : "
         << results.max_lateness << " ms\n";

    cout << "P50 lateness           : "
         << results.p50 << " ms\n";

    cout << "P95 lateness           : "
         << results.p95 << " ms\n";

    cout << "P99 lateness           : "
         << results.p99 << " ms\n";

    cout << "Deadline misses        : "
         << results.deadline_misses << "\n";

    cout << "Deadline miss rate     : "
         << (misses * 100.0 / TOTAL_INTERVALS) << "%\n";

    cout << "Max consecutive misses : "
         << results.max_consecutive_misses << "\n";

    cout << "Test duration          : "
         << results.duration << " seconds\n";

    return true;
}

// Main program
int main()
{
    int originalPolicy;
    sched_param originalParam{};

    // Read original scheduling policy
    int rc = pthread_getschedparam(
        pthread_self(),
        &originalPolicy,
        &originalParam
    );

    if (rc != 0)
    {
        cerr << "Could not read original scheduling policy: "
             << rc << "\n";
        return 1;
    }

    cout << "QNX ADAS PRIORITY CONTROLLED TIMER TEST V2\n";
    cout << "Timer period       : 100 ms\n";
    cout << "Intervals per test : 1000\n";
    cout << "Deadline tolerance : 1 ms\n";
    cout << "SCHED_RR priority  : 20\n";

    cout << "\nOriginal policy: "
         << originalPolicy
         << ", priority: "
         << originalParam.sched_priority
         << "\n";

    // Verify supported SCHED_RR priority
    int minPriority = sched_get_priority_min(SCHED_RR);
    int maxPriority = sched_get_priority_max(SCHED_RR);

    if (minPriority == -1 || maxPriority == -1 ||
        RR_PRIORITY < minPriority ||
        RR_PRIORITY > maxPriority)
    {
        cerr << "Priority 20 is not supported.\n";
        return 1;
    }

    sched_param rrParam{};
    rrParam.sched_priority = RR_PRIORITY;

    // TEST A: SCHED_RR first
    rc = pthread_setschedparam(
        pthread_self(),
        SCHED_RR,
        &rrParam
    );

    if (rc != 0)
    {
        cerr << "Could not enable SCHED_RR: "
             << rc << "\n";
        return 1;
    }

    // Verify applied scheduling policy
    int actualPolicy;
    sched_param actualParam{};

    rc = pthread_getschedparam(
        pthread_self(),
        &actualPolicy,
        &actualParam
    );

    if (rc != 0 ||
        actualPolicy != SCHED_RR ||
        actualParam.sched_priority != RR_PRIORITY)
    {
        cerr << "SCHED_RR verification failed.\n";

        pthread_setschedparam(
            pthread_self(),
            originalPolicy,
            &originalParam
        );

        return 1;
    }

    cout << "\nVerified SCHED_RR priority: "
         << actualParam.sched_priority << "\n";

    TimerResults rrResults{};

    bool rrSuccess = runTimerTest(
        "TEST A: SCHED_RR PRIORITY 20",
        rrResults
    );

    // Restore original policy before TEST B
    rc = pthread_setschedparam(
        pthread_self(),
        originalPolicy,
        &originalParam
    );

    if (rc != 0)
    {
        cerr << "Could not restore original policy: "
             << rc << "\n";
        return 1;
    }

    if (!rrSuccess)
        return 1;

    // TEST B: Original scheduling policy second
    TimerResults defaultResults{};

    bool defaultSuccess = runTimerTest(
        "TEST B: ORIGINAL SCHEDULING POLICY",
        defaultResults
    );

    if (!defaultSuccess)
        return 1;

    // Comparison summary
    cout << "\n====================================\n";
    cout << "REVERSED ORDER COMPARISON\n";
    cout << "====================================\n";

    cout << fixed << setprecision(3);

    cout << "\nMetric                  SCHED_RR-20    Original\n";

    cout << "Average lateness (ms)   "
         << rrResults.avg_lateness << "          "
         << defaultResults.avg_lateness << "\n";

    cout << "P95 lateness (ms)       "
         << rrResults.p95 << "          "
         << defaultResults.p95 << "\n";

    cout << "P99 lateness (ms)       "
         << rrResults.p99 << "          "
         << defaultResults.p99 << "\n";

    cout << "Maximum lateness (ms)   "
         << rrResults.max_lateness << "          "
         << defaultResults.max_lateness << "\n";

    cout << "Deadline misses         "
         << rrResults.deadline_misses << "             "
         << defaultResults.deadline_misses << "\n";

    cout << "Miss rate (%)           "
         << (rrResults.deadline_misses * 100.0 / TOTAL_INTERVALS)
         << "          "
         << (defaultResults.deadline_misses * 100.0 / TOTAL_INTERVALS)
         << "\n";

    cout << "\nTest order: SCHED_RR first, Original second.\n";
    cout << "Both tests used identical timer settings.\n";
    cout << "Results apply to this QNX VM environment.\n";

    cout << "====================================\n";

    return 0;
}
