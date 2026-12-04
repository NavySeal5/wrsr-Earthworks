// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
namespace ew::slope_preview {
struct EdgeSlope {
    double horizontalMeters = 0.0;
    double riseMeters = 0.0;
    double percent = 0.0;
    double degrees = 0.0;
    bool valid = false;
};
// Coordinates are world meters, y is the planned height, not the current ground.
// Direction is a -> b. No game state is read or written.
inline EdgeSlope Measure(double ax, double ay, double az,
                         double bx, double by, double bz) noexcept {
    EdgeSlope result{};
    if (!std::isfinite(ax) || !std::isfinite(ay) || !std::isfinite(az) ||
        !std::isfinite(bx) || !std::isfinite(by) || !std::isfinite(bz)) return result;
    result.horizontalMeters = std::hypot(bx - ax, bz - az);
    result.riseMeters = by - ay;
    if (!std::isfinite(result.horizontalMeters) || !std::isfinite(result.riseMeters) ||
        result.horizontalMeters <= 1e-6) return {};
    result.percent = (result.riseMeters / result.horizontalMeters) * 100.0;
    result.degrees = std::atan2(result.riseMeters, result.horizontalMeters) *
                     57.2957795130823208768;
    if (!std::isfinite(result.percent) || !std::isfinite(result.degrees)) return {};
    result.valid = true;
    return result;
}
}
