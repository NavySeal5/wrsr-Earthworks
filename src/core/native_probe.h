// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <algorithm>
namespace ew::native_probe {
// 13 x 13 half-cell lattice, +/- three whole cells. No terrain writes here.
constexpr int HalfRadius=6, Side=2*HalfRadius+1, Count=Side*Side, Center=Count/2;
constexpr double NoiseLimit=0.02;
struct Samples { float value[Count]{}; };
struct Report { bool valid=false; double noise=0, center=0, otherVertex=0, interpolated=0, outer=0; };
inline Report Analyze(const Samples& a,const Samples& b,const Samples& c){
    Report r;
    for(int i=0;i<Count;++i){
        if(!std::isfinite(a.value[i])||!std::isfinite(b.value[i])||!std::isfinite(c.value[i]))return r;
        int x=i%Side-HalfRadius,z=i/Side-HalfRadius;
        double noise=std::abs(double(b.value[i])-a.value[i]);
        double d=double(c.value[i])-b.value[i];
        r.noise=std::max(r.noise,noise);
        if(i==Center)r.center=d;
        else if(x%2==0&&z%2==0)r.otherVertex=std::max(r.otherVertex,std::abs(d));
        else r.interpolated=std::max(r.interpolated,std::abs(d));
        if(std::abs(x)==HalfRadius||std::abs(z)==HalfRadius)r.outer=std::max(r.outer,std::abs(d));
    }
    r.valid=true;return r;
}
inline bool Suspicious(const Report& r){return !r.valid||r.noise>NoiseLimit||r.otherVertex>NoiseLimit||r.outer>NoiseLimit;}
}
