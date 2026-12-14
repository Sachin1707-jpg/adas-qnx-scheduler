#pragma once

#include "fuzzy_scheduler.hpp"
#include <cstdint>

struct SchedulerResult {
    bool run_depth_now;
    bool high_motion;
    int depth_interval;
    int next_depth_frame;
};

class DepthScheduler {
public:
    DepthScheduler();

    SchedulerResult update(
        int frame_count,
        double motion_score,
        double processing_time,
        double target_frame_time,
        bool depth_enabled = true
    );

    std::uint64_t fuzzy_time_ns() const;
    std::uint64_t fuzzy_call_count() const;

private:
    int depth_interval;
    int next_depth_frame;
    std::uint64_t total_fuzzy_time_ns = 0;
    std::uint64_t total_fuzzy_calls = 0;
};
