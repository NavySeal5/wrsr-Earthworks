// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../core/planning.h"
#include "edge_slope_display.h"
namespace ew::slope_preview {
inline EdgeSlope SiteEdgeSlope(const Plan& plan,unsigned from,std::size_t& to)
{
    if(plan.pointCount>MaxSitePoints||!NextPoint(from,plan.pointCount,plan.complete,to))return {};
    const auto& a=plan.points[from];const auto& b=plan.points[to];
    return Measure(a.x,a.y,a.z,b.x,b.y,b.z);
}
}
