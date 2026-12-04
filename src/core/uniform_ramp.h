// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "precision_slope.h"
#include <algorithm>
namespace ew::uniform_ramp {
using precision_slope::Unit;
struct Result {
    bool valid=false;
    Plan plan{};
    double alongPercent=0, crossPercent=0, minHeight=0, maxHeight=0;
    unsigned positiveCrossPoint=0, negativeCrossPoint=0; // 1-based, zero means none
};
inline bool Ratio(double value,Unit unit,double* out) {
    if(!std::isfinite(value))return false;
    if(unit==Unit::Degrees) {
        if(std::abs(value)>=90)return false;
        *out=std::tan(value*3.14159265358979323846/180.0);
    } else if(unit==Unit::Percent)*out=value/100.0;
    else return false;
    return std::isfinite(*out);
}
// Signed cross direction is perpendicular to the forward vector in X/Z:
// (-forwardZ, forwardX). Anchor height and every X/Z coordinate stay fixed.
inline Result Calculate(const Plan& source,unsigned from,unsigned toward,double along,double cross,Unit unit) {
    if(!source.complete||source.pointCount<3||source.pointCount>MaxSitePoints||from>=source.pointCount||toward>=source.pointCount||from==toward)return {};
    double a=0,c=0;
    if(!Ratio(along,unit,&a)||!Ratio(cross,unit,&c))return {};
    for(unsigned i=0;i<source.pointCount;++i) {
        const auto& p=source.points[i];
        if(!std::isfinite(p.x)||!std::isfinite(p.z)||!std::isfinite(p.y)||std::abs(p.y)>=100000.0f)return {};
    }
    if(!ValidFootprint(source))return {};
    const auto& origin=source.points[from];const auto& direction=source.points[toward];
    const double dx=static_cast<double>(direction.x)-origin.x,dz=static_cast<double>(direction.z)-origin.z;
    const double length=std::hypot(dx,dz);
    if(!std::isfinite(length)||length<MinSitePointSpacing)return {};
    const double ux=dx/length,uz=dz/length;
    Result r{};r.plan=source;r.plan.customSlopes.reset();r.minHeight=origin.y;r.maxHeight=origin.y;
    double positive=0.0,negative=0.0;
    for(unsigned i=0;i<source.pointCount;++i) {
        const auto& p=source.points[i];
        const double x=static_cast<double>(p.x)-origin.x,z=static_cast<double>(p.z)-origin.z;
        const double lateral=-uz*x+ux*z;
        const double height=static_cast<double>(origin.y)+a*(ux*x+uz*z)+c*lateral;
        if(!std::isfinite(height)||std::abs(height)>=100000.0)return {};
        const float h=static_cast<float>(height);
        if(!std::isfinite(h)||std::abs(h)>=100000.0f)return {};
        r.plan.points[i].y=h;
        r.minHeight=std::min(r.minHeight,static_cast<double>(h));r.maxHeight=std::max(r.maxHeight,static_cast<double>(h));
        if(lateral>positive+1e-6){positive=lateral;r.positiveCrossPoint=i+1;}
        if(lateral<negative-1e-6){negative=lateral;r.negativeCrossPoint=i+1;}
    }
    r.plan.RefreshBounds();
    if(!ValidFootprint(r.plan)||!r.plan.triangleCount)return {};
    r.alongPercent=a*100;r.crossPercent=c*100;r.valid=true;return r;
}
}
