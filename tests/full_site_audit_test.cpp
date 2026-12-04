// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/full_site_audit.h"
#include <iostream>
#include <cstdlib>
using namespace ew;namespace f=full_site_audit;namespace b=boundary_audit;
int n=0;void ck(bool ok,const char* s){if(!ok){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}std::cout<<"PASS "<<++n<<' '<<s<<'\n';}
Plan rect(float o=0){Plan p;p.first=p.complete=true;p.pointCount=4;p.points[0]={o,34.75f,o};p.points[1]={o+50,34.75f,o};p.points[2]={o+50,34.75f,o+50};p.points[3]={o,34.75f,o+50};p.ground.fill(33.75f);p.RefreshBounds();return p;}
int main(){TerrainGrid g{-1000,-1000,10,10,800,200,200};auto s=f::Build(rect(),g);ck(s.valid,"aligned full survey");ck(s.layout.nodes.size()==100,"all 100 vertices");ck(s.targets.size()==100,"complete target metadata");
 auto read=[](Point,double& h){h=33.75;return true;};ck(b::Capture(s.layout,g,read),"baseline");auto end=s.layout;ck(b::Capture(end,g,read),"second baseline");auto r=f::Compare(s,end);ck(r.valid&&r.changed==0&&r.protectedCount==84,"stable protected classification");ck(r.targetCount==36&&r.beyondTolerance==16&&r.maxTargetError==1,"legacy blend targets");
 auto mutate=[&](int x,int z,double h){return b::Capture(end,g,[&](Point p,double& v){v=(p.x==g.At(x,z).x&&p.z==g.At(x,z).z)?h:33.75;return true;});};
 ck(mutate(101,101,33.75+4.0/75.0),"raise safe node");r=f::Compare(s,end);ck(r.valid&&r.changedSafe==1&&r.changedProtectedInside==0&&r.changedOutside==0,"safe classification");ck(r.maxLatticeResidual<1e-10,"raise quantum model");
 ck(mutate(100,101,33.75-3.0/75.0),"cut protected node");r=f::Compare(s,end);ck(r.changedProtectedInside==1&&r.changedOutside==0&&r.maxProtectedDelta>.039,"inside support risk");ck(r.maxLatticeResidual<1e-10,"cut quantum model");
 ck(mutate(99,101,33.76),"outside edit");r=f::Compare(s,end);ck(r.changedOutside==1&&r.maxLatticeResidual>.003,"outside and off lattice");
 ck(b::Capture(end,g,read),"restore samples");for(size_t i=0;i<end.nodes.size();++i)if(s.targets[i].present)end.nodes[i].h=s.targets[i].height; r=f::Compare(s,end);ck(r.valid&&r.beyondTolerance==0&&r.maxTargetError==0,"exact target measurement");
 auto shifted=f::Build(rect(2),g);ck(shifted.valid&&shifted.layout.nodes.size()==81,"offset survey");size_t protectedInside=0;for(size_t i=0;i<shifted.targets.size();++i)if(shifted.targets[i].protectedNode&&!shifted.layout.nodes[i].outside)++protectedInside;ck(protectedInside==16,"offset inner protected ring");
 auto bad=end;bad.nodes.pop_back();ck(!f::Compare(s,bad).valid,"missing measurement");bad=end;bad.grid.originX+=1;ck(!f::Compare(s,bad).valid,"origin drift");bad=end;bad.nodes[0].h=NAN;ck(!f::Compare(s,bad).valid,"invalid measured height");auto noTargets=s;noTargets.targets.pop_back();ck(!f::Compare(noTargets,end).valid,"incomplete metadata");
 auto large=rect();large.points[1].x=800;large.points[2].x=800;large.points[2].z=800;large.points[3].z=800;large.RefreshBounds();ck(!f::Build(large,g).valid,"budget limit");ck(!f::Build(rect(-990),g).valid,"map edge fails");
 std::cout<<n<<"/"<<n<<" full site audit checks PASS\n";
}
