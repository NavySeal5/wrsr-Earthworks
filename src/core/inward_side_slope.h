// SPDX-License-Identifier: GPL-3.0-only
// Stage B research geometry, not an integrated terrain writer.
#pragma once
#include "planning.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
namespace ew::inward_slope {
struct V { double x=0,z=0; };
inline V operator+(V a,V b){return {a.x+b.x,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.z-b.z};}
inline V operator*(V a,double b){return {a.x*b,a.z*b};}
inline double Dot(V a,V b){return a.x*b.x+a.z*b.z;}
inline double Cross(V a,V b){return a.x*b.z-a.z*b.x;}
inline double Len(V a){return std::hypot(a.x,a.z);}
inline bool Finite(V a){return std::isfinite(a.x)&&std::isfinite(a.z);}
inline V XZ(Point p){return {p.x,p.z};}
constexpr double Eps=1e-7;
struct Plane { V origin{},gradient{};double height=0; double At(V p)const{return height+Dot(p-origin,gradient);} };
// R4's virtual reference plane is reconstructed from its actual float point heights.
inline bool PlaneFromPlan(const Plan& p,Plane& out){
    if(!p.complete||!ValidFootprint(p))return false;
    const V a=XZ(p.points[0]);
    const double h=p.points[0].y;
    for(unsigned i=1;i+1<p.pointCount;++i){
        const V u=XZ(p.points[i])-a,v=XZ(p.points[i+1])-a;
        const double det=Cross(u,v);if(std::abs(det)<Eps)continue;
        const double du=double(p.points[i].y)-h,dv=double(p.points[i+1].y)-h;
        Plane q{a,{(du*v.z-dv*u.z)/det,(u.x*dv-v.x*du)/det},h};
        if(!Finite(q.gradient))return false;
        for(unsigned j=0;j<p.pointCount;++j)if(std::abs(q.At(XZ(p.points[j]))-p.points[j].y)>0.001)return false;
        out=q;return true;
    }return false;
}
struct Foot { double t=0,height=0; }; // t in [0,1], sampled ORIGINAL ground at outer edge
struct EdgeSpec { unsigned edge=0;double grade=0;std::vector<Foot> feet; }; // grade ratio, positive magnitude
struct Frame { V a{},u{},n{};double length=0; };
struct Knot { double t=0,foot=0,run=0;V join{};double joinHeight=0; };
struct Strip { unsigned edge=0;Frame frame{};double signedGrade=0;std::vector<Knot> knots; };
enum class Status { Ok, Invalid, NonConvex, NonPlanarCrown, InconsistentFoot, Unreachable, NoRoom, CornerConflict, Overlap };
struct Layout { Status status=Status::Invalid;Plane crown{};std::vector<V> polygon;std::vector<Strip> strips;double area=0,crownArea=0; };
inline double Area(const std::vector<V>& p){double a=0;for(size_t i=0;i<p.size();++i)a+=Cross(p[i]-p[0],p[(i+1)%p.size()]-p[0]);return a*.5;}
inline bool Inside(const std::vector<V>& p,V q,double tolerance=Eps){
    if(p.size()<3||!Finite(q))return false;
    const double sign=Area(p)>0?1:-1;
    for(size_t i=0;i<p.size();++i){const V e=p[(i+1)%p.size()]-p[i];if(sign*Cross(e,q-p[i]) < -tolerance*Len(e))return false;}
    return true;
}
inline Frame EdgeFrame(const std::vector<V>& p,unsigned i){const V a=p[i],d=p[(i+1)%p.size()]-a;const double l=Len(d),s=Area(p)>0?1:-1;const V u=d*(1/l);return {a,u,{-s*u.z,s*u.x},l};}
// Maximum distance on a ray inside a convex footprint. No search outside the polygon.
inline double RayLimit(const std::vector<V>& p,V start,V n){
    const double s=Area(p)>0?1:-1;double limit=std::numeric_limits<double>::infinity();
    for(size_t i=0;i<p.size();++i){const V e=p[(i+1)%p.size()]-p[i];const double a=s*Cross(e,start-p[i]),b=s*Cross(e,n);if(b < -Eps*Len(e))limit=std::min(limit,std::max(0.0,a)/(-b));}
    return limit;
}
inline std::vector<V> Quad(const Strip& s,size_t i){const auto& a=s.knots[i];const auto& b=s.knots[i+1];return {s.frame.a+s.frame.u*(a.t*s.frame.length),s.frame.a+s.frame.u*(b.t*s.frame.length),b.join,a.join};}
// Separating axis test on convex strip segments. Touching is conservatively a conflict.
inline bool Touch(const std::vector<V>& a,const std::vector<V>& b){
    for(const auto* p:{&a,&b})for(size_t i=0;i<p->size();++i){const V e=(*p)[(i+1)%p->size()]-(*p)[i];const double l=Len(e);if(l<Eps)continue;const V axis{-e.z/l,e.x/l};
        auto bounds=[&](const std::vector<V>& q){double lo=Dot(q[0]-a[0],axis),hi=lo;for(V v:q){const double d=Dot(v-a[0],axis);lo=std::min(lo,d);hi=std::max(hi,d);}return std::pair<double,double>{lo,hi};};
        const auto x=bounds(a),y=bounds(b);if(x.second<y.first-Eps||y.second<x.first-Eps)return false;
    }return true;
}
inline Layout Build(const Plan& p,const std::vector<EdgeSpec>& specs,double reserve=5){
    Layout r;auto fail=[](Status s){Layout v;v.status=s;return v;};
    if(!p.complete||!ValidFootprint(p)||!std::isfinite(reserve)||reserve<=0||specs.empty()||specs.size()>p.pointCount)return r;
    for(unsigned i=0;i<p.pointCount;++i)r.polygon.push_back(XZ(p.points[i]));
    r.area=std::abs(Area(r.polygon));
    // Every polygon vertex must be in every inward half-plane. Concave outlines deferred.
    for(V v:r.polygon)if(!Inside(r.polygon,v))return fail(Status::NonConvex);
    if(!PlaneFromPlan(p,r.crown))return fail(Status::NonPlanarCrown);
    double used=0;
    for(const auto& spec:specs){
        if(spec.edge>=p.pointCount||!std::isfinite(spec.grade)||spec.grade<=0||spec.feet.size()<2||spec.feet.size()>4097||spec.feet.front().t!=0||spec.feet.back().t!=1)return fail(Status::Invalid);
        for(const auto& prior:r.strips){if(prior.edge==spec.edge)return fail(Status::Invalid);if((prior.edge+1)%p.pointCount==spec.edge||(spec.edge+1)%p.pointCount==prior.edge)return fail(Status::CornerConflict);}
        Strip st;st.edge=spec.edge;st.frame=EdgeFrame(r.polygon,spec.edge);const auto& f=st.frame;
        int sign=0;double prev=-1;
        for(const auto& foot:spec.feet){
            if(!std::isfinite(foot.t)||!std::isfinite(foot.height)||foot.t<=prev||foot.t>1)return fail(Status::Invalid);
            prev=foot.t;const V base=f.a+f.u*(foot.t*f.length);const double delta=r.crown.At(base)-foot.height;
            if(!std::isfinite(delta))return fail(Status::Invalid);
            if(std::abs(delta)>Eps){const int s=delta>0?1:-1;if(sign&&sign!=s)return fail(Status::InconsistentFoot);sign=s;}
        }
        if(!sign)return fail(Status::InconsistentFoot); // no slope needed; legacy or explicit zero-height handling later
        st.signedGrade=sign*spec.grade;const double relative=st.signedGrade-Dot(r.crown.gradient,f.n);
        if(sign*relative<=Eps)return fail(Status::Unreachable);
        for(const auto& foot:spec.feet){
            const V base=f.a+f.u*(foot.t*f.length);const double delta=r.crown.At(base)-foot.height;
            const double run=std::abs(delta)<=Eps?0:delta/relative;
            const double limit=RayLimit(r.polygon,base,f.n);
            if(!std::isfinite(run)||run<0||!std::isfinite(limit)||run+reserve>limit+Eps)return fail(Status::NoRoom);
            const V join=base+f.n*run;const double height=foot.height+st.signedGrade*run;
            if(!Inside(r.polygon,join)||!std::isfinite(height)||std::abs(height-r.crown.At(join))>1e-5)return fail(Status::NoRoom);
            st.knots.push_back({foot.t,foot.height,run,join,height});
        }
        for(size_t i=0;i+1<st.knots.size();++i){const auto q=Quad(st,i);used+=std::abs(Area(q));
            if(std::abs(Area(q))<=Eps)continue;
            for(const auto& prior:r.strips)for(size_t j=0;j+1<prior.knots.size();++j){const auto v=Quad(prior,j);if(std::abs(Area(v))>Eps&&Touch(q,v))return fail(Status::Overlap);}
        }
        r.strips.push_back(std::move(st));
    }
    r.crownArea=r.area-used;if(!std::isfinite(r.crownArea)||r.crownArea<=Eps)return fail(Status::NoRoom);
    r.status=Status::Ok;return r;
}
// Adapter samples only the selected boundary; piecewise linear interpolation is an approximation.
// This is not a runtime terrain sampler and does not change the supplied Plan.
inline bool SampleFeet(const Plan& p,unsigned edge,unsigned segments,std::vector<Foot>& out){
    out.clear();if(!p.complete||!ValidFootprint(p)||edge>=p.pointCount||segments==0||segments>4096)return false;
    const V a=XZ(p.points[edge]),b=XZ(p.points[(edge+1)%p.pointCount]);std::vector<Foot> f;
    for(unsigned i=0;i<=segments;++i){const double t=double(i)/segments;const V q=a+(b-a)*t;float h=0;if(!p.GroundAt(static_cast<float>(q.x),static_cast<float>(q.z),&h))return false;f.push_back({t,h});}out=std::move(f);return true;
}
enum class Zone { Outside, Crown, Side };
struct Target { Zone zone=Zone::Outside;double height=0;unsigned edge=0; };
inline Target TargetAt(const Layout& l,V q){
    if(l.status!=Status::Ok||!Inside(l.polygon,q,0))return {};
    for(const auto& s:l.strips){const auto& f=s.frame;const V d=q-f.a;const double t=Dot(d,f.u)/f.length,run=Dot(d,f.n);
        if(t < -Eps||t>1+Eps||run< -Eps)continue;
        for(size_t i=0;i+1<s.knots.size();++i){const auto& a=s.knots[i];const auto& b=s.knots[i+1];if(t<a.t-Eps||t>b.t+Eps)continue;
            const double w=std::clamp((t-a.t)/(b.t-a.t),0.0,1.0),limit=a.run+w*(b.run-a.run);
            if(run<=limit+Eps)return {Zone::Side,a.foot+w*(b.foot-a.foot)+s.signedGrade*std::max(0.0,run),s.edge};
            break;
        }
    }return {Zone::Crown,l.crown.At(q),0};
}
}
