// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../core/planning.h"
#include <algorithm>
#include <cmath>
namespace ew::diagram_geometry {
struct XY { double x=0,y=0; };
struct Projection {
    double minX=0,minZ=0,scale=0,x=0,y=0;
    XY Map(double worldX,double worldZ) const {return {x+(worldX-minX)*scale,y+(worldZ-minZ)*scale};}
};
// Fit BOTH footprints in the same X/Z frame. +X right, +Z down.
inline Projection Fit(const Plan& before,const Plan& after,double left,double top,double width,double height) {
    const double x0=std::min(before.MinX(),after.MinX()),z0=std::min(before.MinZ(),after.MinZ());
    const double dx=static_cast<double>(std::max(before.MaxX(),after.MaxX()))-x0;
    const double dz=static_cast<double>(std::max(before.MaxZ(),after.MaxZ()))-z0;
    if(dx<=0||dz<=0||width<=0||height<=0)return {};
    const double scale=std::min(width/dx,height/dz);
    return {x0,z0,scale,left+(width-dx*scale)*.5,top+(height-dz*scale)*.5};
}
inline bool SameFootprint(const Plan& a,const Plan& b) {
    if(a.pointCount!=b.pointCount)return false;
    for(unsigned i=0;i<a.pointCount;++i)if(a.points[i].x!=b.points[i].x||a.points[i].z!=b.points[i].z)return false;
    return true;
}
// Display-only monotonic exaggeration. No changes to the requested or actual grade.
inline double Tilt(double percent) {return std::atan(percent)/1.5707963267948966;}
}
