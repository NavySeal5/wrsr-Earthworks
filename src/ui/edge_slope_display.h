// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "edge_slope.h"
#include <cstddef>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
namespace ew::slope_preview {
// Edge order follows the point list; the final point connects to the first
// only when the outline is complete. No implicit edge for an unfinished draft.
inline bool NextPoint(std::size_t index, std::size_t count, bool closed,
                      std::size_t& next) noexcept {
    if (count < 2 || index >= count) return false;
    if (index < count - 1) { next = index + 1; return true; }
    if (closed && count >= 3) { next = 0; return true; }
    return false;
}
inline std::string SignedValue(double value) {
    if (!std::isfinite(value)) return "N/A";
    if (std::abs(value) < 0.005) value = 0.0;
    std::ostringstream s;
    s.imbue(std::locale::classic());
    if (value > 0) s << '+';
    s << std::fixed << std::setprecision(2) << value;
    return s.str();
}
inline std::string SlopeLabel(const EdgeSlope& slope) {
    if (!slope.valid || !std::isfinite(slope.degrees) || !std::isfinite(slope.percent)) return "N/A";
    return SignedValue(slope.degrees) + u8"\u00b0 / " + SignedValue(slope.percent) + "%";
}
inline std::string EdgeLabel(std::size_t from, std::size_t to, const EdgeSlope& slope) {
    return "P" + std::to_string(from+1) + " -> P" + std::to_string(to+1) + ": " + SlopeLabel(slope);
}
inline std::string RiseLabel(const EdgeSlope& slope) {
    if (!slope.valid || !std::isfinite(slope.riseMeters)) return "N/A";
    return SignedValue(slope.riseMeters) + " m";
}
}
