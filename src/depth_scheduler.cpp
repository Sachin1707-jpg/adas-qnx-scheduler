#include "depth_scheduler.hpp"

#include <algorithm>
#include <chrono>

DepthScheduler::DepthScheduler()
    : depth_interval(3),
      next_depth_frame(1)
{
}

SchedulerResult DepthScheduler::update(
    int frame_count,
    double motion_score,
    double processing_time,
    double target_frame_time,
    bool depth_enabled
)
{
    // High-motion safety override
    const double motion_high_membership =
        trapezoid(motion_score, 0.12, 0.14, 1.00, 1.00);

    const bool high_motion =
        motion_high_membership >= 0.85 ||
        motion_score >= 0.14;

    // Decide whether depth estimation should run
    bool run_depth_now = false;

    if (depth_enabled) {
        run_depth_now =
            (frame_count >= next_depth_frame) ||
            high_motion;
    }

    // Update fuzzy interval only when depth runs
    if (run_depth_now && target_frame_time > 0.0) {
        double load_ratio = processing_time / target_frame_time;

        load_ratio = std::min(load_ratio, 4.0);

        const auto fuzzy_start = std::chrono::steady_clock::now();

        depth_interval =
            fuzzy_depth_interval(motion_score, load_ratio);

        const auto fuzzy_end = std::chrono::steady_clock::now();

        total_fuzzy_time_ns += static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                fuzzy_end - fuzzy_start
            ).count()
        );
        ++total_fuzzy_calls;

        next_depth_frame = frame_count + depth_interval;
    }

    return {
        run_depth_now,
        high_motion,
        depth_interval,
        next_depth_frame
    };
}

std::uint64_t DepthScheduler::fuzzy_time_ns() const
{
    return total_fuzzy_time_ns;
}

std::uint64_t DepthScheduler::fuzzy_call_count() const
{
    return total_fuzzy_calls;
}
