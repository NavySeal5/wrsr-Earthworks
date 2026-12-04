// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace ew::productive {
// One world clock; a Site activated at this frame boundary has no prior elapsed
// time to claim. Other Sites retain their elapsed time. Preserve legacy 1h cap.
inline double AdvanceClock(double& last,double now) noexcept {
    const double previous=last;last=now;
    if(previous<0||!std::isfinite(previous)||!std::isfinite(now))return 0;
    const double elapsed=now-previous;
    return std::isfinite(elapsed)&&elapsed>0?std::min(elapsed,1.0):0.0;
}
inline double SiteElapsed(const std::vector<uint64_t>& activated,uint64_t id,double elapsed) noexcept {
    return std::find(activated.begin(),activated.end(),id)==activated.end()?elapsed:0.0;
}
}
