// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ui/ramp_preview.h"
#include "../src/core/custom_ramp.h"
#include <cassert>
#include <cstdio>
using namespace ew;
using uniform_ramp::Unit;
namespace {
Plan Rectangle(float h=40.0f){
    Plan p{};p.first=p.complete=true;p.pointCount=4;
    p.points[0]={0,h,0};p.points[1]={100,h,0};p.points[2]={100,h,80};p.points[3]={0,h,80};
    p.ground.fill(34.0f);p.RefreshBounds();return p;
}
bool Near(double a,double b){return std::abs(a-b)<1e-5;}
}
int main(){
    int n=0;auto check=[&](bool ok){if(!ok)std::fprintf(stderr,"failed check %d\n",n+1);assert(ok);++n;};
    const Plan p=Rectangle();
    auto r=uniform_ramp::Calculate(p,0,1,0,0,Unit::Percent);
    const auto flat=ramp_preview::Build(r,0,1);
    check(flat.valid&&flat.longitudinal.tilt==0&&flat.transverse.tilt==0);
    check(Near(flat.longitudinal.span,100)&&Near(flat.transverse.span,80));
    r=uniform_ramp::Calculate(p,0,1,1,0.5,Unit::Percent);
    const auto tilted=ramp_preview::Build(r,0,1);
    check(tilted.valid&&Near(tilted.longitudinal.rise,1)&&Near(tilted.transverse.rise,.4));
    check(tilted.longitudinal.tilt>0&&tilted.transverse.tilt>0);
    r=uniform_ramp::Calculate(p,0,1,3,0.5,Unit::Percent);
    const auto moreL=ramp_preview::Build(r,0,1);
    check(moreL.longitudinal.tilt>tilted.longitudinal.tilt&&moreL.transverse.tilt==tilted.transverse.tilt);
    r=uniform_ramp::Calculate(p,0,1,1,-2,Unit::Percent);
    const auto moreT=ramp_preview::Build(r,0,1);
    check(moreT.transverse.tilt<0&&moreT.longitudinal.tilt==tilted.longitudinal.tilt);
    check(Near(moreT.transverse.rise,-1.6));
    r=uniform_ramp::Calculate(p,0,1,-1,0.5,Unit::Percent);
    const auto negative=ramp_preview::Build(r,0,1);
    check(Near(negative.longitudinal.tilt,-tilted.longitudinal.tilt)&&Near(negative.longitudinal.rise,-1));
    const auto deg=uniform_ramp::Calculate(p,0,1,std::atan(.01)*180/3.14159265358979323846,std::atan(.005)*180/3.14159265358979323846,Unit::Degrees);
    const auto degProfile=ramp_preview::Build(deg,0,1);
    check(Near(degProfile.longitudinal.tilt,tilted.longitudinal.tilt)&&Near(degProfile.transverse.rise,tilted.transverse.rise));
    const auto reverse=uniform_ramp::Calculate(p,1,0,1,0.5,Unit::Percent);
    const auto reversed=ramp_preview::Build(reverse,1,0);
    check(reversed.valid&&Near(reversed.longitudinal.span,100)&&Near(reversed.transverse.span,80));
    const auto diagonal=uniform_ramp::Calculate(p,0,2,1,0.5,Unit::Percent);
    const auto diag=ramp_preview::Build(diagonal,0,2);
    check(diag.valid&&Near(diag.longitudinal.span,std::hypot(100.0,80.0)));
    check(Near(diag.transverse.span,16000.0/std::hypot(100.0,80.0)));
    check(!ramp_preview::Build({},0,1).valid&&!ramp_preview::Build(r,0,0).valid&&!ramp_preview::Build(r,0,5).valid);
    const auto steep=uniform_ramp::Calculate(p,0,1,200,-200,Unit::Percent);
    const auto steepProfile=ramp_preview::Build(steep,0,1);
    check(steepProfile.valid&&steepProfile.longitudinal.tilt<1&&steepProfile.transverse.tilt>-1);
    // Valid custom ramps share exactly the same virtual plane profiles. The
    // original D1 model supplies their actual crown area, including tiny crowns.
    custom_slopes::Grades grades{};grades[0]=.2;grades[2]=.2;
    const auto custom=custom_slopes::Calculate(p,0,1,1,.5,Unit::Percent,grades);
    check(custom.status==custom_slopes::Status::Ok&&custom.plan.customSlopes);
    check(custom.plan.customSlopes->crownArea>0&&custom.plan.customSlopes->crownArea<8000);
    auto samePlane=uniform_ramp::Calculate(p,0,1,1,.5,Unit::Percent);
    samePlane.plan=custom.plan;const auto customProfile=ramp_preview::Build(samePlane,0,1);
    check(Near(customProfile.longitudinal.rise,tilted.longitudinal.rise)&&Near(customProfile.transverse.tilt,tilted.transverse.tilt));
    grades={};grades[0]=.0751; // 6m rise across 80m: narrow but nonzero crown
    const auto tiny=custom_slopes::Calculate(p,0,1,0,0,Unit::Percent,grades);
    check(tiny.status==custom_slopes::Status::Ok&&tiny.plan.customSlopes->crownArea>0&&tiny.plan.customSlopes->crownArea<20);
    check(p.customSlopes==nullptr&&p.points[1].y==40&&p.ground[0]==34);
    std::printf("Ramp preview: %d checks PASS\n",n);
}
