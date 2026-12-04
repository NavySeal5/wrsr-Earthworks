// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/slim_work_check.h"
#include "../src/core/optional_debug.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace ew;
namespace { unsigned checks=0;void Check(bool ok,const char* label){++checks;if(!ok){std::cerr<<"FAIL "<<label<<'\n';std::exit(1);}} }
int main(){
 const TerrainGrid g{-100,-100,4,4,1000,64,64};
 Plan p{};p.first=p.complete=true;p.pointCount=4;p.points[0]={-60,10,-60};p.points[1]={-20,10,-60};p.points[2]={-20,10,-20};p.points[3]={-60,10,-20};p.RefreshBounds();p.ground.fill(0);
 GridRect r{};Check(SnapInside(p,g,&r),"snap");Check(slim::ValidPlan(p),"valid polygon");Check(slim::ValidGrid(g,r),"valid grid");
 const auto old=p;unsigned reads=0;auto ground=[&](float,float,float* out){++reads;*out=0;return true;};
 slim::Measurement initial{};Check(slim::Measure(p,g,r,0.02,ground,&initial),"measure start");Check(initial.volume>0&&!initial.satisfied,"positive fill");Check(reads==initial.required,"one read per required vertex");Check(initial.required<=static_cast<unsigned>(r.Count()),"bounded reads");
 slim::Measurement stale{42,7,true};Check(!slim::Measure(p,g,r,0.02,[](float,float,float*){return false;},&stale),"read error");Check(stale.volume==42&&stale.required==7&&stale.satisfied,"failed measurement leaves output unchanged");
 Check(!slim::Measure(p,g,r,0.02,[](float,float,float* out){*out=std::numeric_limits<float>::quiet_NaN();return true;},&stale),"invalid read");
 auto bad=p;bad.ground.fill(std::numeric_limits<float>::quiet_NaN());Check(!slim::Measure(bad,g,r,0.02,ground,&stale),"invalid saved baseline");float y=0;Check(slim::Target(bad,g,12,12,&y)==slim::Node::Invalid,"invalid inside not skipped");Check(slim::Target(p,g,8,8,&y)==slim::Node::Outside,"outside classification");
 bad=p;bad.triangles[0][0]=99;Check(!slim::PlanHeader(bad),"bad triangle index");bad=p;bad.pointCount=33;Check(!slim::PlanHeader(bad),"bad point count");bad=p;bad.a.x+=1;Check(!slim::ValidPlan(bad),"stale bounds");
 auto wrong=r;--wrong.x1;Check(!slim::Measure(p,g,wrong,.02,ground,&stale),"wrong rect");auto badGrid=g;badGrid.heightScale=std::numeric_limits<float>::infinity();Check(!slim::ValidGrid(badGrid,r),"bad scale");Check(!slim::Measure(p,g,r,-1,ground,&stale),"invalid tolerance");
 auto halfway=[&](float x,float z,float* out){float target=0;if(!p.BlendedTargetAt(x,z,4,&target))return false;*out=target*0.5f;return true;};slim::Measurement rem{};Check(slim::Measure(p,g,r,.02,halfway,&rem),"reconcile observed partial write");Check(std::abs(rem.volume/initial.volume-.5)<1e-6,"half actual rest");
 auto review=slim::ReviewProgress(initial.volume,rem.volume,false);Check(std::abs(review.progress-.5f)<1e-6,"geometry progress estimate");Check(review.total==static_cast<float>(initial.volume),"original denominator retained");Check(old.ground==p.ground&&old.triangles==p.triangles&&old.target==p.target,"saved baseline and geometry not mutated");
 auto reached=[&](float x,float z,float* out){return p.BlendedTargetAt(x,z,4,out);};Check(slim::Measure(p,g,r,.02,reached,&rem)&&rem.satisfied&&rem.volume==0,"already satisfied no replay needed");Check(slim::ReviewProgress(initial.volume,0,true).progress==1,"verified completion");Check(slim::ReviewProgress(initial.volume,0,false).progress<1,"no unverified completion");
 Check(slim::ReviewProgress(100,125,false).progress==0,"external change increases rest no invented credit");Check(slim::ReviewProgress(0,125,false).total==125,"legacy no denominator");Check(slim::ReadbackMovesToward(0,10,5,.02),"fill readback");Check(slim::ReadbackMovesToward(10,0,5,.02),"cut readback");Check(!slim::ReadbackMovesToward(0,10,-1,.02),"wrong direction");Check(!slim::ReadbackMovesToward(10,0,11,.02),"wrong direction cut");Check(slim::ReadbackMovesToward(0,10,0,.02),"native no-op allowed but no credit");Check(slim::IncompleteProgress(1)<1,"no unverified 100");
 Check(slim::GeometryCredit(0,10,5)==5,"fill credit");Check(slim::GeometryCredit(10,0,5)==5,"cut credit");Check(slim::GeometryCredit(0,10,-.01f)==0,"no credit for wrong direction");Check(slim::GeometryCredit(0,1,1.5f)==.5,"overshoot only credits geometric improvement");
 unsigned completionReads=0;
 auto notYet=[&](float x,float z,float* out){++completionReads;return ground(x,z,out);};
 Check(slim::CheckComplete(p,g,r,.02,notYet)==slim::Completion::Incomplete,"incomplete early exit");Check(completionReads<initial.required,"no unnecessary completion reads");
 completionReads=0;auto allReached=[&](float x,float z,float* out){++completionReads;return reached(x,z,out);};
 Check(slim::CheckComplete(p,g,r,.02,allReached)==slim::Completion::Satisfied,"all verified completion");Check(completionReads==initial.required,"positive completion checks all required points");
 completionReads=0;auto lateFailure=[&](float x,float z,float* out){if(++completionReads==initial.required)return false;return reached(x,z,out);};
 Check(slim::CheckComplete(p,g,r,.02,lateFailure)==slim::Completion::Invalid,"last required read failure cannot complete");
 unsigned effects=0;optional_debug::Run(false,[&]{++effects;});Check(effects==0,"debug off lazy");optional_debug::Run(true,[&]{++effects;throw 1;});Check(effects==1,"debug on exception isolated");std::cout<<"Slim work checks: "<<checks<<" passed\n";
}
