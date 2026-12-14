
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <numeric>
#include <cstdint>
#include <ctime>
#include <cerrno>

using namespace std;

static const uint64_t NS_PER_SEC = 1000000000ULL;
static const uint64_t PERIOD_NS = 100000000ULL;
static const uint64_t TOLERANCE_NS = 1000000ULL;

static const int TOTAL_INTERVALS = 1000;

static uint64_t getTimeNs()
{
    timespec t{};

    if (clock_gettime(CLOCK_MONOTONIC, &t) == -1)
        return 0;

    return static_cast<uint64_t>(t.tv_sec) * NS_PER_SEC
         + static_cast<uint64_t>(t.tv_nsec);
}

static timespec toTimespec(uint64_t ns)
{
    timespec t{};

    t.tv_sec = static_cast<time_t>(ns / NS_PER_SEC);
    t.tv_nsec = static_cast<long>(ns % NS_PER_SEC);

    return t;
}

static uint64_t percentile(
    const vector<uint64_t>& values,
    int percent
)
{
    size_t index =
        (values.size() * percent + 99) / 100 - 1;

    return values[index];
}

int main()
{
    vector<uint64_t> intervals;
    vector<uint64_t> jitters;
    vector<uint64_t> lateness_values;

    intervals.reserve(TOTAL_INTERVALS);
    jitters.reserve(TOTAL_INTERVALS);
    lateness_values.reserve(TOTAL_INTERVALS);

    int deadline_misses = 0;
    int current_consecutive_misses = 0;
    int maximum_consecutive_misses = 0;

    cout << "====================================\n";
    cout << "QNX ADAS TIMER STABILITY TEST V2\n";
    cout << "====================================\n";

    cout << "Timer period       : 100 ms\n";
    cout << "Total intervals   : " << TOTAL_INTERVALS << "\n";
    cout << "Deadline tolerance: 1 ms\n";
    cout << "Expected duration : 100 seconds\n";

    uint64_t start_time = getTimeNs();

    if (start_time == 0)
    {
        cerr << "ERROR: clock_gettime failed\n";
        return 1;
    }

    uint64_t previous_wake = start_time;
    uint64_t next_deadline = start_time + PERIOD_NS;

    cout << "\nStarting periodic timer...\n";

    for (int i = 0; i < TOTAL_INTERVALS; i++)
    {
        timespec deadline = toTimespec(next_deadline);

        int result;

        do
        {
            result = clock_nanosleep(
                CLOCK_MONOTONIC,
                TIMER_ABSTIME,
                &deadline,
                nullptr
            );
        }
        while (result == EINTR);

        if (result != 0)
        {
            cerr << "clock_nanosleep failed: "
                 << result << "\n";
            return 1;
        }

        uint64_t actual_wake = getTimeNs();

        if (actual_wake == 0 || actual_wake < previous_wake)
        {
            cerr << "ERROR: Invalid clock measurement\n";
            return 1;
        }

        // Actual interval between consecutive wake-ups
        uint64_t actual_interval =
            actual_wake - previous_wake;

        // Absolute interval deviation from 100 ms
        uint64_t interval_jitter =
            (actual_interval > PERIOD_NS)
            ? actual_interval - PERIOD_NS
            : PERIOD_NS - actual_interval;

        // Wake-up lateness relative to scheduled deadline
        uint64_t lateness =
            (actual_wake > next_deadline)
            ? actual_wake - next_deadline
            : 0;

        intervals.push_back(actual_interval);
        jitters.push_back(interval_jitter);
        lateness_values.push_back(lateness);

        // Deadline miss tracking
        if (lateness > TOLERANCE_NS)
        {
            deadline_misses++;
            current_consecutive_misses++;

            if (current_consecutive_misses >
                maximum_consecutive_misses)
            {
                maximum_consecutive_misses =
                    current_consecutive_misses;
            }
        }
        else
        {
            current_consecutive_misses = 0;
        }

        previous_wake = actual_wake;
        next_deadline += PERIOD_NS;

        if ((i + 1) % 100 == 0)
        {
            cout << "Completed intervals: "
                 << i + 1 << "/" << TOTAL_INTERVALS
                 << "\n";
        }
    }

    uint64_t end_time = getTimeNs();

    if (end_time == 0)
    {
        cerr << "ERROR: Final clock measurement failed\n";
        return 1;
    }

    sort(intervals.begin(), intervals.end());
    sort(jitters.begin(), jitters.end());
    sort(lateness_values.begin(), lateness_values.end());

    double total_interval = accumulate(
        intervals.begin(), intervals.end(), 0.0
    );

    double total_jitter = accumulate(
        jitters.begin(), jitters.end(), 0.0
    );

    double total_lateness = accumulate(
        lateness_values.begin(), lateness_values.end(), 0.0
    );

    double average_interval =
        total_interval / intervals.size();

    double average_jitter =
        total_jitter / jitters.size();

    double average_lateness =
        total_lateness / lateness_values.size();

    double duration_seconds =
        static_cast<double>(end_time - start_time) / NS_PER_SEC;

    cout << fixed << setprecision(3);

    cout << "\n====================================\n";
    cout << "TIMER STABILITY RESULTS V2\n";
    cout << "====================================\n";

    cout << "Intervals completed : "
         << intervals.size() << "\n";

    cout << "\n--- INTERVAL MEASUREMENTS ---\n";

    cout << "Average interval    : "
         << average_interval / 1000000.0 << " ms\n";

    cout << "Minimum interval    : "
         << intervals.front() / 1000000.0 << " ms\n";

    cout << "Maximum interval    : "
         << intervals.back() / 1000000.0 << " ms\n";

    cout << "Average abs jitter  : "
         << average_jitter / 1000000.0 << " ms\n";

    cout << "Maximum abs jitter  : "
         << jitters.back() / 1000000.0 << " ms\n";

    cout << "\n--- WAKE-UP LATENESS ---\n";

    cout << "Average lateness    : "
         << average_lateness / 1000000.0 << " ms\n";

    cout << "Maximum lateness    : "
         << lateness_values.back() / 1000000.0 << " ms\n";

    cout << "P50 lateness        : "
         << percentile(lateness_values, 50) / 1000000.0
         << " ms\n";

    cout << "P95 lateness        : "
         << percentile(lateness_values, 95) / 1000000.0
         << " ms\n";

    cout << "P99 lateness        : "
         << percentile(lateness_values, 99) / 1000000.0
         << " ms\n";

    cout << "\n--- DEADLINE ANALYSIS ---\n";

    cout << "Deadline tolerance  : 1.000 ms\n";

    cout << "Deadline misses     : "
         << deadline_misses << "\n";

    cout << "Deadline miss rate  : "
         << (deadline_misses * 100.0 / TOTAL_INTERVALS)
         << "%\n";

    cout << "Max consecutive misses: "
         << maximum_consecutive_misses << "\n";

    cout << "\nTotal duration      : "
         << duration_seconds << " seconds\n";

    cout << "====================================\n";

    return 0;
}
