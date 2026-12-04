// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planning.h"
#include <cmath>
namespace ew::precision_slope {
enum class Unit { Percent, Degrees };
struct Result {
    bool valid=false;
    float targetHeight=0.0f;
    double horizontalMeters=0.0, riseMeters=0.0, percent=0.0, degrees=0.0;
};
// Compute from committed plan coordinates. Return the height as the actual
// float stored by Plan and report the resulting (not just requested) grade.
inline Result Calculate(const Plan& plan,unsigned from,unsigned to,double value,Unit unit) noexcept
{
    constexpr double pi=3.14159265358979323846;
    if(!plan.complete||plan.pointCount<3||plan.pointCount>MaxSitePoints||from>=plan.pointCount
        ||to>=plan.pointCount||from==to||!std::isfinite(value))return {};
    const auto& a=plan.points[from];const auto& b=plan.points[to];
    if(!std::isfinite(a.x)||!std::isfinite(a.y)||!std::isfinite(a.z)
        ||!std::isfinite(b.x)||!std::isfinite(b.y)||!std::isfinite(b.z)
        ||std::abs(a.y)>=100000.0f||std::abs(b.y)>=100000.0f)return {};
    const double run=std::hypot(static_cast<double>(b.x)-a.x,static_cast<double>(b.z)-a.z);
    if(!std::isfinite(run)||run<MinSitePointSpacing)return {};
    double ratio=0.0;
    if(unit==Unit::Degrees) {
        if(std::abs(value)>=90.0)return {};
        ratio=std::tan(value*pi/180.0);
    } else if(unit==Unit::Percent)ratio=value/100.0;
    else return {};
    const double target=static_cast<double>(a.y)+run*ratio;
    if(!std::isfinite(target)||std::abs(target)>=100000.0)return {};
    const float stored=static_cast<float>(target);
    if(!std::isfinite(stored)||std::abs(stored)>=100000.0f)return {};
    const double rise=static_cast<double>(stored)-a.y;
    return {true,stored,run,rise,100.0*rise/run,std::atan2(rise,run)*180.0/pi};
}
}
