// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../core/uniform_ramp.h"
namespace ew::ramp_preview {
struct Axis { double percent=0,span=0,rise=0,tilt=0; };
struct Profiles { bool valid=false; Axis longitudinal{},transverse{}; };
// Display only. The virtual crown spans are projections of the footprint, not
// physical transects or measurements of the custom side slopes. Percent is
// supplied by the existing ramp calculator, including degree conversion.
inline Profiles Build(const uniform_ramp::Result& ramp,unsigned from,unsigned toward) {
    const auto& p=ramp.plan;
    if(!ramp.valid||from>=p.pointCount||toward>=p.pointCount||from==toward)return {};
    const auto& a=p.points[from];const auto& b=p.points[toward];
    const double dx=static_cast<double>(b.x)-a.x,dz=static_cast<double>(b.z)-a.z;
    const double len=std::hypot(dx,dz);
    if(!std::isfinite(len)||len<=0.0)return {};
    const double ux=dx/len,uz=dz/len;
    double lmin=0,lmax=0,tmin=0,tmax=0;
    for(unsigned i=0;i<p.pointCount;++i){
        const double x=static_cast<double>(p.points[i].x)-a.x,z=static_cast<double>(p.points[i].z)-a.z;
        const double l=ux*x+uz*z,t=-uz*x+ux*z;
        lmin=std::min(lmin,l);lmax=std::max(lmax,l);tmin=std::min(tmin,t);tmax=std::max(tmax,t);
    }
    const auto axis=[](double percent,double span){
        // Bounded monotone visual exaggeration: small changes remain legible,
        // positive grades rise rightward and zero is horizontal.
        return Axis{percent,span,percent/100.0*span,std::atan(percent)/1.5707963267948966};
    };
    return {true,axis(ramp.alongPercent,lmax-lmin),axis(ramp.crossPercent,tmax-tmin)};
}
}
