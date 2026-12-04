// SPDX-License-Identifier: GPL-3.0-only
#include "native_boundary_audit.h"
#include <iostream>
#include <cstdlib>
using namespace ew;namespace b=boundary_audit;
int n=0;void ck(bool ok,const char* s){if(!ok){std::cerr<<"FAIL "<<s<<'\n';exit(1);}std::cout<<"PASS "<<++n<<' '<<s<<'\n';}
Plan rect(float o=0){Plan p;p.first=p.complete=true;p.pointCount=4;p.points[0]={o,1,o};p.points[1]={o+50,1,o};p.points[2]={o+50,1,o+50};p.points[3]={o,1,o+50};p.RefreshBounds();return p;}
int main(){TerrainGrid g{-1000,-1000,10,10,800,200,200};auto l=b::Build(rect(),g);ck(l.valid,"aligned site");ck(l.nodes.size()==84,"84 protected vertices out of 100");
 ck(!b::Protected(l,101,101),"one cell inward allowed");ck(b::Protected(l,100,101),"boundary vertex protected");ck(b::Protected(l,99,101),"outside vertex protected");
 auto read=[](Point,double& h){h=33.75;return true;};ck(b::Capture(l,g,read),"baseline capture");auto end=l;ck(b::Capture(end,g,read),"stable capture");auto r=b::Compare(l,end,0);ck(r.valid&&r.changed==0&&r.maxDelta==0,"unchanged boundary");
 auto mutate=[&](int x,int z,double h){return b::Capture(end,g,[&](Point p,double& v){v=(p.x==g.At(x,z).x&&p.z==g.At(x,z).z)?h:33.75;return true;});};
 ck(mutate(101,101,34),"interior mutation sampled only protected nodes");ck(b::Compare(l,end,0).changed==0,"fully supported inside change excluded");
 ck(mutate(100,101,34),"boundary mutation captured");r=b::Compare(l,end,0);ck(r.valid&&r.changed==1&&r.changedInside==1&&r.changedOutside==0&&r.maxDelta==.25,"inside center exterior support risk detected");
 ck(mutate(99,101,33.5),"outside mutation captured");r=b::Compare(l,end,0);ck(r.changedOutside==1&&r.changedInside==0,"outside cut detected");
 auto shifted=b::Build(rect(2),g);ck(shifted.valid&&b::Protected(shifted,101,101),"offset protected vertex");ck(!b::Protected(shifted,102,102),"offset safe interior");
 auto wrong=g;wrong.originX+=1;ck(!b::Capture(end,wrong,read),"changed origin rejected");ck(!b::Compare(l,end,-1).valid,"invalid threshold");auto bad=end;bad.nodes.pop_back();ck(!b::Compare(l,bad,0).valid,"incomplete sample rejected");
 ck(!b::Capture(end,g,[](Point,double& h){h=NAN;return true;}),"NaN read rejected");ck(!b::Capture(end,g,[](Point,double&){return false;}),"failed read rejected");ck(b::Compare(l,end,0).changedOutside==1,"failed capture leaves prior snapshot unchanged");
 auto large=rect();large.points[1].x=800;large.points[2].x=800;large.points[2].z=800;large.points[3].z=800;large.RefreshBounds();ck(!b::Build(large,g).valid,"bounded measurement budget");
 auto concave=rect();concave.points[2]={20,1,20};concave.RefreshBounds();ck(!b::Build(concave,g).valid,"concave footprint rejected");
 auto edge=rect(-990);ck(!b::Build(edge,g).valid,"map edge rejected");
 std::cout<<n<<"/"<<n<<" boundary audit checks PASS\n";
}
