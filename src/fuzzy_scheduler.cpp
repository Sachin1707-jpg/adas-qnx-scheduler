#include "fuzzy_scheduler.hpp"

#include <algorithm>
#include <cmath>
#include <vector>
#include <string>

double trapezoid(double x, double a, double b, double c, double d)
{
    if (x < a || x > d)
        return 0.0;

    if (b <= x && x <= c)
        return 1.0;

    if (a <= x && x < b)
        return (a == b) ? 1.0 : (x - a) / (b - a);

    if (c < x && x <= d)
        return (c == d) ? 1.0 : (d - x) / (d - c);

    return 0.0;
}

int fuzzy_depth_interval(double motion, double load)
{
    // Input membership functions
    const double motion_low =
        trapezoid(motion, 0.00, 0.00, 0.075, 0.09);

    const double motion_medium =
        trapezoid(motion, 0.075, 0.09, 0.12, 0.14);

    const double motion_high =
        trapezoid(motion, 0.12, 0.14, 1.00, 1.00);

    const double load_low =
        trapezoid(load, 0.0, 0.0, 0.65, 0.9);

    const double load_medium =
        trapezoid(load, 0.65, 0.9, 1.05, 1.25);

    const double load_high =
        trapezoid(load, 1.05, 1.25, 4.0, 4.0);

    // Fuzzy rules
    struct Rule {
        const char* output;
        double strength;
    };

    const std::vector<Rule> rules = {
        {"slow",     std::min(motion_low, load_low)},
        {"normal",   std::min(motion_low, load_medium)},
        {"slow",     std::min(motion_low, load_high)},
        {"normal",   std::min(motion_medium, load_low)},
        {"normal",   std::min(motion_medium, load_medium)},
        {"slow",     std::min(motion_medium, load_high)},
        {"frequent", motion_high}
    };

    // Output membership aggregation
    std::vector<double> aggregated(81, 0.0);

    for (int i = 0; i < 81; ++i) {
        const double value = 1.0 + i * 0.05;

        for (const auto& rule : rules) {
            double membership = 0.0;

            if (rule.output == std::string("frequent")) {
                membership = trapezoid(
                    value, 1.0, 1.0, 1.5, 2.5
                );
            }
            else if (rule.output == std::string("normal")) {
                membership = trapezoid(
                    value, 1.5, 2.5, 3.5, 4.5
                );
            }
            else {
                membership = trapezoid(
                    value, 4.0, 4.5, 5.0, 5.0
                );
            }

            aggregated[i] = std::max(
                aggregated[i],
                std::min(rule.strength, membership)
            );
        }
    }

    // Centroid defuzzification
    double total_membership = 0.0;
    double weighted_sum = 0.0;

    for (int i = 0; i < 81; ++i) {
        const double value = 1.0 + i * 0.05;

        total_membership += aggregated[i];
        weighted_sum += value * aggregated[i];
    }

    if (total_membership == 0.0)
        return 3;

    const double crisp_interval =
        weighted_sum / total_membership;

    // nearbyint uses ties-to-even under the default rounding mode,
    // matching Python's round() behaviour for halfway cases.
    const int rounded_interval =
        static_cast<int>(std::nearbyint(crisp_interval));

    return std::max(1, std::min(5, rounded_interval));
}
