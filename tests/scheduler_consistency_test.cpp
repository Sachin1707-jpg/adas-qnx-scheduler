
#include "depth_scheduler.hpp"

#include <iostream>
#include <cmath>

using namespace std;

int main()
{
    cout << "QNX ADAS SCHEDULER CONSISTENCY TEST\n";
    cout << "==================================\n\n";

    int passed = 0;
    int failed = 0;

    auto check = [&](bool condition, const char* test_name)
    {
        if (condition)
        {
            cout << "[PASS] " << test_name << '\n';
            passed++;
        }
        else
        {
            cout << "[FAIL] " << test_name << '\n';
            failed++;
        }
    };

    // TEST 1: Fuzzy interval boundaries
    DepthScheduler boundary_scheduler;

    SchedulerResult low = boundary_scheduler.update(
        1, 0.02, 0.02, 0.10
    );

    SchedulerResult medium = boundary_scheduler.update(
        low.next_depth_frame, 0.10, 0.08, 0.10
    );

    SchedulerResult high = boundary_scheduler.update(
        medium.next_depth_frame, 0.20, 0.08, 0.10
    );

    check(low.depth_interval >= 1 && low.depth_interval <= 5,
          "Low motion interval is within 1-5");

    check(medium.depth_interval >= 1 && medium.depth_interval <= 5,
          "Medium motion interval is within 1-5");

    check(high.depth_interval >= 1 && high.depth_interval <= 5,
          "High motion interval is within 1-5");

    check(high.high_motion && high.run_depth_now,
          "High motion safety override");

    // TEST 2: Different processing loads
    DepthScheduler load_scheduler;

    SchedulerResult load_low = load_scheduler.update(
        1, 0.05, 0.02, 0.10
    );

    SchedulerResult load_medium = load_scheduler.update(
        load_low.next_depth_frame, 0.05, 0.10, 0.10
    );

    SchedulerResult load_high = load_scheduler.update(
        load_medium.next_depth_frame, 0.05, 0.30, 0.10
    );

    check(load_low.depth_interval >= 1 &&
          load_low.depth_interval <= 5,
          "Low processing load");

    check(load_medium.depth_interval >= 1 &&
          load_medium.depth_interval <= 5,
          "Medium processing load");

    check(load_high.depth_interval >= 1 &&
          load_high.depth_interval <= 5,
          "High processing load");

    // TEST 3: Depth disabled
    DepthScheduler disabled_scheduler;

    SchedulerResult disabled = disabled_scheduler.update(
        1, 0.20, 0.05, 0.10, false
    );

    check(!disabled.run_depth_now,
          "Depth remains disabled during high motion");

    check(disabled_scheduler.fuzzy_call_count() == 0,
          "Fuzzy logic not called when depth is disabled");

    // TEST 4: Invalid target frame time
    DepthScheduler invalid_scheduler;

    SchedulerResult invalid = invalid_scheduler.update(
        1, 0.05, 0.05, 0.0
    );

    check(invalid.run_depth_now,
          "Depth execution with zero target time");

    check(invalid_scheduler.fuzzy_call_count() == 0,
          "Fuzzy logic skipped for zero target time");

    check(invalid.depth_interval == 3 &&
          invalid.next_depth_frame == 1,
          "Scheduler state unchanged when target time is zero");

    // TEST 5: 1000 sequential iterations
    DepthScheduler stress_scheduler;

    const double motions[] = {
        0.02, 0.08, 0.10, 0.15, 0.20, 0.05
    };

    const double loads[] = {
        0.20, 0.80, 1.00, 1.50, 2.00, 0.60
    };

    bool stress_valid = true;

    for (int frame = 1; frame <= 1000; frame++)
    {
        int index = (frame - 1) % 6;

        SchedulerResult result = stress_scheduler.update(
            frame,
            motions[index],
            loads[index] * 0.10,
            0.10
        );

        if (result.depth_interval < 1 ||
            result.depth_interval > 5 ||
            (result.next_depth_frame <= frame && result.run_depth_now))
        {
            stress_valid = false;
            break;
        }
    }

    check(stress_valid,
          "1000 iterations maintain valid scheduler state");

    check(stress_scheduler.fuzzy_call_count() > 0,
          "Fuzzy scheduler executed during stress test");

    // TEST 6: Deterministic behavior
    DepthScheduler scheduler_a;
    DepthScheduler scheduler_b;

    bool deterministic = true;

    for (int frame = 1; frame <= 100; frame++)
    {
        double motion = motions[(frame - 1) % 6];
        double load = loads[(frame - 1) % 6] * 0.10;

        SchedulerResult a = scheduler_a.update(
            frame, motion, load, 0.10
        );

        SchedulerResult b = scheduler_b.update(
            frame, motion, load, 0.10
        );

        if (a.run_depth_now != b.run_depth_now ||
            a.high_motion != b.high_motion ||
            a.depth_interval != b.depth_interval ||
            a.next_depth_frame != b.next_depth_frame)
        {
            deterministic = false;
            break;
        }
    }

    check(deterministic,
          "Same inputs produce identical scheduling decisions");

    cout << "\n==================================\n";
    cout << "TOTAL PASSED: " << passed << '\n';
    cout << "TOTAL FAILED: " << failed << '\n';

    if (failed == 0)
        cout << "RESULT: ALL TESTS PASSED\n";
    else
        cout << "RESULT: TESTS FAILED\n";

    return failed == 0 ? 0 : 1;
}
