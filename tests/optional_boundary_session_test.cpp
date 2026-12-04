// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/optional_boundary_session.h"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ew;
namespace ob=optional_boundary;
int checks=0;
void ck(bool ok,const char* message){if(!ok){std::cerr<<"FAIL "<<message<<'\n';std::exit(1);}std::cout<<"PASS "<<++checks<<' '<<message<<'\n';}
Plan Rectangle(float size=50){Plan p{};p.first=p.complete=true;p.pointCount=4;p.points[0]={0,34.75f,0};p.points[1]={size,34.75f,0};p.points[2]={size,34.75f,size};p.points[3]={0,34.75f,size};p.ground.fill(33.75f);p.RefreshBounds();return p;}
struct Fixture {
    ob::Observer observer;
    TerrainGrid grid{-1000,-1000,10,10,800,200,200};
    Plan plan=Rectangle();
    std::vector<ob::Event> events;
    std::vector<unsigned> phases;
    unsigned layoutCalls=0,reads=0,baselines=0,gridCalls=0;
    bool layoutOk=true,finalGridOk=true,throwLayout=false,throwRead=false,throwBaseline=false,throwReport=false,throwEmit=false;
    unsigned failAt=0,changeAt=0;
    void Emit(ob::Event e){if(throwEmit)throw std::runtime_error("logger");events.push_back(e);}
    bool Read(Point,double& h){++reads;if(throwRead)throw std::runtime_error("read");if(reads==failAt)return false;h=33.75+(reads==changeAt?1:0);return true;}
    void Begin(bool enabled=true,uint64_t id=1,bool other=false){observer.Begin(enabled,id,other,plan,grid,[&]{++layoutCalls;if(throwLayout)throw std::runtime_error("layout");return layoutOk;},[&](Point p,double& h){return Read(p,h);},[&](ob::Event e){Emit(e);},[&](uint64_t,const full_site_audit::Survey&){if(throwBaseline)throw std::runtime_error("report baseline");++baselines;});}
    void Observe(uint64_t now,bool complete=true,uint64_t id=1){observer.Observe(id,complete,now,[&](TerrainGrid& g){++gridCalls;g=grid;return finalGridOk;},[&](Point p,double& h){return Read(p,h);},[&](ob::Event e){Emit(e);},[&](uint64_t,unsigned phase,uint64_t,const full_site_audit::Survey&,const boundary_audit::Layout&,const full_site_audit::Result&){if(throwReport)throw std::runtime_error("phase report");phases.push_back(phase);});}
    void Invalidate(const char* reason){observer.Invalidate(reason,[&](ob::Event e){Emit(e);});}
    bool Last(ob::State s) const {return !events.empty()&&events.back().state==s;}
};
int main(){
    {Fixture f;f.Begin(false);ck(f.observer.Site()==0&&f.layoutCalls==0&&f.reads==0&&f.events.empty(),"F01 debug off invokes no read, layout or logger");f.Observe(0);ck(f.gridCalls==0&&f.reads==0,"F01 no completion read when disabled");}
    {Fixture f;f.Begin();ck(f.observer.Site()==1&&f.reads==200&&f.baselines==1&&f.Last(ob::State::Baseline),"F02 stable double baseline");f.Observe(0,false);ck(f.gridCalls==0,"F02 no completion capture while running");f.Observe(0);ck(f.phases==std::vector<unsigned>{0},"F02 phase 0 even at zero clock");f.Observe(999);ck(f.phases.size()==1,"F02 wait until one second");f.Observe(1000);f.Observe(5000);ck(f.phases==std::vector<unsigned>({0,1,2})&&f.Last(ob::State::Complete)&&f.observer.Site()==0,"F02 all three phases, measurement complete only");f.Observe(6000);ck(f.phases.size()==3,"F13 no duplicate after completion");}
    {Fixture f;f.layoutOk=false;f.Begin();ck(f.Last(ob::State::Unavailable)&&f.reads==0&&!f.observer.Site(),"F03 layout mismatch is unavailable");}
    {Fixture f;f.failAt=1;f.Begin();ck(f.Last(ob::State::Unavailable)&&f.reads==1&&!f.observer.Site(),"F04 first baseline fails");f.Observe(1000);ck(f.reads==1,"F04 no late baseline");}
    {Fixture f;f.failAt=101;f.Begin();ck(f.Last(ob::State::Unavailable)&&f.reads==101&&!f.observer.Site(),"F04 second baseline fails");}
    {Fixture f;f.changeAt=101;f.Begin();ck(f.Last(ob::State::Invalid)&&!f.observer.Site(),"F04 unstable double baseline invalid");}
    {Fixture f;f.plan=Rectangle(800);f.Begin();ck(f.Last(ob::State::Unavailable)&&f.reads==0&&!f.observer.Site(),"F05 survey budget fails without reads");}
    {Fixture f;f.Begin(true,1,true);ck(f.Last(ob::State::Unavailable)&&f.layoutCalls==0&&!f.observer.Site(),"F06 existing active Site, no survey");}
    {Fixture f;f.Begin();f.Begin(true,2);ck(f.events.size()==3&&f.events[1].state==ob::State::Invalid&&f.events[1].site==1&&f.events[2].site==2&&f.Last(ob::State::Unavailable)&&!f.observer.Site(),"F06 concurrent start invalidates old and skips new");f.Observe(1000);ck(f.reads==200,"F06 no stale follow-up");}
    {Fixture f;f.throwLayout=true;f.Begin();ck(f.Last(ob::State::Unavailable)&&!f.observer.Site(),"F07 layout C++ exception contained");f.Observe(5000);ck(f.layoutCalls==1&&f.reads==0,"F07 no unbounded retry");}
    {Fixture f;f.throwRead=true;f.Begin();ck(f.Last(ob::State::Unavailable)&&!f.observer.Site(),"F07 read exception contained");}
    {Fixture f;f.throwBaseline=true;f.Begin();ck(f.Last(ob::State::Unavailable)&&!f.observer.Site(),"F07 baseline reporting exception contained");}
    {Fixture f;f.throwEmit=true;f.layoutOk=false;f.Begin();ck(!f.observer.Site(),"F07 logger exception contained");}
    for(const char* reason:{"manual pause","restart","resume","world reset","native terrain edit"}){Fixture f;f.Begin();f.Invalidate(reason);ck(f.Last(ob::State::Invalid)&&f.events.back().reason==reason&&!f.observer.Site(),"F11 explicit lifecycle invalidation");f.Observe(1000);ck(f.gridCalls==0,"F11 no reads after invalidation");}
    {Fixture f;f.Begin();f.Observe(0,true,99);ck(f.phases.empty()&&f.observer.Site()==1,"F11 mismatched Site cannot consume baseline");}
    {Fixture f;f.Begin();f.Observe(0);f.Observe(5000);ck(f.Last(ob::State::Invalid)&&!f.observer.Site()&&f.phases.size()==1,"F13 missing one-second phase not labeled complete");}
    {Fixture f;f.Begin();f.Observe(0);f.Observe(1000);f.finalGridOk=false;f.Observe(5000);ck(f.Last(ob::State::Invalid)&&!f.observer.Site()&&f.phases.size()==2,"F13 missing final grid invalidates");}
    {Fixture f;f.Begin();f.failAt=201;f.Observe(0);ck(f.Last(ob::State::Invalid)&&!f.observer.Site()&&f.phases.empty(),"F13 completion read failure invalidates");}
    {Fixture f;f.Begin();f.grid.originX+=1;f.Observe(0);ck(f.Last(ob::State::Invalid)&&!f.observer.Site(),"F13 grid drift invalidates");}
    {Fixture f;f.Begin();f.throwReport=true;f.Observe(0);ck(f.Last(ob::State::Invalid)&&!f.observer.Site(),"F13 report exception cannot leave active session");}
    {Fixture f;f.Begin();f.throwEmit=true;f.Invalidate("reset");ck(!f.observer.Site(),"F11 invalidate succeeds even if logger throws");}
    std::cout<<checks<<'/'<<checks<<" optional boundary lifecycle checks PASS\n";
}
