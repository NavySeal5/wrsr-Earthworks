// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planning.h"
#include "terrain_grid.h"
#include <limits>
#include <algorithm>
#include <utility>

namespace ew::precision_dimensions {
constexpr double Pi=3.14159265358979323846;
constexpr unsigned CenterPivot=static_cast<unsigned>(MaxSitePoints);
struct XZ { double x=0,z=0; };
struct Result {
    bool valid=false;
    // Geometry only: no old terrain samples or derived custom profile.
    // Runtime must sample new footprint and rebuild the requested profile before commit.
    Plan plan{};
};
struct RectangleInfo {
    bool valid=false,rectangular=false;
    double length=0,width=0,degrees=0,area=0,perimeter=0;
};
inline XZ Difference(const Point& a,const Point& b) {
    return {static_cast<double>(a.x)-b.x,static_cast<double>(a.z)-b.z};
}
inline double Length(XZ v){return std::hypot(v.x,v.z);}
inline double Cross(XZ a,XZ b){return a.x*b.z-a.z*b.x;}
inline double NormalizeDegrees(double degrees){
    if(!std::isfinite(degrees))return std::numeric_limits<double>::quiet_NaN();
    double result=std::fmod(degrees,360.0);
    if(result<0)result+=360.0;
    return result==0.0||result>=360.0?0.0:result;
}
// A Windows wheel detent is 120 units. High-resolution wheels can report fractions.
inline double WheelDegrees(int delta){return static_cast<double>(delta)*5.0/120.0;}
struct WheelRevisionChain {
    bool active=false;
    uint64_t generation=0,project=0,site=0,first=0,last=0;
    unsigned pivot=CenterPivot;
    bool Matches(uint64_t g,uint64_t p,uint64_t id,unsigned a,uint64_t current,uint64_t expected) const {
        return active&&generation==g&&project==p&&site==id&&pivot==a&&current==last&&expected>=first&&expected<=last;
    }
    void Record(uint64_t g,uint64_t p,uint64_t id,unsigned a,uint64_t before,uint64_t after){
        if(!Matches(g,p,id,a,before,before)) *this={true,g,p,id,before,after,a};
        else last=after;
    }
};
inline bool ValidSource(const Plan& source){
    return source.complete&&source.pointCount>=3&&source.pointCount<=MaxSitePoints&&ValidFootprint(source);
}
inline bool StoreXZ(Point& p,double x,double z){
    constexpr double limit=std::numeric_limits<float>::max();
    if(!std::isfinite(x)||!std::isfinite(z)||std::abs(x)>limit||std::abs(z)>limit)return false;
    p.x=static_cast<float>(x);p.z=static_cast<float>(z);return true;
}
inline Plan Geometry(const Plan& source){
    Plan next=source;
    next.customSlopes.reset();next.ground.fill(0.0f);
    return next;
}
inline Result Validate(Plan next){
    next.RefreshBounds();
    if(!std::isfinite(next.Width())||!std::isfinite(next.Depth())||!ValidFootprint(next))return {};
    return {true,std::move(next)};
}
// Numeric edits may go beyond the world, unlike a mouse pick. Validate only
// the sampled map extent here, not the executor's cell count or edge margin.
inline bool WithinTerrain(const Plan& plan,const TerrainGrid& grid){
    if(grid.width<=0||grid.depth<=0||!std::isfinite(grid.originX)||!std::isfinite(grid.originZ)
        ||!std::isfinite(grid.stepX)||!std::isfinite(grid.stepZ)||grid.stepX<=0||grid.stepZ<=0)return false;
    const double maxX=static_cast<double>(grid.originX)+static_cast<double>(grid.stepX)*grid.width;
    const double maxZ=static_cast<double>(grid.originZ)+static_cast<double>(grid.stepZ)*grid.depth;
    return ValidSource(plan)&&plan.MinX()>=grid.originX&&plan.MinZ()>=grid.originZ&&plan.MaxX()<maxX&&plan.MaxZ()<maxZ;
}
// Absolute heading of P1 -> P2 in the horizontal X/Z plane: +X=0°, +Z=90°.
// Length always means P1-P2 / P3-P4, width P2-P3 / P4-P1, independent of pivot.
inline RectangleInfo MeasureRectangle(const Plan& source){
    if(source.pointCount!=4||!ValidSource(source))return {};
    const auto a=Difference(source.points[1],source.points[0]);
    const auto b=Difference(source.points[2],source.points[1]);
    const auto c=Difference(source.points[3],source.points[2]);
    const auto d=Difference(source.points[0],source.points[3]);
    const double l=Length(a),w=Length(b);
    // Reporting tolerance for existing float-stored rectangle corners, not a snap rule.
    const double tolerance=0.005;
    const bool rectangular=Length({a.x+c.x,a.z+c.z})<=tolerance
        &&Length({b.x+d.x,b.z+d.z})<=tolerance
        &&std::abs(a.x*b.x+a.z*b.z)<=tolerance*std::max(l,w);
    return {true,rectangular,l,w,NormalizeDegrees(std::atan2(a.z,a.x)*180.0/Pi),
        source.FootprintArea(),l+w+Length(c)+Length(d)};
}
inline Result Rectangle(const Plan& source,unsigned anchor,double length,double width,double degrees){
    if(source.pointCount!=4||anchor>=4||!ValidSource(source)||!std::isfinite(length)||!std::isfinite(width)
        ||!std::isfinite(degrees)||length<MinSitePointSpacing||width<MinSitePointSpacing)return {};
    const auto a=Difference(source.points[1],source.points[0]);
    const auto b=Difference(source.points[2],source.points[0]);
    // Signed polygon area retains the existing point order, including concave quads.
    const auto c=Difference(source.points[3],source.points[0]);
    const double sign=Cross(a,b)+Cross(b,c)>0?1.0:-1.0;
    const double angle=NormalizeDegrees(degrees)*Pi/180.0;
    const XZ u{std::cos(angle),std::sin(angle)},v{-sign*u.z,sign*u.x};
    constexpr double along[4]={0,1,1,0},across[4]={0,0,1,1};
    Plan next=Geometry(source);
    const auto fixed=source.points[anchor];
    for(unsigned i=0;i<4;++i){
        if(i==anchor)continue;
        const double l=(along[i]-along[anchor])*length,w=(across[i]-across[anchor])*width;
        if(!StoreXZ(next.points[i],fixed.x+l*u.x+w*v.x,fixed.z+l*u.z+w*v.z))return {};
    }
    return Validate(std::move(next));
}
inline Result Rotate(const Plan& source,unsigned anchor,double deltaDegrees){
    if(!ValidSource(source)||!std::isfinite(deltaDegrees)||(anchor!=CenterPivot&&anchor>=source.pointCount))return {};
    const Point pivot=anchor==CenterPivot?SiteCentroid(source):source.points[anchor];
    const double angle=NormalizeDegrees(deltaDegrees)*Pi/180.0;
    const double c=std::cos(angle),s=std::sin(angle);
    Plan next=Geometry(source);
    for(unsigned i=0;i<source.pointCount;++i){
        if(i==anchor)continue;
        const auto d=Difference(source.points[i],pivot);
        if(!StoreXZ(next.points[i],pivot.x+d.x*c-d.z*s,pivot.z+d.x*s+d.z*c))return {};
    }
    return Validate(std::move(next));
}
// Derive a signed relative angle from terrain cursor coordinates. Use the drag-start
// geometry each frame; never integrate repeated float rotations. Undefined at pivot.
inline bool DragAngle(Point pivot,Point start,Point cursor,double* degrees){
    if(!degrees)return false;
    const auto a=Difference(start,pivot),b=Difference(cursor,pivot);
    if(!std::isfinite(a.x)||!std::isfinite(a.z)||!std::isfinite(b.x)||!std::isfinite(b.z)
        ||Length(a)<0.000001||Length(b)<0.000001)return false;
    *degrees=std::atan2(Cross(a,b),a.x*b.x+a.z*b.z)*180.0/Pi;
    return std::isfinite(*degrees);
}
}
