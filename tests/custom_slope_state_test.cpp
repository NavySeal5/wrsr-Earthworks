// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/custom_ramp.h"
#include "../src/core/site_edit_history.h"
#include "../src/core/slim_work_check.h"
#include "../src/core/state_store.h"
#include <cassert>
#include <iostream>
using namespace ew;
namespace cs=ew::custom_slopes;
namespace {
Plan Rectangle(){Plan p{};p.first=p.complete=true;p.pointCount=4;p.points[0]={100,40,100};p.points[1]={400,40,100};p.points[2]={400,40,350};p.points[3]={100,40,350};p.ground.fill(34);p.RefreshBounds();return p;}
bool Near(double a,double b){return std::abs(a-b)<0.0001;}
}
int main(){
    unsigned n=0;auto check=[&](bool ok){if(!ok)std::cerr<<"failed check "<<n+1<<'\n';assert(ok);++n;};
    auto p=Rectangle();cs::Grades grades{};grades[0]=.03;
    check(cs::Attach(p,grades)==cs::Status::Ok&&cs::Matches(p));
    auto ordinary=Rectangle();
    DurableState d{};SavedProject project{};project.id=1;project.name="Test";d.projects.push_back(project);d.selectedProjectId=1;d.draft=ordinary;
    SavedEarthwork site{};site.id=1;site.projectId=1;site.name="Ramp";site.plan=p;site.status=ProjectStatus::Running;site.progress=.4f;site.totalWorkM3=500;site.executionCursor=37;d.earthworks.push_back(site);
    std::vector<uint8_t> bytes;check(EncodeState(d,&bytes));check(bytes[8]==14);DurableState loaded{};check(DecodeState(bytes.data(),bytes.size(),&loaded));
    check(loaded.earthworks.size()==1&&loaded.earthworks[0].plan.customSlopes&&loaded.earthworks[0].plan.customSlopes->requested==grades);
    check(loaded.earthworks[0].status==ProjectStatus::Running&&!loaded.earthworks[0].needsReview&&loaded.earthworks[0].executionCursor==37&&loaded.earthworks[0].progress==.4f);
    check(cs::Matches(loaded.earthworks[0].plan)&&loaded.earthworks[0].plan.ground==p.ground&&!loaded.draft.customSlopes);
    float a=0,b=0;for(int z=100;z<=350;z+=10)for(int x=100;x<=400;x+=10){
        const bool ok1=p.BlendedTargetAt(static_cast<float>(x),static_cast<float>(z),9.765625f,&a);
        const bool ok2=loaded.earthworks[0].plan.BlendedTargetAt(static_cast<float>(x),static_cast<float>(z),9.765625f,&b);
        assert(ok1==ok2&&(!ok1||a==b));
    }
    check(Estimate(p,10).fill==Estimate(loaded.earthworks[0].plan,10).fill);
    // Ordinary saves still emit original schema 13, even after upgrading.
    d.earthworks[0].plan=ordinary;check(EncodeState(d,&bytes)&&bytes[8]==13);check(DecodeState(bytes.data(),bytes.size(),&loaded));check(!loaded.earthworks[0].plan.customSlopes&&loaded.schema==StateSchemaVersion);
    d.draft=p;check(EncodeState(d,&bytes)&&bytes[8]==14);check(DecodeState(bytes.data(),bytes.size(),&loaded)&&loaded.draft.customSlopes&&cs::Matches(loaded.draft));
    auto stale=p;stale.ground[0]+=1;d.draft=stale;check(!EncodeState(d,&bytes)); // do not silently save a different foot
    // Undo/Redo retains slope-only changes, even when the four crown corners match.
    site_edit_history::History history;history.Sync(site_edit_history::Context{1,1,1});
    const auto before=site_edit_history::Capture(ordinary,0,1),after=site_edit_history::Capture(p,0,1);
    check(!site_edit_history::Same(before,after));history.Record(before,after);check(history.CanUndo());
    Plan restored=p;check(site_edit_history::RestoreGeometry(*history.Peek(false),&restored));check(!restored.customSlopes);check(history.Accept(false,after));
    restored.ground.fill(50);check(site_edit_history::RestoreGeometry(*history.Peek(true),&restored));check(restored.customSlopes&&restored.ground==p.ground&&cs::Matches(restored));check(history.Accept(true,before));
    check(restored.TargetAt(250,200,&a)&&Near(a,37));
    // Rebuild after a deliberate crown-height edit. The original source stays intact.
    auto higher=p;for(unsigned i=0;i<higher.pointCount;++i)higher.points[i].y+=.3f;higher.RefreshBounds();check(cs::Rebuild(higher)==cs::Status::Ok&&cs::Matches(higher));
    check(higher.TargetAt(250,340,&a)&&Near(a,40.3));check(p.TargetAt(250,340,&a)&&Near(a,40));
    auto bad=p;bad.points[1].y+=1;bad.RefreshBounds();check(cs::Rebuild(bad)==cs::Status::NonPlanar);check(!cs::Matches(bad));
    // Topology changes preserve the selected edge's grade, not its index alone.
    auto mapping=grades;cs::SplitEdge(mapping,4,0);check(mapping[0]==.03&&mapping[1]==.03&&mapping[2]==0);check(cs::MergeEdge(mapping,5,1)&&mapping==grades);
    mapping={};mapping[3]=.06;cs::SplitEdge(mapping,4,3);check(mapping[0]==.06&&mapping[4]==.06);check(cs::MergeEdge(mapping,5,0)&&mapping[3]==.06);
    mapping=grades;mapping[1]=.04;const auto unchanged=mapping;check(!cs::MergeEdge(mapping,4,1)&&mapping==unchanged);
    // Native candidate selection is exactly the original polygon: no support mask.
    TerrainGrid grid{};grid.width=grid.depth=256;grid.originX=grid.originZ=0;grid.stepX=grid.stepZ=10;grid.heightScale=800;
    GridRect rect{};check(SnapInside(p,grid,&rect));int inside=0;
    for(int z=rect.z0;z<=rect.z1;++z)for(int x=rect.x0;x<=rect.x1;++x){
        const auto plain=slim::Target(ordinary,grid,x,z,&a),custom=slim::Target(p,grid,x,z,&b);
        assert(plain==custom);if(custom==slim::Node::Required)++inside;
    }
    check(inside>0);slim::Measurement measure{};
    check(slim::Measure(p,grid,rect,0.015,[](float,float,float* out){*out=34;return true;},&measure));
    check(measure.volume>0&&!measure.satisfied);
    std::cout<<n<<"/"<<n<<" custom slope save/history/target checks PASS; 806 reload target comparisons, "<<inside<<" native candidates checked\n";
}
