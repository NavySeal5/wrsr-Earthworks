// SPDX-License-Identifier: GPL-3.0-only
// C2c2b diagnostic only. Reads a bounded site plus two exterior grid rings.
#pragma once
#include "native_boundary_audit.h"
namespace ew::full_site_audit {
namespace b=boundary_audit;
struct Target {bool present=false;double height=0;bool protectedNode=false;};
struct Survey {b::Layout layout;std::vector<Target> targets;bool valid=false;};
inline Survey Build(const Plan& p,const TerrainGrid& g){
    Survey s;s.layout=b::Build(p,g);if(!s.layout.valid)return {};
    GridRect r{};if(!SnapInside(p,g,&r))return {};
    r.x0-=2;r.x1+=2;r.z0-=2;r.z1+=2;
    s.layout.nodes.clear();
    for(int z=r.z0;z<=r.z1;++z)for(int x=r.x0;x<=r.x1;++x){
        const Point pos=g.At(x,z);const bool outside=!b::Inside(s.layout.polygon,b::XZ(pos),0);
        float target=0;const bool intended=p.Contains(pos.x,pos.z);
        const bool present=intended&&p.BlendedTargetAt(pos.x,pos.z,std::min(g.stepX,g.stepZ),&target);
        if(intended&&(!present||!std::isfinite(target)))return {};
        s.layout.nodes.push_back({x,z,outside,0});
        s.targets.push_back({present,static_cast<double>(target),b::Protected(s.layout,x,z)});
    }
    s.valid=!s.layout.nodes.empty();return s;
}
struct Result {bool valid=false;size_t changed=0,changedOutside=0,changedProtectedInside=0,changedSafe=0,protectedCount=0,targetCount=0,beyondTolerance=0;double maxProtectedDelta=0,maxTargetError=0,maxLatticeResidual=0;};
inline Result Compare(const Survey& base,const b::Layout& end){
    Result r;if(!base.valid||base.targets.size()!=base.layout.nodes.size()||!b::Compare(base.layout,end,0).valid)return r;
    const double quantum=static_cast<double>(end.grid.heightScale)/60000.0;
    if(!std::isfinite(quantum)||quantum<=0)return r;
    for(size_t i=0;i<end.nodes.size();++i){const auto& a=base.layout.nodes[i];const auto& n=end.nodes[i];const auto& t=base.targets[i];
        const double delta=n.h-a.h,absDelta=std::abs(delta);
        if(t.protectedNode) {++r.protectedCount;r.maxProtectedDelta=std::max(r.maxProtectedDelta,absDelta);}
        if(delta!=0){++r.changed;if(n.outside)++r.changedOutside;else if(t.protectedNode)++r.changedProtectedInside;else ++r.changedSafe;
            r.maxLatticeResidual=std::max(r.maxLatticeResidual,std::abs(delta-std::round(delta/quantum)*quantum));}
        if(t.present){if(!std::isfinite(t.height))return {};const double e=std::abs(t.height-n.h);++r.targetCount;r.maxTargetError=std::max(r.maxTargetError,e);if(e>quantum*1.1)++r.beyondTolerance;}
    }r.valid=true;return r;
}
}
