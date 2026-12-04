// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ui/terrain_section_diagram.h"
#include <cassert>
#include <iostream>
using namespace ew;
namespace sd=section_diagram;namespace ts=terrain_section;
int main(){unsigned checks=0;auto ck=[&](bool ok){++checks;if(!ok)std::cerr<<"failed "<<checks<<'\n';assert(ok);};
    for(double y0:{20.,80.,145.,180.})for(double y1:{20.,80.,145.,180.})for(double w:{150.,300.,600.}){
        const sd::LabelBox area{0,0,w,200};
        const std::vector<sd::Segment> lines{{{0,y0},{w,y1}},{{0,150},{w,150}}};
        std::vector<sd::LabelBox> occupied{{-10,y0-14,32,28},{w-22,y1-14,32,28}};
        for(const auto point:{sd::XY{0,y0},sd::XY{w,y1}}){
            auto label=sd::PlaceProfileLabel(point,90,14,area,occupied,lines);
            if(w>=300)ck(label.has_value());
            if(label){ck(label->x>=0&&label->x+label->w<=w&&label->y>=0&&label->y+label->h<=200);for(auto line:lines)ck(!sd::Intersects(line,{label->x-3,label->y-3,label->w+6,label->h+6}));for(size_t i=0;i+1<occupied.size();++i)ck(!sd::Overlap(*label,occupied[i]));}
        }
    }
    ts::Profile p{{{0,30.0f,40.0f,40.0f},{50,-300.0f,40.0f,40.0f},{100,60.0f,40.0f,40.0f}}, {true,true}};
    for(double w:{80,240,600,1200})for(double h:{80,200,500}){
        auto f=sd::Fit(p,100,10,20,w,h);ck(f.Valid());ck(f.heights.lo<=-300&&f.heights.hi>=60);
        for(const auto& v:p.points){auto a=f.Map(v.distance,*v.ground);ck(a.x>=10&&a.x<=10+w&&a.y>=20&&a.y<=20+h);ck(std::abs(f.Height(a.y)-*v.ground)<1e-8);ck(std::abs(f.Distance(a.x)-v.distance)<1e-8);}
        const auto bands=sd::Bands(p,f);ck(bands.size()==3);ck(bands[0].fill&&bands[1].fill&&!bands[2].fill);ck(std::abs(bands[1].corners[1].x-bands[2].corners[0].x)<1e-9);ck(std::abs(bands[1].corners[1].y-bands[1].corners[2].y)<1e-9);
        sd::Drag drag;ck(drag.Begin(f,100));auto diff=drag.Delta(90);ck(diff>0);auto changed=p;changed.points[1].target=5000.0f;auto newFrame=sd::Fit(changed,100,10,20,w,h);ck(newFrame.heights.hi>=5000);ck(drag.Delta(90)==diff);drag.End();ck(drag.Delta(90)==0);
    }
    for(double ratio:{1.,2.,3.})for(double len:{1.,100.,10000.}){auto f=sd::FitScaled(p,len,10,20,600,300,ratio);ck(f.Valid());ck(f.width<=600.00001&&f.height<=300.00001);ck(std::abs((f.height/(f.heights.hi-f.heights.lo))/(f.width/len)-ratio)<1e-8);ck(f.heights.lo<=-300&&f.heights.hi>=60);}
    ck(sd::Nearest(p,22)==&p.points[0]);ck(sd::Nearest(p,35)==&p.points[1]);ck(sd::Nearest(p,1000)==&p.points[2]);
    auto gap=p;gap.points[1].ground.reset();ck(sd::Bands(gap,sd::Fit(gap,100,0,0,100,100)).empty());gap=p;gap.plannedSegments={false,false};ck(sd::Bands(gap,sd::Fit(gap,100,0,0,100,100)).empty());
    for(double len:{.1,1.0,12.0,145.6,10000.0,28284.27})for(unsigned n:{2u,4u,8u,12u}){const auto ticks=sd::DistanceTicks(len,n);ck(ticks.front()==0&&ticks.back()==len);ck(ticks.size()<=n+2);for(size_t i=1;i<ticks.size();++i)ck(ticks[i]>ticks[i-1]);}
    // Fix1: a single held gesture crosses either axis edge without losing height.
    for(double direction:{-1.0,1.0})for(double ratio:{0.0,1.0,2.0,3.0}){
        auto f=sd::FitScaled(p,100,10,40,800,400,ratio);sd::Drag drag;
        const double initial=f.Map(50,40).y;ck(drag.Begin(f,initial,initial));drag.Advance(initial,.1);ck(drag.Delta(initial)==0);
        const double edge=direction>0?f.top:f.top+f.height;
        drag.Advance(edge,.016);double prev=drag.Delta(edge);
        for(int i=0;i<80;++i){drag.Advance(edge,.05);const double d=drag.Delta(edge);ck(direction*(d-prev)>0);prev=d;
            auto edited=p;const double height=40+d;edited.points[1].target=static_cast<float>(height);auto expanded=sd::FollowDrag(f,edited,height,edge);
            ck(expanded.Valid()&&expanded.heights.lo<=std::min(-300.0,height)&&expanded.heights.hi>=std::max(60.0,height));
            const auto mapped=expanded.Map(50,height);ck(mapped.y>=f.top&&mapped.y<=f.top+f.height);
            ck(std::abs(expanded.Height(mapped.y)-height)<1e-7*std::max(1.0,std::abs(height)));}
        const double released=drag.Delta(edge);ck(released==prev);drag.End();ck(!drag.active);
    }
    // Do not change the axis for an ordinary within-range movement.
    auto stable=sd::Fit(p,100,10,40,800,400);auto aligned=sd::FollowDrag(stable,p,40,stable.Map(50,40).y);ck(aligned.heights.lo==stable.heights.lo&&aligned.heights.hi==stable.heights.hi);
    // Real point grips use a station on the existing planned curve, not the
    // selected off-slice point's raw elevation. Keep the underlying Plan edit.
    Plan site{};site.complete=site.first=true;site.pointCount=4;
    site.points[0]={100,22.63f,100};site.points[1]={200,63.8f,100};site.points[2]={200,63.8f,250};site.points[3]={100,22.63f,250};site.ground.fill(35.0f);site.RefreshBounds();
    auto diagonal=ts::Sample(site,{{198,101},{102,260}},5,[](float,float,float* h){*h=35.0f;return true;});auto profile=ts::Evaluate(site,diagonal,10.0f);
    for(unsigned index=0;index<4;++index){auto grip=sd::SelectPointGrip(site,diagonal,profile,index,10.0f);ck(grip.valid);auto* sample=sd::PlannedGrip(profile,grip.station);ck(sample&&sample->target&&sample->distance==grip.station);
        if(grip.response>=.1){Plan changed{};const double targetHeight=site.points[index].y+5.0/grip.response;ck(ts::AdjustPoint(site,index,targetHeight,&changed)==custom_slopes::Status::Ok);
            auto updated=ts::Evaluate(changed,diagonal,10.0f);auto* after=sd::PlannedGrip(updated,grip.station);ck(after&&after->target&&std::abs(static_cast<double>(*after->target)-*sample->target-5.0)<.002);
            for(unsigned j=0;j<4;++j)if(j!=index)ck(changed.points[j].y==site.points[j].y);
        }}
    auto outside=ts::Sample(site,{{1,1},{50,50}},5,[](float,float,float* h){*h=10.0f;return true;});ck(!sd::SelectPointGrip(site,outside,ts::Evaluate(site,outside,10.0f),0,10.0f).valid);
    // Collision-aware labels stay in bounds and never overlap each other.
    for(double w:{80.0,160.0,500.0})for(double h:{80.0,160.0,400.0}){std::vector<sd::LabelBox> placed;
        const sd::LabelBox area{10,20,w,h};for(int i=0;i<16;++i){const auto b=sd::PlaceLabel({10+w*.5,20+h*.5},40,12,area,placed,i%2==0);if(b){ck(b->x>=area.x&&b->y>=area.y&&b->x+b->w<=area.x+area.w&&b->y+b->h<=area.y+area.h);for(size_t j=0;j+1<placed.size();++j)ck(!sd::Overlap(*b,placed[j]));}}
        ck(!placed.empty());}
    std::cout<<"Terrain section diagram: "<<checks<<" checks PASS\n";
}
