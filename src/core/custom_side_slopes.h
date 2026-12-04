// SPDX-License-Identifier: GPL-3.0-only
// R4.1 D1: custom slope target profile. No native raster restrictions.
#pragma once
#include "inward_side_slope.h"
#include "uniform_ramp.h"
#include <array>
#include <utility>

namespace ew::custom_slopes {
using inward_slope::V;
using inward_slope::Plane;
using inward_slope::Frame;
using inward_slope::Foot;
using inward_slope::Dot;
using inward_slope::Len;
using inward_slope::Area;
using inward_slope::XZ;
constexpr double eps=1e-7;
// Zero means the original edge blending. Other values are positive rise/run.
using Grades=std::array<double,MaxSitePoints>;
enum class Status { Ok, Invalid, NonConvex, NonPlanar, FootCrossesCrown, MixedDirections, Unreachable, BoundaryConflict, NoCrown };
struct Side {
    unsigned edge=0;
    Frame frame{};
    double grade=0; // signed inward slope; positive fill, negative cut
    std::vector<Foot> feet;
};
struct Profile {
    Status status=Status::Invalid;
    Plane crown{};
    Grades requested{};
    std::array<float,GridSide*GridSide> originalGround{};
    std::vector<V> polygon;
    std::vector<Side> sides;
    std::vector<std::vector<V>> crownPieces;
    double crownArea=0;
    bool mixedDirections=false;
    double mixedMaxGrade=0;
    double mixedBoundaryRate=0;

};
inline double Along(const Frame& f,V q){return Dot(q-f.a,f.u)/f.length;}
inline double Inward(const Frame& f,V q){return Dot(q-f.a,f.n);}
// Adapted from the archived B2a/B2b piecewise-linear foot and envelope.
inline double FootAt(const std::vector<Foot>& f,double t){
    if(t<=0)return f.front().height;
    if(t>=1)return f.back().height;
    const auto it=std::lower_bound(f.begin(),f.end(),t,[](const Foot& k,double x){return k.t<x;});
    const auto& b=*it;const auto& a=*(it-1);
    return a.height+(b.height-a.height)*(t-a.t)/(b.t-a.t);
}
inline double RampAt(const Side& s,V q){return FootAt(s.feet,Along(s.frame,q))+s.grade*Inward(s.frame,q);}
// Use the original saved 25x25 ground snapshot, not fresh native reads.
// Split at its grid crossings and at each interval midpoint. The resulting
// piecewise-linear edge trace is exact for axis-aligned edges; for rotated
// edges on uneven terrain it approximates the bilinear snapshot.
inline bool SampleFeet(const Plan& p,const Frame& f,std::vector<Foot>& out){
    std::vector<double> ts{0,1};
    auto crossings=[&](double start,double delta,double low,double span){
        if(std::abs(delta)<=eps)return;
        for(int i=1;i<GridCells;++i){const double t=(low+span*i/GridCells-start)/delta;if(t>eps&&t<1-eps)ts.push_back(t);}
    };
    crossings(f.a.x,f.u.x*f.length,p.MinX(),p.Width());
    crossings(f.a.z,f.u.z*f.length,p.MinZ(),p.Depth());
    std::sort(ts.begin(),ts.end());
    ts.erase(std::unique(ts.begin(),ts.end(),[](double a,double b){return std::abs(a-b)<=eps;}),ts.end());
    std::vector<double> samples;
    for(size_t i=0;i+1<ts.size();++i){samples.push_back(ts[i]);samples.push_back((ts[i]+ts[i+1])*0.5);}
    samples.push_back(1);
    out.clear();
    for(double t:samples){const V q=f.a+f.u*(t*f.length);float h=0;
        if(!p.GroundAt(static_cast<float>(q.x),static_cast<float>(q.z),&h))return false;
        out.push_back({t,h});
        // Remove a redundant middle knot on an exactly linear trace.
        if(out.size()>=3){const auto& a=out[out.size()-3];const auto& b=out[out.size()-2];const auto& c=out.back();
            if(std::abs(b.height-(a.height+(c.height-a.height)*(b.t-a.t)/(c.t-a.t)))<=1e-9)out.erase(out.end()-2);}
    }
    return out.size()>=2;
}
// Half-plane clipping as in B2b, without a protected strip or minimum reserve.
template<class Field> inline std::vector<V> Clip(const std::vector<V>& in,Field field){
    std::vector<V> out;if(in.empty())return out;
    V a=in.back();double fa=field(a);
    for(V b:in){const double fb=field(b);
        if((fa>=0)!=(fb>=0))out.push_back(a+(b-a)*std::clamp(fa/(fa-fb),0.0,1.0));
        if(fb>=0)out.push_back(b);
        a=b;fa=fb;
    }return out;
}
// The mixed envelope is expressed relative to the virtual crown. Each
// normal ray uses the sign of its local foot, not the sign of the whole edge.
inline double FootDelta(const Profile& m,const Side& s,double t){
    return FootAt(s.feet,t)-m.crown.At(s.frame.a+s.frame.u*(t*s.frame.length));
}
inline double MixedResidual(const Profile& m,const Side& s,V q){
    const double d=FootDelta(m,s,Along(s.frame,q));
    const double run=std::max(0.0,Inward(s.frame,q));
    const double grade=m.requested[s.edge],normal=Dot(m.crown.gradient,s.frame.n);
    if(d>0)return std::max(0.0,d-(grade+normal)*run);
    if(d<0)return std::min(0.0,d+(grade-normal)*run);
    return 0;
}
inline bool CrownSeam(const Profile& m,const Side& s,V q){
    if(!m.mixedDirections)return s.grade!=0&&std::abs(RampAt(s,q)-m.crown.At(q))<=1e-5;
    const double d=FootDelta(m,s,Along(s.frame,q));
    if(std::abs(d)<=eps)return false;
    const double rate=m.requested[s.edge]+(d>0?1:-1)*Dot(m.crown.gradient,s.frame.n);
    return std::abs(std::abs(d)-rate*Inward(s.frame,q))<=1e-5;
}
// Break at sampled foot knots and at the exact zero crossings of the
// piecewise-linear foot/crown difference. Also cover projected extensions.
inline std::vector<double> MixedCuts(const Profile& m,const Side& s,const std::vector<V>& poly){
    double lo=Along(s.frame,poly.front()),hi=lo;
    for(V q:poly){lo=std::min(lo,Along(s.frame,q));hi=std::max(hi,Along(s.frame,q));}
    std::vector<double> cuts{lo};for(const auto& k:s.feet)if(k.t>lo&&k.t<hi)cuts.push_back(k.t);cuts.push_back(hi);
    std::vector<double> split;
    for(size_t i=0;i+1<cuts.size();++i){const double a=cuts[i],b=cuts[i+1];split.push_back(a);
        const double da=FootDelta(m,s,a),db=FootDelta(m,s,b);
        if((da<0&&db>0)||(da>0&&db<0))split.push_back(a+(b-a)*da/(da-db));
    }
    split.push_back(hi);return split;
}
inline bool FindMixedCrown(Profile& m){
    m.crownPieces={m.polygon};
    for(const auto& side:m.sides){
        std::vector<std::vector<V>> next;
        for(const auto& poly:m.crownPieces){
            const auto cuts=MixedCuts(m,side,poly);
            for(size_t i=0;i+1<cuts.size();++i){const double a=cuts[i],b=cuts[i+1];if(b<=a)continue;
                auto v=Clip(poly,[&](V q){return Along(side.frame,q)-a;});
                v=Clip(v,[&](V q){return b-Along(side.frame,q);});
                const double da=FootDelta(m,side,a),db=FootDelta(m,side,b);
                const double sign=(da+db)>0?1:-1;
                if(std::max(std::abs(da),std::abs(db))>eps){
                    const double rate=m.requested[side.edge]+sign*Dot(m.crown.gradient,side.frame.n);
                    v=Clip(v,[&](V q){return rate*Inward(side.frame,q)-sign*(da+(db-da)*(Along(side.frame,q)-a)/(b-a));});
                }
                if(v.size()>=3&&std::abs(Area(v))>eps)next.push_back(std::move(v));
            }
        }
        m.crownPieces=std::move(next);if(m.crownPieces.empty())return false;
    }
    m.crownArea=0;for(const auto& poly:m.crownPieces)m.crownArea+=std::abs(Area(poly));
    return std::isfinite(m.crownArea)&&m.crownArea>eps;
}
inline double MixedEnvelope(const Profile& m,V q){
    double cut=0,fill=0;
    for(const auto& side:m.sides){const double d=MixedResidual(m,side,q);cut=std::max(cut,d);fill=std::min(fill,d);}
    return m.crown.At(q)+cut+fill;
}
// A compatible boundary already has its own ramp as the dominant demand.
// Test each pair at every projected foot knot and sign crossing. Between
// knots, the signed clamped ramp cannot exceed the linear own-foot bound
// if both ends satisfy it. This avoids applying correction to valid joins.
inline bool MixedBoundaryCompatible(const Profile& m,const Side& a,const Side& b){
    const V x=a.frame.a,y=x+a.frame.u*a.frame.length;
    auto ts=MixedCuts(m,a,{x,y});
    const double t0=Along(b.frame,x),t1=Along(b.frame,y);
    if(std::abs(t1-t0)>eps)for(double k:MixedCuts(m,b,{x,y})){
        const double t=(k-t0)/(t1-t0);if(t>0&&t<1)ts.push_back(t);
    }
    for(double t:ts){const V q=x+(y-x)*t;
        const double own=FootDelta(m,a,t),other=MixedResidual(m,b,q);
        if(other<std::min(0.0,own)-1e-6||other>std::max(0.0,own)+1e-6)return false;
    }
    return true;
}
// Check whether opposing active ramp pieces intersect in a positive-area
// region. If not, the actual envelope is just one ramp or the crown.
inline bool MixedOpposingOverlap(const Profile& m){
    std::vector<std::vector<V>> cut,fill;
    for(const auto& side:m.sides){const auto knots=MixedCuts(m,side,m.polygon);
        for(size_t i=0;i+1<knots.size();++i){const double a=knots[i],b=knots[i+1];if(b<=a)continue;
            const double da=FootDelta(m,side,a),db=FootDelta(m,side,b);
            if(std::max(std::abs(da),std::abs(db))<=eps)continue;
            const double sign=(da+db)>0?1:-1;
            const double rate=m.requested[side.edge]+sign*Dot(m.crown.gradient,side.frame.n);
            auto v=Clip(m.polygon,[&](V q){return Along(side.frame,q)-a;});
            v=Clip(v,[&](V q){return b-Along(side.frame,q);});
            v=Clip(v,[&](V q){return sign*(da+(db-da)*(Along(side.frame,q)-a)/(b-a))-rate*Inward(side.frame,q);});
            if(v.size()<3||std::abs(Area(v))<=eps)continue;
            auto& opposite=sign>0?fill:cut;
            for(const auto& other:opposite){auto intersection=v;const double orientation=Area(other)>0?1:-1;
                for(size_t j=0;j<other.size()&&!intersection.empty();++j){const V start=other[j],edge=other[(j+1)%other.size()]-start;
                    intersection=Clip(intersection,[&](V q){return orientation*inward_slope::Cross(edge,q-start);});}
                if(intersection.size()>=3&&std::abs(Area(intersection))>eps)return true;
            }
            (sign>0?cut:fill).push_back(std::move(v));
        }
    }
    return false;
}
// A mixed overlap can create incompatible extrapolated ramps at another
// selected boundary. Limit that extrapolation using the original ground
// and distance to the nearest selected segment. The limit is derived from
// the field's Lipschitz bound, not an arbitrary setback or slope cap.
inline double SegmentDistance(const Side& s,V q){
    const V foot=s.frame.a+s.frame.u*(std::clamp(Along(s.frame,q),0.0,1.0)*s.frame.length);
    return Len(q-foot);
}
inline void MixedBounds(const Plan& p,Profile& m){
    const double crown=Len(m.crown.gradient);double ramp=0;
    for(const auto& s:m.sides){
        double tangent=0;
        for(size_t i=1;i<s.feet.size();++i){const auto& a=s.feet[i-1];const auto& b=s.feet[i];
            tangent=std::max(tangent,std::abs((b.height-a.height)/((b.t-a.t)*s.frame.length)));}
        const double g=m.requested[s.edge];
        ramp=std::max(ramp,std::hypot(g,tangent));
    }
    m.mixedMaxGrade=std::max(crown,ramp);
    if(m.sides.size()<2)return;
    const double raw=MixedOpposingOverlap(m)?2*ramp+crown:m.mixedMaxGrade;
    m.mixedMaxGrade=raw;
    bool compatible=true;
    for(size_t i=0;i<m.sides.size();++i)for(size_t j=i+1;j<m.sides.size();++j)
        compatible=compatible&&MixedBoundaryCompatible(m,m.sides[i],m.sides[j])&&MixedBoundaryCompatible(m,m.sides[j],m.sides[i]);
    if(compatible)return;
    double dx=0,dz=0;
    for(int z=0;z<GridSide;++z)for(int x=0;x<GridSide;++x){const size_t i=static_cast<size_t>(z*GridSide+x);
        if(x<GridCells)dx=std::max(dx,std::abs(double(p.ground[i+1])-p.ground[i])*GridCells/p.Width());
        if(z<GridCells)dz=std::max(dz,std::abs(double(p.ground[i+GridSide])-p.ground[i])*GridCells/p.Depth());
    }
    const double ground=std::hypot(dx,dz);
    m.mixedBoundaryRate=raw+ground;
    m.mixedMaxGrade=std::max(raw,ground+m.mixedBoundaryRate);
}
inline bool Compatible(const Side& a,const Side& b){
    std::vector<double> ts{0,1};for(const auto& k:a.feet)ts.push_back(k.t);
    const V x=a.frame.a,y=x+a.frame.u*a.frame.length;
    const double t0=Along(b.frame,x),t1=Along(b.frame,y);
    if(std::abs(t1-t0)>eps)for(const auto& k:b.feet){const double t=(k.t-t0)/(t1-t0);if(t>0&&t<1)ts.push_back(t);}
    // Use all knots, including the other edge's projected breakpoints.
    for(double t:ts){const double own=FootAt(a.feet,t),other=RampAt(b,x+(y-x)*t);
        if(b.grade>0?other<own-1e-6:other>own+1e-6)return false;}
    return true;
}
inline bool FindCrown(Profile& m){
    m.crownPieces={m.polygon};
    for(const auto& side:m.sides){
        // A flat foot that already matches the crown needs no ramp.
        if(side.grade==0)continue;
        std::vector<std::vector<V>> next;
        const double sign=side.grade>0?1:-1;
        for(const auto& poly:m.crownPieces){
            double lo=Along(side.frame,poly.front()),hi=lo;
            for(V q:poly){lo=std::min(lo,Along(side.frame,q));hi=std::max(hi,Along(side.frame,q));}
            std::vector<double> cuts{lo};for(const auto& k:side.feet)if(k.t>lo&&k.t<hi)cuts.push_back(k.t);cuts.push_back(hi);
            for(size_t i=0;i+1<cuts.size();++i){const double a=cuts[i],b=cuts[i+1];if(b<=a)continue;
                auto v=Clip(poly,[&](V q){return Along(side.frame,q)-a;});
                v=Clip(v,[&](V q){return b-Along(side.frame,q);});
                const double fa=FootAt(side.feet,a),fb=FootAt(side.feet,b);
                v=Clip(v,[&](V q){return sign*(fa+(fb-fa)*(Along(side.frame,q)-a)/(b-a)+side.grade*Inward(side.frame,q)-m.crown.At(q));});
                if(v.size()>=3&&std::abs(Area(v))>eps)next.push_back(std::move(v));
            }
        }
        m.crownPieces=std::move(next);if(m.crownPieces.empty())return false;
    }
    m.crownArea=0;for(const auto& poly:m.crownPieces)m.crownArea+=std::abs(Area(poly));
    return std::isfinite(m.crownArea)&&m.crownArea>eps;
}
inline Profile Build(const Plan& p,const Grades& grades){
    auto fail=[](Status status){Profile m;m.status=status;return m;};
    if(!p.complete||!ValidFootprint(p))return fail(Status::Invalid);
    Profile m;m.requested=grades;m.originalGround=p.ground;
    bool active=false;
    for(size_t i=0;i<grades.size();++i){if(!std::isfinite(grades[i])||grades[i]<0||(i>=p.pointCount&&grades[i]!=0))return fail(Status::Invalid);active|=grades[i]>0;}
    if(!active)return fail(Status::Invalid); // disabled path uses original Plan directly
    for(unsigned i=0;i<p.pointCount;++i)m.polygon.push_back(XZ(p.points[i]));
    // The existing custom-envelope prototype is defined on a convex polygon.
    // This does not affect the original FreeDraw/ordinary ramp path.
    for(V v:m.polygon)if(!inward_slope::Inside(m.polygon,v))return fail(Status::NonConvex);
    if(!inward_slope::PlaneFromPlan(p,m.crown))return fail(Status::NonPlanar);
    int commonSign=0;
    for(unsigned i=0;i<p.pointCount;++i){if(grades[i]==0)continue;
        Side s;s.edge=i;s.frame=inward_slope::EdgeFrame(m.polygon,i);
        if(!SampleFeet(p,s.frame,s.feet))return fail(Status::Invalid);
        int sign=0;
        for(const auto& k:s.feet){const double delta=m.crown.At(s.frame.a+s.frame.u*(k.t*s.frame.length))-k.height;
            // Sub-millimetre differences from float plane reconstruction are not a direction change.
            if(std::abs(delta)<=0.001)continue;
            const int direction=delta>0?1:-1;
            if(sign&&sign!=direction)m.mixedDirections=true;
            sign=direction;
        }
        if(sign){if(commonSign&&commonSign!=sign)m.mixedDirections=true;commonSign=sign;}
        s.grade=sign*grades[i];
        m.sides.push_back(std::move(s));
    }
    if(m.mixedDirections){
        for(const auto& side:m.sides){
            const double normal=Dot(m.crown.gradient,side.frame.n),g=m.requested[side.edge];
            for(double t:MixedCuts(m,side,m.polygon)){
                const double d=FootDelta(m,side,t);
                if(std::abs(d)>eps&&g+(d>0?1:-1)*normal<=eps)return fail(Status::Unreachable);
            }
        }
        if(!FindMixedCrown(m))return fail(Status::NoCrown);
        MixedBounds(p,m);m.status=Status::Ok;return m;
    }
    for(const auto& side:m.sides)if(side.grade!=0){const double sign=side.grade>0?1:-1;
        if(sign*(side.grade-Dot(m.crown.gradient,side.frame.n))<=eps)return fail(Status::Unreachable);}
    for(size_t i=0;i<m.sides.size();++i)for(size_t j=i+1;j<m.sides.size();++j){
        // A zero-height edge imposes no extra ramp. Other edges can meet it
        // only if they leave its foot at the crown height.
        const auto& a=m.sides[i];const auto& b=m.sides[j];
        if((b.grade&&!Compatible(a,b))||(a.grade&&!Compatible(b,a)))return fail(Status::BoundaryConflict);
    }
    if(!FindCrown(m))return fail(Status::NoCrown);
    m.status=Status::Ok;return m;
}
inline bool Selected(const Profile& m,unsigned edge){return edge<m.requested.size()&&m.requested[edge]>0;}
inline bool TargetAt(const Profile& m,V q,float* out,const Plan& plan){
    // Caller Plan::TargetAt uses the original polygon membership test.
    if(!out||m.status!=Status::Ok||!std::isfinite(q.x)||!std::isfinite(q.z))return false;
    double h=m.crown.At(q);
    if(m.mixedDirections){
        h=MixedEnvelope(m,q);
        if(m.mixedBoundaryRate>0){
            double distance=std::numeric_limits<double>::infinity();
            for(const auto& s:m.sides)distance=std::min(distance,SegmentDistance(s,q));
            float ground=0;if(!plan.GroundAt(static_cast<float>(q.x),static_cast<float>(q.z),&ground))return false;
            const double limit=m.mixedBoundaryRate*distance;
            h=std::clamp(h,double(ground)-limit,double(ground)+limit);
        }
    }else for(const auto& s:m.sides){if(!s.grade)continue;const double r=RampAt(s,q);h=s.grade>0?std::min(h,r):std::max(h,r);}
    if(!std::isfinite(h)||std::abs(h)>=100000)return false;
    *out=static_cast<float>(h);return true;
}
// Original raw-surface Safe Angles calculation for the new profile: maximum
// crown or ramp gradient (conservative for inactive ramp pieces). The original
// smoothstep/native interpolation is not included, just as on the legacy path.
inline double MaxGrade(const Profile& m){
    if(m.mixedDirections)return m.mixedMaxGrade;
    double result=Len(m.crown.gradient);
    for(const auto& s:m.sides)if(s.grade!=0)for(size_t i=1;i<s.feet.size();++i){
        const auto& a=s.feet[i-1];const auto& b=s.feet[i];
        result=std::max(result,std::hypot(s.grade,(b.height-a.height)/((b.t-a.t)*s.frame.length)));
    }return result;
}
} // namespace ew::custom_slopes
