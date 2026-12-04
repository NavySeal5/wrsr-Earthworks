// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ui/site_slope.h"
#include <cassert>
#include <iostream>
using namespace ew;
using namespace ew::slope_preview;
int main() {
    Plan plan{};
    plan.pointCount=4;
    plan.points[0]={0,30,0}; plan.points[1]={100,42,0};
    plan.points[2]={100,42,100}; plan.points[3]={0,30,100};
    std::size_t next=99;
    assert(SlopeLabel(SiteEdgeSlope(plan,0,next))==u8"+6.84\u00b0 / +12.00%" && next==1);
    assert(SlopeLabel(SiteEdgeSlope(plan,1,next))==u8"0.00\u00b0 / 0.00%" && next==2);
    assert(SlopeLabel(SiteEdgeSlope(plan,2,next))==u8"-6.84\u00b0 / -12.00%" && next==3);
    assert(!SiteEdgeSlope(plan,3,next).valid);
    plan.complete=true;
    assert(SiteEdgeSlope(plan,3,next).valid && next==0);
    plan.points[1].y=30;
    assert(SlopeLabel(SiteEdgeSlope(plan,0,next))==u8"0.00\u00b0 / 0.00%");
    plan.points[1]={50,42,0};
    assert(SlopeLabel(SiteEdgeSlope(plan,0,next))==u8"+13.50\u00b0 / +24.00%");
    plan.pointCount=32; plan.points[31]={0,42,100};
    assert(SlopeLabel(SiteEdgeSlope(plan,31,next))==u8"-6.84\u00b0 / -12.00%" && next==0);
    assert(!SiteEdgeSlope(plan,32,next).valid);
    plan.pointCount=33;
    assert(!SiteEdgeSlope(plan,0,next).valid);
    std::cout << "10/10 actual Plan integration cases PASS\n";
}
