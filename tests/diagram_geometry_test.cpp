// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ui/diagram_geometry.h"
#include "../src/core/precision_dimensions.h"
#include <cassert>
#include <cstdio>
using namespace ew;
namespace dg=diagram_geometry;
int main(){
    Plan p{};p.complete=p.first=true;p.pointCount=4;
    p.points[0]={-7403,13.57f,-2295.6f};p.points[1]={-7303,13.57f,-2295.6f};
    p.points[2]={-7303,13.57f,-2345.6f};p.points[3]={-7403,13.57f,-2345.6f};p.RefreshBounds();
    unsigned n=0;const auto check=[&](bool ok){assert(ok);++n;};
    const auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
    auto resized=precision_dimensions::Rectangle(p,2,150,80,0);check(resized.valid);
    check(!dg::SameFootprint(p,resized.plan));check(dg::SameFootprint(p,p));
    const auto q=dg::Fit(p,resized.plan,65,64,400,200);check(q.scale>0);
    const auto a=q.Map(p.points[2].x,p.points[2].z),b=q.Map(resized.plan.points[2].x,resized.plan.points[2].z);
    check(a.x==b.x&&a.y==b.y);
    for(double w:{120.,400.,1500.})for(double h:{100.,300.,450.})for(double angle:{0.,35.,90.,180.,270.,-45.}){
        auto r=precision_dimensions::Rotate(resized.plan,2,angle);check(r.valid);
        const auto f=dg::Fit(p,r.plan,65,64,w,h);check(f.scale>0);
        for(const Plan* s:{static_cast<const Plan*>(&p),static_cast<const Plan*>(&r.plan)})for(unsigned i=0;i<s->pointCount;++i){
            const auto v=f.Map(s->points[i].x,s->points[i].z);check(v.x>=65-1e-8&&v.x<=65+w+1e-8&&v.y>=64-1e-8&&v.y<=64+h+1e-8);
            const auto v2=f.Map(s->points[(i+1)%s->pointCount].x,s->points[(i+1)%s->pointCount].z);
            const auto meters=precision_dimensions::Length(precision_dimensions::Difference(s->points[i],s->points[(i+1)%s->pointCount]));
            check(near(std::hypot(v2.x-v.x,v2.y-v.y),meters*f.scale));
        }
        const auto fixed=f.Map(r.plan.points[2].x,r.plan.points[2].z),source=f.Map(p.points[2].x,p.points[2].z);check(fixed.x==source.x&&fixed.y==source.y);
    }
    check(dg::Tilt(0)==0);double previous=-1;
    for(double grade:{-10000.,-10.,-3.,-1.,-.01,0.,.01,1.,3.,10.,10000.}){const auto tilt=dg::Tilt(grade);check(tilt>previous&&tilt<1);check(near(tilt,-dg::Tilt(-grade)));previous=tilt;}
    std::printf("Diagram geometry: %u checks PASS\n",n);
}
