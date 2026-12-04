// SPDX-License-Identifier: GPL-3.0-only
// Portable chart geometry for the R7 overlay. No native reads, writes or ImGui.
#pragma once
#include "../core/terrain_section.h"
namespace ew::section_diagram {
namespace ts=terrain_section;
struct XY {double x=0,y=0;};
struct LabelBox {double x=0,y=0,w=0,h=0;};
inline bool Overlap(LabelBox a,LabelBox b){return a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;}
inline std::optional<LabelBox> PlaceLabel(XY point,double w,double h,LabelBox area,std::vector<LabelBox>& occupied,bool preferBelow=false){
    if(w>area.w||h>area.h||w<=0||h<=0)return {};
    const double upper=point.y-h-6,lower=point.y+7,first=preferBelow?lower:upper,second=preferBelow?upper:lower;
    const std::array<XY,8> positions{{{point.x+10,first},{point.x-w-10,first},{point.x+10,second},{point.x-w-10,second},{point.x-w*.5,first},{point.x-w*.5,second},{point.x+12,point.y-h*.5},{point.x-w-12,point.y-h*.5}}};
    for(auto at:positions){LabelBox b{std::clamp(at.x,area.x,area.x+area.w-w),std::clamp(at.y,area.y,area.y+area.h-h),w,h};bool collision=false;for(auto old:occupied)if(Overlap({b.x-2,b.y-2,b.w+4,b.h+4},old)){collision=true;break;}if(!collision){occupied.push_back(b);return b;}}
    return {};
}
// Presentation-only label placement. Reject line crossings including stroke margin.
struct Segment { XY a,b; };
inline bool Intersects(Segment line,LabelBox box){
    double lo=0.0,hi=1.0;
    const auto clip=[&](double p,double q){if(p==0.0)return q>=0.0;const double t=q/p;if(p<0.0)lo=std::max(lo,t);else hi=std::min(hi,t);return lo<=hi;};
    const double dx=line.b.x-line.a.x,dy=line.b.y-line.a.y;
    return clip(-dx,line.a.x-box.x)&&clip(dx,box.x+box.w-line.a.x)&&clip(-dy,line.a.y-box.y)&&clip(dy,box.y+box.h-line.a.y);
}
inline std::optional<LabelBox> PlaceProfileLabel(XY point,double w,double h,LabelBox area,std::vector<LabelBox>& occupied,const std::vector<Segment>& lines){
    if(w>area.w||h>area.h||w<=0||h<=0)return {};
    const double x=std::clamp(point.x+(point.x<area.x+area.w*.5?12:-w-12),area.x,area.x+area.w-w);
    // Try above then below, gradually moving away without covering the line.
    for(double offset:{8.0,16.0,24.0,32.0,48.0,64.0,96.0,128.0})for(bool below:{false,true}){
        const double y=below?point.y+offset:point.y-h-offset;
        if(y<area.y||y+h>area.y+area.h)continue;
        const LabelBox b{x,y,w,h};const LabelBox margin{x-3,y-3,w+6,h+6};
        bool collision=false;for(auto old:occupied)if(Overlap(margin,old)){collision=true;break;}
        if(!collision)for(auto line:lines)if(Intersects(line,margin)){collision=true;break;}
        if(!collision){occupied.push_back(b);return b;}
    }
    return {}; // Extremely narrow/dense chart: the existing A/B readout remains below it.
}
struct Frame {double left=0,top=0,width=0,height=0,distance=0;ts::Axis heights{};
    bool Valid()const{return std::isfinite(left)&&std::isfinite(top)&&std::isfinite(width)&&std::isfinite(height)&&std::isfinite(distance)&&width>0&&height>0&&distance>0&&heights.hi>heights.lo;}
    XY Map(double station,double h)const{return {left+width*station/distance,top+height*(heights.hi-h)/(heights.hi-heights.lo)};}
    double Height(double y)const{return heights.hi-(y-top)*(heights.hi-heights.lo)/height;}
    double Distance(double x)const{return std::clamp((x-left)/width,0.0,1.0)*distance;}
};
inline Frame Fit(const ts::Profile& p,double distance,double left,double top,double width,double height){return {left,top,width,height,distance,ts::HeightAxis(p)};}
// Optional true vertical exaggeration. Fit both axes inside the canvas;
// do not crop deep terrain or relabel an arbitrary auto-fit as a true ratio.
inline Frame FitScaled(const ts::Profile& p,double distance,double left,double top,double width,double height,double exaggeration){
    Frame f=Fit(p,distance,left,top,width,height);if(!f.Valid()||!std::isfinite(exaggeration)||exaggeration<=0)return f;
    const double range=f.heights.hi-f.heights.lo;const double sx=std::min(width/distance,height/(range*exaggeration));
    f.width=distance*sx;f.height=range*sx*exaggeration;f.left=left+(width-f.width)*.5;f.top=top+(height-f.height)*.5;return f;
}
// Height mapping stays continuous: the initial mouse sensitivity never changes.
// Edge dwell adds height in the same gesture, including at the screen boundary.
struct Drag {bool active=false;Frame frozen{};double initialY=0,edgeDelta=0,grabOffset=0;bool moved=false;
    bool Begin(Frame frame,double mouseY,double handleY=std::numeric_limits<double>::quiet_NaN()){if(!frame.Valid()||!std::isfinite(mouseY))return false;frozen=frame;initialY=mouseY;edgeDelta=0;grabOffset=std::isfinite(handleY)?mouseY-handleY:0;moved=false;active=true;return true;}
    double Delta(double mouseY)const{return active&&std::isfinite(mouseY)?frozen.Height(mouseY)-frozen.Height(initialY)+edgeDelta:0;}
    void Advance(double mouseY,double dt,double visibleTop=-std::numeric_limits<double>::infinity(),double visibleBottom=std::numeric_limits<double>::infinity()){
        if(!active||!std::isfinite(mouseY)||!std::isfinite(dt))return;
        moved=moved||std::abs(mouseY-initialY)>2.0;if(!moved)return;
        const double top=std::max(frozen.top,visibleTop),bottom=std::min(frozen.top+frozen.height,visibleBottom);
        if(bottom<=top)return;
        const double inset=std::min(16.0,(bottom-top)*.12),span=frozen.heights.hi-frozen.heights.lo;
        const double upper=std::clamp((top+inset-mouseY)/inset,0.0,1.0);
        const double lower=std::clamp((mouseY-bottom+inset)/inset,0.0,1.0);
        edgeDelta+=(upper-lower)*span*.65*std::clamp(dt,0.0,.1);
    }
    void End(){active=false;}

};
// Keep the full profile in view while expanding, with the selected grip near
// the cursor. Exact 1x/2x/3x fit resumes on release; this is display-only.
inline Frame FollowDrag(Frame f,const ts::Profile& p,double handleHeight,double mouseY){
    if(!f.Valid()||!std::isfinite(handleHeight)||!std::isfinite(mouseY))return f;
    double low=std::min(handleHeight,f.heights.lo),high=std::max(handleHeight,f.heights.hi);
    for(const auto& v:p.points)for(auto h:{v.ground,v.target,v.control})if(h&&std::isfinite(*h)){low=std::min(low,static_cast<double>(*h));high=std::max(high,static_cast<double>(*h));}
    if(low>=f.heights.lo&&high<=f.heights.hi&&std::abs(f.Map(0,handleHeight).y-mouseY)<2.0)return f;
    const double t=std::clamp((mouseY-f.top)/f.height,.06,.94);
    const double span=std::max({f.heights.hi-f.heights.lo,(high-handleHeight)/t,(handleHeight-low)/(1.0-t)});
    f.heights.hi=handleHeight+t*span;f.heights.lo=f.heights.hi-span;
    f.heights.step=ts::Scale(f.heights.lo,f.heights.hi).step;
    return f;
}
// Site points need not lie on a section. A grip is a proxy on a measured
// planned segment, not a claim that the actual Site point has that elevation.
inline const ts::ProfileSample* PlannedGrip(const ts::Profile& p,double station){
    const ts::ProfileSample* best=nullptr;double delta=std::numeric_limits<double>::infinity();
    for(size_t i=0;i<p.points.size();++i){const auto& v=p.points[i];
        if(!v.target||!((i>0&&i-1<p.plannedSegments.size()&&p.plannedSegments[i-1])||(i<p.plannedSegments.size()&&p.plannedSegments[i])))continue;
        const double d=std::abs(v.distance-station);if(d<delta){best=&v;delta=d;}
    }return best;
}
struct PointGrip {double station=0,response=0;bool valid=false;};
// Compute display-only sensitivity using the *existing* Plan target function.
// This keeps a grip on the actual curve and avoids choosing a foot where the
// selected point has no visible effect. There is no second terrain model.
inline PointGrip SelectPointGrip(const Plan& plan,const ts::Survey& survey,const ts::Profile& profile,unsigned index,float blend){
    if(index>=plan.pointCount||!ts::Valid(survey.line))return {};
    const double projected=ts::Station(survey.line,ts::XZ(plan.points[index]));
    const auto* fallback=PlannedGrip(profile,projected);if(!fallback)return {};
    PointGrip result{fallback->distance,0,true};
    if(plan.customSlopes)return result; // existing planar rules remain unchanged
    Plan probe=plan;probe.points[index].y+=1.0f;
    const double increment=static_cast<double>(probe.points[index].y)-plan.points[index].y;
    if(increment==0)return result;
    double nearest=std::numeric_limits<double>::infinity(),strongest=0;
    PointGrip strong=result;
    for(size_t i=0;i<profile.points.size();++i){const auto& v=profile.points[i];
        if(!v.target||!((i>0&&i-1<profile.plannedSegments.size()&&profile.plannedSegments[i-1])||(i<profile.plannedSegments.size()&&profile.plannedSegments[i])))continue;
        const auto q=ts::At(survey.line,v.distance/ts::Length(survey.line));float oldHeight=0,newHeight=0;
        if(!plan.BlendedTargetAt(static_cast<float>(q.x),static_cast<float>(q.z),blend,&oldHeight)||!probe.BlendedTargetAt(static_cast<float>(q.x),static_cast<float>(q.z),blend,&newHeight))continue;
        const double response=(static_cast<double>(newHeight)-oldHeight)/increment;
        if(response>strongest){strongest=response;strong={v.distance,response,true};}
        const double dist=std::abs(v.distance-projected);
        // Prefer a responsive grip near the point; no planning is blocked.
        if(response>=.25&&dist<nearest){nearest=dist;result={v.distance,response,true};}
    }
    if(result.response==0&&strongest>0)result=strong;
    return result;
}
struct Band {bool fill=false;std::array<XY,4> corners{};};
// Split at the actual crossing of the two linear chart segments. Never color a
// mixed cut/fill segment entirely one color, never bridge missing data.
inline std::vector<Band> Bands(const ts::Profile& p,const Frame& f){
    std::vector<Band> out;if(!f.Valid())return out;
    auto band=[&](double x0,double x1,double g0,double g1,double h0,double h1,bool fill){if(x1>x0)out.push_back({fill,{f.Map(x0,g0),f.Map(x1,g1),f.Map(x1,h1),f.Map(x0,h0)}});};
    for(size_t i=1;i<p.points.size();++i){if(i-1>=p.plannedSegments.size()||!p.plannedSegments[i-1])continue;
        const auto& a=p.points[i-1];const auto& b=p.points[i];if(!a.ground||!a.target||!b.ground||!b.target)continue;
        const double g0=*a.ground,g1=*b.ground,h0=*a.target,h1=*b.target,d0=h0-g0,d1=h1-g1;
        if(d0==0&&d1==0)continue;
        if((d0<0&&d1>0)||(d0>0&&d1<0)){const double t=d0/(d0-d1),x=a.distance+t*(b.distance-a.distance),h=g0+t*(g1-g0);
            band(a.distance,x,g0,h,h0,h,d0>0);band(x,b.distance,h,g1,h,h1,d1>0);
        }else band(a.distance,b.distance,g0,g1,h0,h1,d0+d1>0);
    }return out;
}
// Returns an actual measured station; the UI labels this "sample" rather than
// interpolating fictitious survey readings under the mouse cursor.
inline const ts::ProfileSample* Nearest(const ts::Profile& p,double station){
    if(p.points.empty()||!std::isfinite(station))return nullptr;
    auto i=std::lower_bound(p.points.begin(),p.points.end(),station,[](const ts::ProfileSample& a,double b){return a.distance<b;});
    if(i==p.points.begin())return &*i;
    if(i==p.points.end())return &p.points.back();
    auto prev=i-1;return station-prev->distance<=i->distance-station?&*prev:&*i;
}
inline std::vector<double> DistanceTicks(double length,unsigned maxTicks){
    if(!std::isfinite(length)||length<=0)return {};
    const double raw=length/static_cast<double>(std::max(2u,maxTicks));const double power=std::pow(10.0,std::floor(std::log10(raw)));const double ratio=raw/power;
    const double step=(ratio<=1?1:ratio<=2?2:ratio<=5?5:10)*power;
    std::vector<double> out{0};for(double x=step;x<length-step*.25;x+=step)out.push_back(x);out.push_back(length);return out;
}
}
