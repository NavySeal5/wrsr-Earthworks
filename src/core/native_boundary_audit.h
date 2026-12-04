// SPDX-License-Identifier: GPL-3.0-only
// Read-only whole-boundary diagnostic: no writer and no authorization.
#pragma once
#include "inward_side_slope.h"
#include "terrain_grid.h"
namespace ew::boundary_audit {
using namespace inward_slope;
struct Node {int x=0,z=0;bool outside=false;double h=0;};
struct Layout {TerrainGrid grid{};std::vector<V> polygon;std::vector<Node> nodes;bool valid=false;};
inline bool SameGrid(const TerrainGrid& a,const TerrainGrid& b){return a.originX==b.originX&&a.originZ==b.originZ&&a.stepX==b.stepX&&a.stepZ==b.stepZ&&a.heightScale==b.heightScale&&a.width==b.width&&a.depth==b.depth;}
inline bool Protected(const Layout& l,int x,int z){
    // Any vertex whose complete four-cell support is not inside must remain
    // unchanged to guarantee no exterior bilinear height difference.
    for(int dx:{-1,1})for(int dz:{-1,1}){
        const V p{double(l.grid.originX)+double(l.grid.stepX)*(x+dx),double(l.grid.originZ)+double(l.grid.stepZ)*(z+dz)};
        if(!Inside(l.polygon,p,0)||!Inside(l.polygon,XZ(l.grid.At(x+dx,z+dz)),0))return true;
    }return false;
}
inline Layout Build(const Plan& p,const TerrainGrid& g){
    Layout l;if(!p.complete||!ValidFootprint(p)||g.width<8||g.depth<8||g.width>8192||g.depth>8192||!std::isfinite(g.originX)||!std::isfinite(g.originZ)||!std::isfinite(g.stepX)||!std::isfinite(g.stepZ)||g.stepX<=0||g.stepZ<=0||!std::isfinite(g.heightScale)||g.heightScale<=10||g.heightScale>=100000)return l;
    l.grid=g;for(unsigned i=0;i<p.pointCount;++i)l.polygon.push_back(XZ(p.points[i]));
    for(V q:l.polygon)if(!Inside(l.polygon,q,0))return {};
    GridRect r{};if(!SnapInside(p,g,&r))return {};
    // Two full grid rings past the inside bounds; with fractional edges this
    // includes at least one full outside ring. Bounded diagnostic only.
    r.x0-=2;r.z0-=2;r.x1+=2;r.z1+=2;
    if(r.x0<1||r.z0<1||r.x1>=g.width-1||r.z1>=g.depth-1||r.Count()>4096)return {};
    for(int z=r.z0;z<=r.z1;++z)for(int x=r.x0;x<=r.x1;++x)if(Protected(l,x,z))l.nodes.push_back({x,z,!Inside(l.polygon,XZ(g.At(x,z)),0),0});
    l.valid=!l.nodes.empty();return l;
}
template<class Read> bool Capture(Layout& l,const TerrainGrid& g,Read read){
    if(!l.valid||!SameGrid(l.grid,g))return false;
    std::vector<double> h;h.reserve(l.nodes.size());
    for(const auto& auditNode:l.nodes){double v=0;if(!read(g.At(auditNode.x,auditNode.z),v)||!std::isfinite(v)||std::abs(v)>=100000)return false;h.push_back(v);}
    for(size_t i=0;i<h.size();++i)l.nodes[i].h=h[i];
    return true;
}
struct Result {bool valid=false;size_t changed=0,changedOutside=0,changedInside=0;double maxDelta=0;};
inline Result Compare(const Layout& base,const Layout& end,double epsilon){
    Result r;if(!base.valid||!end.valid||!SameGrid(base.grid,end.grid)||base.nodes.size()!=end.nodes.size()||!std::isfinite(epsilon)||epsilon<0||base.polygon.size()!=end.polygon.size())return r;
    for(size_t i=0;i<base.polygon.size();++i)if(base.polygon[i].x!=end.polygon[i].x||base.polygon[i].z!=end.polygon[i].z)return r;
    for(size_t i=0;i<base.nodes.size();++i){const auto& a=base.nodes[i];const auto& b=end.nodes[i];if(a.x!=b.x||a.z!=b.z||a.outside!=b.outside||!std::isfinite(a.h)||!std::isfinite(b.h))return {};
        const double delta=std::abs(b.h-a.h);r.maxDelta=std::max(r.maxDelta,delta);if(delta>epsilon){++r.changed;if(a.outside)++r.changedOutside;else ++r.changedInside;}}
    r.valid=true;return r;
}
}
