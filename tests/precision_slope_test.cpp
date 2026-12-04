// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/precision_slope.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ew;
using namespace ew::precision_slope;
namespace {
Plan Sample() {
    Plan p{};p.first=true;p.complete=true;p.pointCount=4;
    p.points[0]={0,30,0};p.points[1]={100,42,0};p.points[2]={100,45,100};p.points[3]={0,31,100};
    p.ground.fill(20.0f);return p;
}
bool Near(double a,double b,double tolerance=0.0001) {return std::abs(a-b)<=tolerance;}
}
int main() {
    unsigned count=0;
    auto check=[&](bool ok){assert(ok);++count;};
    const Plan p=Sample();
    auto v=Calculate(p,0,1,12,Unit::Percent);
    check(v.valid&&Near(v.targetHeight,42)&&Near(v.percent,12)&&Near(v.degrees,6.8427734));
    v=Calculate(p,0,1,-12,Unit::Percent);check(v.valid&&Near(v.targetHeight,18)&&Near(v.percent,-12));
    v=Calculate(p,0,1,12,Unit::Degrees);check(v.valid&&Near(v.targetHeight,51.255656)&&Near(v.degrees,12));
    v=Calculate(p,0,1,-12,Unit::Degrees);check(v.valid&&Near(v.targetHeight,8.744344)&&Near(v.degrees,-12));
    v=Calculate(p,0,1,0,Unit::Percent);check(v.valid&&v.targetHeight==30&&v.riseMeters==0);
    v=Calculate(p,1,0,12,Unit::Percent);check(v.valid&&Near(v.targetHeight,54));
    v=Calculate(p,3,0,5,Unit::Percent);check(v.valid&&Near(v.targetHeight,36));
    v=Calculate(p,0,2,12,Unit::Percent);check(v.valid&&Near(v.horizontalMeters,std::sqrt(20000.0))&&Near(v.targetHeight,46.97056));
    check(!Calculate(p,0,0,12,Unit::Percent).valid);
    check(!Calculate(p,4,0,12,Unit::Percent).valid);
    check(!Calculate(p,0,32,12,Unit::Percent).valid);
    check(!Calculate(p,0,1,90,Unit::Degrees).valid);
    check(!Calculate(p,0,1,-90,Unit::Degrees).valid);
    check(!Calculate(p,0,1,91,Unit::Degrees).valid);
    check(!Calculate(p,0,1,std::numeric_limits<double>::quiet_NaN(),Unit::Percent).valid);
    check(!Calculate(p,0,1,std::numeric_limits<double>::infinity(),Unit::Degrees).valid);
    check(!Calculate(p,0,1,100000,Unit::Percent).valid);
    check(!Calculate(p,0,1,-100100,Unit::Percent).valid);
    check(!Calculate(p,0,1,12,static_cast<Unit>(99)).valid);
    auto q=p;q.complete=false;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.pointCount=33;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.pointCount=2;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.points[1].x=0;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q.points[1].x=4.99f;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q.points[1].x=5;check(Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.points[1].z=std::numeric_limits<float>::infinity();check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.points[0].y=std::numeric_limits<float>::quiet_NaN();check(!Calculate(q,0,1,12,Unit::Percent).valid);
    q=p;q.points[1].y=100000;check(!Calculate(q,0,1,12,Unit::Percent).valid);
    // Float rounding must not produce an out-of-range stored height.
    check(!Calculate(p,0,1,99969.9999,Unit::Percent).valid);
    q=p;q.points[0].y=-30;v=Calculate(q,0,1,-12,Unit::Percent);check(v.valid&&Near(v.targetHeight,-42));
    // The calculation is read-only and the returned value changes just the selected target.
    q=p;v=Calculate(q,0,2,-7.1234,Unit::Percent);check(v.valid&&Near(v.percent,-7.1234));
    check(q.points[2].y==45&&q.points[0].y==30&&q.ground==p.ground);
    q.points[2].y=v.targetHeight;check(q.points[0].y==30&&q.points[1].y==42&&q.points[3].y==31&&q.ground==p.ground);
    check(q.points[2].x==p.points[2].x&&q.points[2].z==p.points[2].z);
    std::cout << count << "/34 precision slope cases PASS\n";
    return count==34?0:1;
}
