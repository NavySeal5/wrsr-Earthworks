// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "terrain_grid.h"
namespace ew::slim {
enum class Node { Outside, Required, Invalid };
inline bool ValidHeight(float h) noexcept {return std::isfinite(h)&&std::abs(h)<100000.0f;}
inline bool PlanHeader(const Plan& p) noexcept {
    if(!p.complete||!p.first||p.pointCount<3||p.pointCount>MaxSitePoints||p.triangleCount!=p.pointCount-2)return false;
    if(static_cast<unsigned>(p.safeAngles)>static_cast<unsigned>(SafeAnglesMode::Vanilla))return false;
    for(unsigned i=0;i<p.pointCount;++i)if(!ValidHeight(p.points[i].y)||!std::isfinite(p.points[i].x)||!std::isfinite(p.points[i].z))return false;
    for(unsigned i=0;i<p.triangleCount;++i)for(auto index:p.triangles[i])if(index>=p.pointCount)return false;
    return std::isfinite(p.a.x)&&std::isfinite(p.a.z)&&std::isfinite(p.b.x)&&std::isfinite(p.b.z)&&p.Width()>0&&p.Depth()>0;
}
inline bool ValidPlan(const Plan& p) {
    if(!PlanHeader(p)||!ValidFootprint(p))return false;
    for(float h:p.ground)if(!ValidHeight(h))return false;
    Plan canonical=p;canonical.RefreshBounds();
    if(canonical.a.x!=p.a.x||canonical.a.z!=p.a.z||canonical.b.x!=p.b.x||canonical.b.z!=p.b.z||canonical.triangleCount!=p.triangleCount)return false;
    for(unsigned i=0;i<p.triangleCount;++i)if(canonical.triangles[i]!=p.triangles[i])return false;
    // Legacy Safe Angles are enforced by the existing planning UI, not strengthened here.
    return true;
}
inline bool ValidGrid(const TerrainGrid& g,const GridRect& r) noexcept {
    return g.width>=64&&g.width<=8192&&g.depth>=64&&g.depth<=8192&&std::isfinite(g.originX)&&std::isfinite(g.originZ)
        &&g.stepX>0.1f&&g.stepX<50.0f&&g.stepZ>0.1f&&g.stepZ<50.0f&&g.heightScale>10.0f&&g.heightScale<100000.0f
        &&r.x0>=3&&r.z0>=3&&r.x1<=g.width-4&&r.z1<=g.depth-4&&r.x1>r.x0&&r.z1>r.z0&&r.Count()<=40000;
}
// Caller checks PlanHeader and ValidGrid before native execution. No new writer.
inline Node Target(const Plan& plan,const TerrainGrid& grid,int x,int z,float* value) {
    const auto p=grid.At(x,z);
    if(!std::isfinite(p.x)||!std::isfinite(p.z))return Node::Invalid;
    if(!plan.Contains(p.x,p.z))return Node::Outside;
    if(!value||!plan.BlendedTargetAt(p.x,p.z,std::min(grid.stepX,grid.stepZ),value)||!ValidHeight(*value))return Node::Invalid;
    return Node::Required;
}
struct Measurement {double volume=0;unsigned required=0;bool satisfied=true;};
template<class Read> bool Measure(const Plan& plan,const TerrainGrid& grid,const GridRect& rect,double tolerance,Read read,Measurement* output) {
    if(!output||!ValidPlan(plan)||!ValidGrid(grid,rect)||!std::isfinite(tolerance)||tolerance<0)return false;
    GridRect expected{};
    if(!SnapInside(plan,grid,&expected)||expected.x0!=rect.x0||expected.x1!=rect.x1||expected.z0!=rect.z0||expected.z1!=rect.z1)return false;
    Measurement result{};const double area=static_cast<double>(grid.stepX)*grid.stepZ;
    for(int z=rect.z0;z<=rect.z1;++z)for(int x=rect.x0;x<=rect.x1;++x){
        float target=0,height=0;const auto node=Target(plan,grid,x,z,&target);
        if(node==Node::Outside)continue;
        if(node==Node::Invalid)return false;
        const auto p=grid.At(x,z);
        if(!read(p.x,p.z,&height)||!ValidHeight(height))return false;
        ++result.required;
        const double difference=std::abs(static_cast<double>(target)-height);
        result.satisfied=result.satisfied&&difference<=tolerance;
        result.volume+=difference*area;
        if(!std::isfinite(result.volume)||result.volume>1.0e12)return false;
    }
    if(!result.required)return false;
    *output=result;return true;
}
// A negative result can short-circuit; a positive result requires every
// required vertex. Invalid/missing data is a distinct error, never completion.
enum class Completion { Incomplete, Satisfied, Invalid };
template<class Read> Completion CheckComplete(const Plan& plan,const TerrainGrid& grid,const GridRect& rect,double tolerance,Read read) {
    if(!ValidPlan(plan)||!ValidGrid(grid,rect)||!std::isfinite(tolerance)||tolerance<0)return Completion::Invalid;
    GridRect expected{};
    if(!SnapInside(plan,grid,&expected)||expected.x0!=rect.x0||expected.x1!=rect.x1||expected.z0!=rect.z0||expected.z1!=rect.z1)return Completion::Invalid;
    bool required=false;
    for(int z=rect.z0;z<=rect.z1;++z)for(int x=rect.x0;x<=rect.x1;++x){
        float target=0,height=0;const auto node=Target(plan,grid,x,z,&target);
        if(node==Node::Outside)continue;
        if(node==Node::Invalid)return Completion::Invalid;
        const auto p=grid.At(x,z);
        if(!read(p.x,p.z,&height)||!ValidHeight(height))return Completion::Invalid;
        required=true;
        if(std::abs(static_cast<double>(target)-height)>tolerance)return Completion::Incomplete;
    }
    return required?Completion::Satisfied:Completion::Invalid;
}
inline float IncompleteProgress(float p) noexcept {return std::isfinite(p)?std::clamp(p,0.0f,std::nextafter(1.0f,0.0f)):0.0f;}
struct Progress {float total=0,progress=0;};
// Geometric estimate, not cumulative machine work or a material accounting ledger.
inline Progress ReviewProgress(double oldTotal,double remaining,bool satisfied) noexcept {
    if(!std::isfinite(remaining)||remaining<0||remaining>1.0e12)return {};
    const double prior=std::isfinite(oldTotal)&&oldTotal>0?std::min(oldTotal,1.0e12):0;
    const double total=std::max(prior,remaining);
    return {static_cast<float>(total),satisfied?1.0f:total>0?IncompleteProgress(static_cast<float>(1.0-remaining/total)):0.0f};
}
inline double GeometryCredit(float before,float target,float after) noexcept {
    return std::max(0.0,std::abs(static_cast<double>(before)-target)-std::abs(static_cast<double>(after)-target));
}
inline bool ReadbackMovesToward(float before,float target,float after,double tolerance) noexcept {
    return ValidHeight(before)&&ValidHeight(target)&&ValidHeight(after)&&std::isfinite(tolerance)&&tolerance>=0
        &&std::abs(static_cast<double>(after)-target)<=std::abs(static_cast<double>(before)-target)+tolerance;
}
}
