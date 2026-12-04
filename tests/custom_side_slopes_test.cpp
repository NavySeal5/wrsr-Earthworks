// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/custom_ramp.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ew;
namespace cs=ew::custom_slopes;
using Unit=ew::uniform_ramp::Unit;
namespace {
Plan Rectangle(float w=300,float d=250,float h=40,float ground=34){
    Plan p{};p.first=p.complete=true;p.pointCount=4;
    p.points[0]={0,h,0};p.points[1]={w,h,0};p.points[2]={w,h,d};p.points[3]={0,h,d};
    p.ground.fill(ground);p.RefreshBounds();return p;
}
bool Near(double a,double b,double tolerance=1e-4){return std::abs(a-b)<=tolerance;}
}
int main(){
    unsigned n=0;auto check=[&](bool ok){if(!ok)std::cerr<<"failed check "<<n+1<<'\n';assert(ok);++n;};
    const Plan p=Rectangle();cs::Grades g{};g[0]=0.03;
    const auto r=cs::Calculate(p,0,1,0,0,Unit::Percent,g);
    check(r.status==cs::Status::Ok&&r.plan.customSlopes!=nullptr);
    check(Near(r.plan.customSlopes->crownArea,15000));
    check(Near(r.plan.customSlopes->sides[0].grade,.03));
    check(p.customSlopes==nullptr&&r.plan.ground==p.ground);
    for(unsigned i=0;i<4;++i)check(r.plan.points[i].x==p.points[i].x&&r.plan.points[i].z==p.points[i].z&&r.plan.points[i].y==p.points[i].y);
    float h=0,h2=0;
    check(r.plan.TargetAt(150,0,&h)&&Near(h,34));
    check(r.plan.TargetAt(150,100,&h)&&Near(h,37));
    check(r.plan.TargetAt(150,200,&h)&&Near(h,40));
    check(r.plan.TargetAt(150,240,&h)&&Near(h,40));
    check(!r.plan.TargetAt(150,-1,&h));
    check(!r.plan.TargetAt(301,100,&h));
    check(r.plan.BlendedTargetAt(150,5,10,&h)&&Near(h,34.15));
    check(r.plan.BlendedTargetAt(0,100,10,&h)&&Near(h,34)); // legacy side blend
    check(r.plan.BlendedTargetAt(5,100,10,&h)&&Near(h,35.5));
    check(r.plan.BlendedTargetAt(150,100,10,&h)&&Near(h,37));
    check(Near(MaximumSurfaceGrade(r.plan),0.03));
    const auto estimate=Estimate(r.plan,0); // integral on flat ground: triangle + plateau
    check(Near(estimate.cut,0)&&Near(estimate.fill,270000,300));
    check(Near(r.plan.Vertex(12,12,true,0).y,37.75));
    // Same geometry can be excavated, not just filled.
    const auto cut=cs::Calculate(Rectangle(300,250,28,34),0,1,0,0,Unit::Percent,g);
    check(cut.status==cs::Status::Ok&&Near(cut.plan.customSlopes->crownArea,15000));
    check(cut.plan.TargetAt(150,100,&h)&&Near(h,31));
    check(cut.plan.TargetAt(150,225,&h)&&Near(h,28));
    check(Near(Estimate(cut.plan,0).cut,estimate.fill,0.2));
    // Independent transverse crown: 6 / (0.03-0.005) = 240 m run.
    auto tilted=cs::Calculate(p,0,1,0,.5,Unit::Percent,g);
    check(tilted.status==cs::Status::Ok&&Near(tilted.plan.customSlopes->crownArea,3000,.1));
    check(tilted.plan.TargetAt(150,100,&h)&&Near(h,37));
    check(tilted.plan.TargetAt(150,245,&h)&&Near(h,41.225));
    // Independent longitudinal crown, with a different run at each end.
    tilted=cs::Calculate(p,0,1,.1,0,Unit::Percent,g);
    check(tilted.status==cs::Status::Ok&&Near(tilted.plan.customSlopes->crownArea,13500,.2));
    check(tilted.plan.TargetAt(150,230,&h)&&Near(h,40.15));
    // Two adjacent custom edges, each with its own magnitude.
    g[1]=.06;
    const auto both=cs::Calculate(p,0,1,0,0,Unit::Percent,g);
    check(both.status==cs::Status::Ok&&Near(both.plan.customSlopes->crownArea,10000));
    check(both.plan.TargetAt(250,220,&h)&&Near(h,37));
    check(both.plan.TargetAt(200,100,&h)&&Near(h,37));
    check(both.plan.TargetAt(150,220,&h)&&Near(h,40));
    check(both.plan.TargetAt(300,220,&h)&&Near(h,34));
    check(both.plan.TargetAt(280,220,&h)&&both.plan.TargetAt(270,220,&h2)&&Near((h2-h)/10,.06));
    check(Near(MaximumSurfaceGrade(both.plan),.06));
    // No arbitrary minimum crown width: a 10m strip, 10cm rise fits at 3%.
    g={};g[0]=.03;
    auto thin=cs::Calculate(Rectangle(200,10,34.1f,34),0,1,0,0,Unit::Percent,g);
    check(thin.status==cs::Status::Ok&&thin.plan.customSlopes->crownArea>1000);
    auto narrow=cs::Calculate(Rectangle(200,10,34.24f,34),0,1,0,0,Unit::Percent,g);
    check(narrow.status==cs::Status::Ok&&narrow.plan.customSlopes->crownArea>390); // crown about 2m, no 5m reserve
    check(cs::Calculate(Rectangle(300,180),0,1,0,0,Unit::Percent,g).status==cs::Status::NoCrown);
    check(cs::Calculate(p,0,1,0,3.5,Unit::Percent,g).status==cs::Status::Unreachable);
    // Original path with no custom edges is unchanged, including irregular outlines.
    cs::Grades none{};
    auto old=uniform_ramp::Calculate(p,0,1,3,2,Unit::Percent);
    auto off=cs::Calculate(p,0,1,3,2,Unit::Percent,none);
    check(old.valid&&off.status==cs::Status::Ok&&off.plan.customSlopes==nullptr);
    check(Estimate(old.plan,10).fill==Estimate(off.plan,10).fill);
    for(int z=0;z<=250;z+=25)for(int x=0;x<=300;x+=30){
        const bool a=old.plan.BlendedTargetAt(static_cast<float>(x),static_cast<float>(z),10,&h);
        const bool b=off.plan.BlendedTargetAt(static_cast<float>(x),static_cast<float>(z),10,&h2);
        assert(a==b&&(!a||h==h2));
    }
    auto irregular=p;irregular.pointCount=5;irregular.points[2]={150,40,120};irregular.points[3]={300,40,250};irregular.points[4]={0,40,250};irregular.RefreshBounds();
    check(cs::Calculate(irregular,0,1,0,0,Unit::Percent,none).status==cs::Status::Ok);
    check(cs::Calculate(irregular,0,1,0,0,Unit::Percent,g).status==cs::Status::NonConvex); // new custom prototype only
    // Negative polygon winding must not reverse the inward ramp.
    auto reverse=p;std::swap(reverse.points[1],reverse.points[3]);reverse.RefreshBounds();
    g={};g[3]=.03;auto rev=cs::Calculate(reverse,0,3,0,0,Unit::Percent,g);
    check(rev.status==cs::Status::Ok&&rev.plan.TargetAt(150,100,&h)&&Near(h,37));
    // Rotated convex polygon on flat terrain: same 3% normal grade.
    auto rotated=p;for(unsigned i=0;i<4;++i){const float x=p.points[i].x,z=p.points[i].z;rotated.points[i].x=.6f*x-.8f*z+1200;rotated.points[i].z=.8f*x+.6f*z-2000;}rotated.RefreshBounds();
    g={};g[0]=.03;auto rot=cs::Calculate(rotated,0,1,0,0,Unit::Percent,g);
    check(rot.status==cs::Status::Ok&&Near(rot.plan.customSlopes->crownArea,15000,.02));
    check(rot.plan.TargetAt(1210,-1820,&h)&&Near(h,37));
    // Vary the original foot along the edge; the same normal grade is retained.
    auto uneven=p;for(int z=0;z<GridSide;++z)for(int x=0;x<GridSide;++x)uneven.ground[static_cast<size_t>(z*GridSide+x)]=34.0f+static_cast<float>(x)/GridCells;
    const auto u=cs::Calculate(uneven,0,1,0,0,Unit::Percent,g);
    check(u.status==cs::Status::Ok&&u.plan.TargetAt(150,0,&h)&&Near(h,34.5));
    check(u.plan.TargetAt(150,80,&h)&&u.plan.TargetAt(150,90,&h2)&&Near((h2-h)/10,.03));
    // Same foot and crown: valid no-work edge, not an artificial rejection.
    auto flat=cs::Calculate(Rectangle(300,250,34,34),0,1,0,0,Unit::Percent,g);
    check(flat.status==cs::Status::Ok&&Near(flat.plan.customSlopes->crownArea,75000));
    check(flat.plan.TargetAt(150,100,&h)&&Near(h,34));
    // No-op and failure must not change the original source or enabled profile.
    g[0]=std::numeric_limits<double>::quiet_NaN();check(cs::Calculate(p,0,1,0,0,Unit::Percent,g).status==cs::Status::Invalid);
    check(p.customSlopes==nullptr&&p.points[0].y==40);
    auto cleared=uniform_ramp::Calculate(r.plan,0,1,0,0,Unit::Percent);
    check(cleared.valid&&cleared.plan.customSlopes==nullptr);
    check(cleared.plan.TargetAt(150,100,&h)&&Near(h,40));
    check(r.plan.TargetAt(150,100,&h)&&Near(h,37));
    auto safe=p;safe.safeAngles=SafeAnglesMode::Roads;g={};g[0]=.2;auto steep=cs::Calculate(safe,0,1,0,0,Unit::Percent,g);
    check(steep.status==cs::Status::Ok&&steep.plan.safeAngles==SafeAnglesMode::Roads&&MaximumSurfaceGrade(steep.plan)>MaxRoadGrade);
    std::cout<<n<<"/"<<n<<" custom slope checks PASS; 121 legacy target comparisons PASS\n";
}
