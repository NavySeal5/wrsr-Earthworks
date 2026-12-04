// SPDX-License-Identifier: GPL-3.0-only
// R7: read-only section sampling and edits to the existing Plan, never terrain.
#pragma once
#include "custom_ramp.h"
#include "terrain_grid.h"
#include <limits>
#include <optional>
#include <utility>
namespace ew::terrain_section {
using inward_slope::V;
using inward_slope::Dot;
using inward_slope::Len;
using inward_slope::XZ;
constexpr double eps=1e-8;
enum class Mode { Longitudinal, Transverse, Custom };
struct Line { V start{}, end{}; };
inline bool SameLine(Line a,Line b){return a.start.x==b.start.x&&a.start.z==b.start.z&&a.end.x==b.end.x&&a.end.z==b.end.z;}
inline double Length(Line l){return Len(l.end-l.start);}
inline bool Valid(Line l){return Finite(l.start)&&Finite(l.end)&&std::isfinite(Length(l))&&Length(l)>eps;}
inline V At(Line l,double t){return l.start+(l.end-l.start)*t;}
inline double Station(Line l,V p){return Dot(p-l.start,(l.end-l.start)*(1.0/Length(l)));}
inline std::optional<Line> AxisLine(const Plan& p,Mode mode,double fraction,unsigned from=0,unsigned toward=1){
    if(!p.complete||!ValidFootprint(p)||mode==Mode::Custom||!std::isfinite(fraction)||from>=p.pointCount||toward>=p.pointCount||from==toward)return {};
    V u=XZ(p.points[toward])-XZ(p.points[from]);const double length=Len(u);if(length<=eps)return {};
    u=u*(1.0/length);if(mode==Mode::Transverse)u={-u.z,u.x};const V n{-u.z,u.x},o=XZ(p.points[from]);
    double a=0,b=0,c=0,d=0;
    for(unsigned i=0;i<p.pointCount;++i){const V q=XZ(p.points[i])-o;const double x=Dot(q,u),z=Dot(q,n);a=std::min(a,x);b=std::max(b,x);c=std::min(c,z);d=std::max(d,z);}
    const V offset=o+n*(c+(d-c)*std::clamp(fraction,0.0,1.0));Line l{offset+u*a,offset+u*b};return Valid(l)?std::optional<Line>(l):std::nullopt;
}
inline void AddCrossings(Line l,V a,V b,std::vector<double>& ts){
    const V u=l.end-l.start,v=b-a,w=a-l.start;const double det=Cross(u,v);
    if(std::abs(det)<=eps){if(std::abs(Cross(w,u))<=eps){const double n=Dot(u,u);for(V q:{a,b}){double t=Dot(q-l.start,u)/n;if(t>0&&t<1)ts.push_back(t);}}return;}
    const double t=Cross(w,v)/det,s=Cross(w,u)/det;if(t>0&&t<1&&s>=-eps&&s<=1+eps)ts.push_back(t);
}
struct Interval { double start=0,end=0; bool inside=false; };
inline std::vector<Interval> Intervals(const Plan& p,Line l){
    if(!Valid(l)||!p.complete||!ValidFootprint(p))return {};
    std::vector<double> ts{0,1};for(unsigned i=0;i<p.pointCount;++i)AddCrossings(l,XZ(p.points[i]),XZ(p.points[(i+1)%p.pointCount]),ts);
    std::sort(ts.begin(),ts.end());ts.erase(std::unique(ts.begin(),ts.end(),[](double a,double b){return std::abs(a-b)<eps;}),ts.end());
    std::vector<Interval> out;for(size_t i=1;i<ts.size();++i){auto q=At(l,(ts[i-1]+ts[i])*0.5);out.push_back({ts[i-1],ts[i],p.Contains(static_cast<float>(q.x),static_cast<float>(q.z))});}return out;
}
struct GroundSample {double t=0;std::optional<float> height;};
struct Survey {Line line{};std::vector<GroundSample> points;std::vector<Interval> intervals;double spacing=0;};
// Requested spacing normally half a native cell. Limit only display samples, never footprint or edits.
// Include exact outline and triangulation breakpoints; missing readings remain gaps.
constexpr size_t MaxRegularSegments=16384;
template<class Read> Survey Sample(const Plan& p,Line l,double spacing,Read read,const TerrainGrid* grid=nullptr){
    Survey s;s.line=l;if(!Valid(l)||!std::isfinite(spacing)||spacing<=0)return s;
    s.intervals=Intervals(p,l);if(s.intervals.empty())return s;
    const double len=Length(l);const size_t n=static_cast<size_t>(std::clamp(std::ceil(len/spacing),1.0,static_cast<double>(MaxRegularSegments)));
    s.spacing=len/static_cast<double>(n);std::vector<double> ts;ts.reserve(n+1+p.pointCount*4u);
    for(size_t i=0;i<=n;++i)ts.push_back(static_cast<double>(i)/static_cast<double>(n));
    for(auto i:s.intervals){ts.push_back(i.start);ts.push_back(i.end);ts.push_back((i.start+i.end)*0.5);}
    for(unsigned i=0;i<p.triangleCount;++i)for(unsigned j=0;j<3;++j)AddCrossings(l,XZ(p.points[p.triangles[i][j]]),XZ(p.points[p.triangles[i][(j+1)%3]]),ts);
    // Native lattice crossings make the display resolve grid-boundary features,
    // even when a regular sample would miss one. No additional terrain writer.
    if(grid){
        auto crossing=[&](double start,double end,double origin,double step,int count){
            if(!std::isfinite(origin)||!std::isfinite(step)||step<=0||count<2)return;
            const double delta=end-start;if(std::abs(delta)<=eps)return;
            for(int i=0;i<count;++i){const double t=(origin+step*i-start)/delta;if(t>0&&t<1)ts.push_back(t);}
        };
        crossing(l.start.x,l.end.x,grid->originX,grid->stepX,grid->width);
        crossing(l.start.z,l.end.z,grid->originZ,grid->stepZ,grid->depth);
    }
    std::sort(ts.begin(),ts.end());ts.erase(std::unique(ts.begin(),ts.end(),[](double a,double b){return std::abs(a-b)<eps;}),ts.end());
    s.points.reserve(ts.size());for(double t:ts){V q=At(l,t);float h=0;GroundSample g{t,{}};if(read(static_cast<float>(q.x),static_cast<float>(q.z),&h)&&std::isfinite(h))g.height=h;s.points.push_back(g);}return s;
}
template<class Read> Survey SampleGrid(const Plan& p,Line l,const TerrainGrid& grid,Read read){
    if(grid.width<2||grid.depth<2||!std::isfinite(grid.stepX)||!std::isfinite(grid.stepZ)||grid.stepX<=0||grid.stepZ<=0||!std::isfinite(grid.originX)||!std::isfinite(grid.originZ))return {};
    const auto min=grid.At(0,0),max=grid.At(grid.width-1,grid.depth-1);
    return Sample(p,l,std::min(grid.stepX,grid.stepZ)*0.5,[&](float x,float z,float* h){
        return x>=min.x&&x<=max.x&&z>=min.z&&z<=max.z&&read(x,z,h);
    },&grid);
}
struct ProfileSample {double distance=0;std::optional<float> ground,target,control;};
struct Profile {std::vector<ProfileSample> points;std::vector<bool> plannedSegments;};
// Raw control height differs from blended target at a foot. Explicitly label it in the UI.
inline bool ControlAt(const Plan& p,V q,float* out){
    if(!out)return false;
    if(p.customSlopes){const double h=p.customSlopes->crown.At(q);if(!std::isfinite(h))return false;*out=static_cast<float>(h);return std::isfinite(*out);}
    return p.TargetAt(static_cast<float>(q.x),static_cast<float>(q.z),out);
}
inline Profile Evaluate(const Plan& p,const Survey& s,float blendWidth){
    Profile result;const double len=Length(s.line);if(!Valid(s.line))return result;
    for(auto g:s.points){V q=At(s.line,g.t);ProfileSample r{g.t*len,g.height,{},{}};float h=0;
        if(p.Contains(static_cast<float>(q.x),static_cast<float>(q.z))){if(p.BlendedTargetAt(static_cast<float>(q.x),static_cast<float>(q.z),blendWidth,&h))r.target=h;if(ControlAt(p,q,&h))r.control=h;}
        result.points.push_back(r);}
    for(size_t i=1;i<result.points.size();++i){const V q=At(s.line,(s.points[i-1].t+s.points[i].t)*0.5);result.plannedSegments.push_back(p.Contains(static_cast<float>(q.x),static_cast<float>(q.z))&&result.points[i-1].target.has_value()&&result.points[i].target.has_value());}return result;
}
struct Axis{double lo=0,hi=1,step=0.2;};
inline Axis Scale(double low,double high,unsigned ticks=6){
    if(!std::isfinite(low)||!std::isfinite(high)||high<low)return {};
    const double pad=std::max(0.01,(high-low)*0.06);low-=pad;high+=pad;
    const double raw=(high-low)/static_cast<double>(std::max(2u,ticks));const double power=std::pow(10.0,std::floor(std::log10(raw)));const double ratio=raw/power;
    const double step=(ratio<=1?1:ratio<=2?2:ratio<=5?5:10)*power;
    return {std::floor(low/step)*step,std::ceil(high/step)*step,step};
}
inline Axis HeightAxis(const Profile& profile){double low=std::numeric_limits<double>::infinity(),high=-low;
    for(auto p:profile.points)for(auto h:{p.ground,p.target,p.control})if(h&&std::isfinite(*h)){low=std::min(low,static_cast<double>(*h));high=std::max(high,static_cast<double>(*h));}
    return Scale(low,high);
}
struct Edit {double stationA=0,stationB=0,deltaA=0,deltaB=0;};
// Add an affine height correction along the chosen section direction. Keeps the
// original cross-direction grade and footprint; planar crowns stay planar.
// Extrapolation beyond the two handles is intentional and shown in the preview.
inline custom_slopes::Status Adjust(const Plan& source,Line line,Edit edit,Plan* out){
    if(!out||!source.complete||!ValidFootprint(source)||!Valid(line)||!std::isfinite(edit.stationA)||!std::isfinite(edit.stationB)||edit.stationB-edit.stationA<=eps||!std::isfinite(edit.deltaA)||!std::isfinite(edit.deltaB))return custom_slopes::Status::Invalid;
    Plan next=source;for(unsigned i=0;i<next.pointCount;++i){const double t=(Station(line,XZ(source.points[i]))-edit.stationA)/(edit.stationB-edit.stationA);const double h=static_cast<double>(source.points[i].y)+edit.deltaA+(edit.deltaB-edit.deltaA)*t;
        if(!std::isfinite(h)||std::abs(h)>=100000.0)return custom_slopes::Status::Invalid;
        next.points[i].y=static_cast<float>(h);}
    next.RefreshBounds();const auto status=custom_slopes::Rebuild(next);if(status!=custom_slopes::Status::Ok)return status;*out=std::move(next);return status;
}
// Exact ordinary Site point edit, distinct from an arbitrary terrain sample.
inline custom_slopes::Status AdjustPoint(const Plan& source,unsigned index,double height,Plan* out){
    if(!out||!source.complete||index>=source.pointCount||!std::isfinite(height)||std::abs(height)>=100000.0)return custom_slopes::Status::Invalid;
    Plan next=source;next.points[index].y=static_cast<float>(height);next.RefreshBounds();const auto status=custom_slopes::Rebuild(next);if(status!=custom_slopes::Status::Ok)return status;*out=std::move(next);return status;
}
} // namespace ew::terrain_section
