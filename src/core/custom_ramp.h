// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "custom_side_slopes.h"
namespace ew::custom_slopes {
inline const char* Message(Status status){
    switch(status){
    case Status::Ok:return "";
    case Status::NonConvex:return "Custom edge slopes currently require a convex outline. Ordinary ramp planning is unchanged.";
    case Status::NonPlanar:return "The crown must be a single plane. Use longitudinal and transverse slope.";
    case Status::FootCrossesCrown:return "The ground crosses the crown along a selected edge; one inward slope cannot join it consistently.";
    case Status::MixedDirections:return "Selected edges require both cut and fill slopes. This combination is not yet supported.";
    case Status::Unreachable:return "The requested edge slope cannot meet the crown in its inward direction.";
    case Status::BoundaryConflict:return "Selected edge slopes conflict at their feet.";
    case Status::NoCrown:return "No crown area fits with these heights, slopes and outline.";
    default:return "Invalid custom slope parameters or terrain samples.";
    }
}
inline Grades Requested(const Plan& p){return p.customSlopes?p.customSlopes->requested:Grades{};}
inline Status Attach(Plan& p,const Grades& grades){
    bool active=false;
    for(double grade:grades){if(!std::isfinite(grade)||grade<0)return Status::Invalid;active|=grade>0;}
    if(!active){p.customSlopes.reset();return Status::Ok;}
    auto profile=Build(p,grades);
    if(profile.status!=Status::Ok)return profile.status;
    p.customSlopes=std::make_shared<const Profile>(std::move(profile));return Status::Ok;
}
inline Status Rebuild(Plan& p){return p.customSlopes?Attach(p,Requested(p)):Status::Ok;}
inline bool Matches(const Plan& p){
    if(!p.customSlopes)return true;
    const auto& m=*p.customSlopes;
    if(m.status!=Status::Ok||m.polygon.size()!=p.pointCount||m.originalGround!=p.ground)return false;
    for(unsigned i=0;i<p.pointCount;++i)if(m.polygon[i].x!=p.points[i].x||m.polygon[i].z!=p.points[i].z||std::abs(m.crown.At(XZ(p.points[i]))-p.points[i].y)>0.001)return false;
    return true;
}
// Preserve edge settings when splitting a side. The inserted point inherits
// the existing virtual crown height, not an unrelated ground height.
inline void SplitEdge(Grades& grades,unsigned count,unsigned edge){
    const unsigned next=(edge+1)%count;const double g=grades[edge];
    for(unsigned i=count;i>next;--i)grades[i]=grades[i-1];
    grades[next]=g;
}
inline bool MergeEdge(Grades& grades,unsigned count,unsigned point){
    const unsigned before=(point+count-1)%count;
    if(grades[before]!=grades[point])return false;
    for(unsigned i=point;i+1<count;++i)grades[i]=grades[i+1];
    grades[count-1]=0;return true;
}
struct RampResult {
    Status status=Status::Invalid;
    Plan plan{};
};
// One operation: existing R4 crown plane + selected inward side slopes.
// The corner heights describe the virtual crown plane (not the foot heights).
// Never expand the footprint or change the requested grade to make it fit.
inline RampResult Calculate(const Plan& source,unsigned from,unsigned toward,double along,double cross,
                            uniform_ramp::Unit unit,const Grades& grades){
    auto ramp=uniform_ramp::Calculate(source,from,toward,along,cross,unit);
    if(!ramp.valid)return {};
    const auto status=Attach(ramp.plan,grades);
    if(status!=Status::Ok)return {status,{}};
    return {Status::Ok,std::move(ramp.plan)};
}
}
