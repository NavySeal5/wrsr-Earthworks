// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/slim_site_state.h"
#include <cassert>
#include <iostream>
using namespace ew;
unsigned checks=0;
void Check(bool ok){++checks;assert(ok);}
bool Same(const Plan& a,const Plan& b){
 if(a.pointCount!=b.pointCount||a.ground!=b.ground||a.safeAngles!=b.safeAngles||a.triangleCount!=b.triangleCount||a.triangles!=b.triangles||a.target!=b.target)return false;
 for(unsigned i=0;i<a.pointCount;++i)if(a.points[i].x!=b.points[i].x||a.points[i].y!=b.points[i].y||a.points[i].z!=b.points[i].z)return false;
 return a.a.x==b.a.x&&a.a.z==b.a.z&&a.b.x==b.b.x&&a.b.z==b.b.z;
}
int main(){
 Plan plan{};plan.first=plan.complete=true;plan.pointCount=4;plan.points[0]={10,20,10};plan.points[1]={60,22,10};plan.points[2]={60,24,60};plan.points[3]={10,22,60};plan.safeAngles=SafeAnglesMode::Roads;plan.RefreshBounds();plan.ground.fill(15);
 DurableState d{};d.terrainFingerprint[0]=42;SavedProject p{};p.id=1;p.name="A";p.facilityIds={100};d.projects.push_back(p);d.selectedProjectId=1;d.draft=plan;
 for(unsigned i=0;i<3;++i){SavedEarthwork e{};e.id=i+1;e.projectId=1;e.name="Site "+std::to_string(i+1);e.status=i==2?ProjectStatus::Paused:ProjectStatus::Running;e.plan=plan;e.progress=.25f;e.totalWorkM3=500;e.executionCursor=9;e.workRemainderM3=7;e.needsReview=i==2;e.allocatedMachines=2;e.allocatedRateUnits=13;d.earthworks.push_back(e);}
 slim::PauseSite(d.earthworks[0],true);const auto& a=d.earthworks[0];Check(a.status==ProjectStatus::Paused&&a.needsReview);Check(a.workRemainderM3==0&&a.allocatedMachines==0&&a.allocatedRateUnits==0);Check(a.executionCursor==9&&a.progress==.25f&&a.totalWorkM3==500);Check(Same(a.plan,plan));Check(d.earthworks[1].status==ProjectStatus::Running);
 std::vector<uint8_t> bytes;Check(EncodeState(d,&bytes));DurableState loaded{};Check(DecodeState(bytes.data(),bytes.size(),&loaded));Check(loaded.schema==StateSchemaVersion);Check(FingerprintMatches(loaded,d.terrainFingerprint));Check(loaded.earthworks.size()==3);Check(Same(loaded.draft,plan));
 for(unsigned i=0;i<3;++i){const auto& x=d.earthworks[i];const auto& y=loaded.earthworks[i];Check(Same(x.plan,y.plan));Check(x.status==y.status&&x.needsReview==y.needsReview);Check(x.executionCursor==y.executionCursor&&x.progress==y.progress&&x.totalWorkM3==y.totalWorkM3&&x.workRemainderM3==y.workRemainderM3);}
 loaded.earthworks[0].status=ProjectStatus::Running;loaded.earthworks[0].workRemainderM3=123;slim::PreserveReview(loaded);Check(loaded.earthworks[0].status==ProjectStatus::Paused&&loaded.earthworks[0].workRemainderM3==0);Check(Same(loaded.earthworks[0].plan,plan));Check(loaded.earthworks[1].status==ProjectStatus::Running);Check(loaded.earthworks[2].status==ProjectStatus::Paused);
 // Shared production helper for both normal Resume and Review & Resume.
 SavedEarthwork ordinary=d.earthworks[1];ordinary.status=ProjectStatus::Paused;
 slim::ResumeMeasured(ordinary,250,false);Check(ordinary.status==ProjectStatus::Running&&!ordinary.needsReview);Check(ordinary.progress==.5f&&ordinary.totalWorkM3==500);Check(ordinary.workRemainderM3==7);Check(ordinary.executionCursor==9&&Same(ordinary.plan,plan));
 SavedEarthwork review=d.earthworks[0];review.workRemainderM3=7;
 slim::ResumeMeasured(review,325,false);Check(review.status==ProjectStatus::Running&&!review.needsReview);Check(std::abs(review.progress-.35f)<1e-6f&&review.totalWorkM3==500);Check(review.workRemainderM3==0);Check(review.executionCursor==9&&Same(review.plan,plan));
 slim::ResumeMeasured(ordinary,0,true);Check(ordinary.status==ProjectStatus::Completed&&ordinary.progress==1);Check(ordinary.workRemainderM3==0&&ordinary.allocatedMachines==0&&ordinary.allocatedRateUnits==0);Check(Same(ordinary.plan,plan));
 SavedEarthwork changed=d.earthworks[0];slim::ResumeMeasured(changed,600,false);Check(changed.progress==0&&changed.totalWorkM3==600);Check(Same(changed.plan,plan));
 bytes.back()^=1;Check(!DecodeState(bytes.data(),bytes.size(),&loaded));Check(loaded.earthworks[0].needsReview);std::cout<<"Slim save/review state checks: "<<checks<<" passed\n";
}
