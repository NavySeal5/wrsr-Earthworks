// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/uniform_ramp.h"
#include "../src/core/site_edit_history.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ew;
using namespace ew::uniform_ramp;
namespace {
Plan Rectangle() {
    Plan p{};p.first=p.complete=true;p.pointCount=4;
    p.points[0]={0,30,0};p.points[1]={300,42,0};p.points[2]={300,45,50};p.points[3]={0,31,50};
    p.ground.fill(20.0f);p.RefreshBounds();return p;
}
bool Near(double a,double b,double tolerance=0.0001){return std::abs(a-b)<=tolerance;}
}
int main(){
    unsigned n=0;auto check=[&](bool ok){assert(ok);++n;};
    const Plan p=Rectangle();
    auto r=Calculate(p,0,1,12,0,Unit::Percent);
    check(r.valid);check(r.plan.points[0].y==30);check(r.plan.points[1].y==66);check(r.plan.points[2].y==66);check(r.plan.points[3].y==30);
    check(Near(r.alongPercent,12)&&r.crossPercent==0);check(r.minHeight==30&&r.maxHeight==66);check(r.positiveCrossPoint==3&&r.negativeCrossPoint==0);
    check(p.points[1].y==42&&p.points[2].y==45);check(r.plan.ground==p.ground);check(r.plan.pointCount==p.pointCount);
    for(unsigned i=0;i<p.pointCount;++i)check(r.plan.points[i].x==p.points[i].x&&r.plan.points[i].z==p.points[i].z);
    float h=0;check(r.plan.TargetAt(150,25,&h)&&Near(h,48));check(Near(MaximumSurfaceGrade(r.plan),0.12));
    r=Calculate(p,0,1,-12,0,Unit::Percent);check(r.valid&&r.plan.points[1].y==-6&&r.plan.points[2].y==-6);
    r=Calculate(p,0,1,0,0,Unit::Percent);check(r.valid&&r.minHeight==30&&r.maxHeight==30);
    r=Calculate(p,0,1,12,2,Unit::Percent);check(r.valid&&r.plan.points[2].y==67&&r.plan.points[3].y==31);check(Near(MaximumSurfaceGrade(r.plan),std::hypot(.12,.02)));check(r.plan.TargetAt(150,25,&h)&&Near(h,48.5));
    r=Calculate(p,0,1,12,-2,Unit::Percent);check(r.valid&&r.plan.points[2].y==65&&r.plan.points[3].y==29);
    r=Calculate(p,0,1,12,0,Unit::Degrees);check(r.valid&&Near(r.plan.points[1].y,30+300*std::tan(12*3.14159265358979323846/180)));
    r=Calculate(p,1,0,12,2,Unit::Percent);check(r.valid&&r.plan.points[0].y==78&&r.plan.points[3].y==77&&r.plan.points[1].y==42&&r.negativeCrossPoint!=0);
    r=Calculate(p,0,2,12,0,Unit::Percent);check(r.valid&&Near(r.plan.points[2].y,30+.12*std::hypot(300.0,50.0)));check(Near(MaximumSurfaceGrade(r.plan),.12));
    auto q=p;q.points[1]={0,42,300};q.points[2]={-50,45,300};q.points[3]={-50,31,0};q.RefreshBounds();
    r=Calculate(q,0,1,12,2,Unit::Percent);check(r.valid&&r.plan.points[1].y==66&&r.plan.points[2].y==67&&r.plan.points[3].y==31);
    q=p;q.pointCount=5;q.points[2]={350,0,25};q.points[3]={300,0,50};q.points[4]={0,0,50};q.RefreshBounds();
    r=Calculate(q,0,1,12,2,Unit::Percent);check(r.valid&&r.plan.pointCount==5&&Near(r.plan.points[2].y,72.5)&&r.plan.points[4].y==31);check(r.plan.TargetAt(150,25,&h)&&Near(h,48.5));
    q=p;q.pointCount=5;q.points[2]={150,45,25};q.points[3]={300,0,50};q.points[4]={0,0,50};q.RefreshBounds();r=Calculate(q,0,1,12,0,Unit::Percent);check(r.valid&&r.plan.points[2].y==48);
    q=p;q.safeAngles=SafeAnglesMode::Roads;r=Calculate(q,0,1,15,10,Unit::Percent);check(r.valid&&r.plan.safeAngles==SafeAnglesMode::Roads&&MaximumSurfaceGrade(r.plan)>MaxRoadGrade);
    check(!Calculate(p,0,0,12,0,Unit::Percent).valid);check(!Calculate(p,4,0,12,0,Unit::Percent).valid);check(!Calculate(p,0,32,12,0,Unit::Percent).valid);
    check(!Calculate(p,0,1,90,0,Unit::Degrees).valid);check(!Calculate(p,0,1,0,-90,Unit::Degrees).valid);check(!Calculate(p,0,1,std::numeric_limits<double>::quiet_NaN(),0,Unit::Percent).valid);check(!Calculate(p,0,1,0,std::numeric_limits<double>::infinity(),Unit::Percent).valid);check(!Calculate(p,0,1,12,0,static_cast<Unit>(99)).valid);check(!Calculate(p,0,1,100000,0,Unit::Percent).valid);
    q=p;q.complete=false;check(!Calculate(q,0,1,12,0,Unit::Percent).valid);q=p;q.pointCount=2;check(!Calculate(q,0,1,12,0,Unit::Percent).valid);q=p;q.pointCount=33;check(!Calculate(q,0,1,12,0,Unit::Percent).valid);
    q=p;q.points[1].x=0;check(!Calculate(q,0,1,12,0,Unit::Percent).valid);q=p;q.points[2].y=100000;check(!Calculate(q,0,1,12,0,Unit::Percent).valid);q=p;q.points[3].z=std::numeric_limits<float>::quiet_NaN();check(!Calculate(q,0,1,12,0,Unit::Percent).valid);
    q=p;std::swap(q.points[1],q.points[2]);check(!Calculate(q,0,1,12,0,Unit::Percent).valid);
    // Runtime wraps a single Apply command in this same geometry history.
    r=Calculate(p,0,1,12,2,Unit::Percent);site_edit_history::History hist;hist.Sync(site_edit_history::Context{1,1,0});
    auto before=site_edit_history::Capture(p,0,1);auto after=site_edit_history::Capture(r.plan,0,1);
    hist.Record(before,after);check(hist.CanUndo()&&!hist.CanRedo());Plan restored=r.plan;
    check(site_edit_history::RestoreGeometry(*hist.Peek(false),&restored));check(site_edit_history::Same(before,site_edit_history::Capture(restored,0,1)));check(hist.Accept(false,after));check(!hist.CanUndo()&&hist.CanRedo());
    check(site_edit_history::RestoreGeometry(*hist.Peek(true),&restored));check(site_edit_history::Same(after,site_edit_history::Capture(restored,0,1)));check(hist.Accept(true,before));check(hist.CanUndo()&&!hist.CanRedo());
    const auto same=Calculate(r.plan,0,1,12,2,Unit::Percent);check(same.valid&&site_edit_history::Same(after,site_edit_history::Capture(same.plan,0,1)));
    std::cout<<n<<"/"<<n<<" uniform ramp checks PASS\n";
}
