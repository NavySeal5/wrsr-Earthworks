// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/terrain_section.h"
#include "../src/core/site_edit_history.h"
#include "../src/core/terrain_section_session.h"
#include <cassert>
#include <iostream>
using namespace ew;
namespace ts=terrain_section;
namespace cs=custom_slopes;
static Plan Rect(float w=300.0f,float d=250.0f,float h=40.0f,float g=34.0f){Plan p{};p.first=p.complete=true;p.pointCount=4;p.points[0]={0,h,0};p.points[1]={w,h,0};p.points[2]={w,h,d};p.points[3]={0,h,d};p.ground.fill(g);p.RefreshBounds();return p;}
static bool Near(double a,double b,double e=0.0001){return std::abs(a-b)<=e;}
int main(){unsigned checks=0;auto ck=[&](bool ok){++checks;if(!ok)std::cerr<<"failed "<<checks<<'\n';assert(ok);};
    const Plan p=Rect();const auto longitudinal=ts::AxisLine(p,ts::Mode::Longitudinal,.5);const auto transverse=ts::AxisLine(p,ts::Mode::Transverse,.5);
    ck(longitudinal.has_value()&&transverse.has_value());ck(Near(ts::Length(*longitudinal),300));ck(Near(ts::Length(*transverse),250));ck(Near(longitudinal->start.z,125));ck(Near(transverse->start.x,150));
    ck(!ts::AxisLine(p,ts::Mode::Custom,.5));ck(!ts::AxisLine(p,ts::Mode::Longitudinal,.5,1,1));ck(!ts::Valid({{0,0},{0,0}}));
    // Real-height callback can be deeper than the plan's saved ground snapshot.
    unsigned reads=0;auto read=[&](float x,float,float* out){++reads;*out=34.0f-240.0f*std::max(0.0f,1.0f-std::abs(x-150.0f)/100.0f);return true;};
    auto s=ts::Sample(p,*longitudinal,5,read);ck(reads==s.points.size());ck(s.points.size()>=61);ck(Near(s.spacing,5));
    const auto prof=ts::Evaluate(p,s,10);ck(prof.points.size()==s.points.size());ck(prof.plannedSegments.size()+1==prof.points.size());
    const auto axis=ts::HeightAxis(prof);ck(axis.lo<=-206&&axis.hi>=40&&axis.step>0);ck(reads==s.points.size());
    for(size_t i=0;i<prof.points.size();++i){const auto& v=prof.points[i];const auto q=ts::At(s.line,s.points[i].t);float h=0.0f;ck(v.target.has_value()==p.BlendedTargetAt(static_cast<float>(q.x),static_cast<float>(q.z),10,&h));if(v.target)ck(*v.target==h);}
    // Re-evaluating the plan never calls the terrain reader.
    const auto baselineReads=reads;Plan edited;ck(ts::Adjust(p,s.line,{0,300,0,6},&edited)==cs::Status::Ok);ck(edited.points[0].y==40&&edited.points[1].y==46&&edited.points[2].y==46&&edited.points[3].y==40);
    ck(edited.ground==p.ground&&p.points[1].y==40);ck(ts::Evaluate(edited,s,10).points.size()==s.points.size());ck(reads==baselineReads);
    for(unsigned i=0;i<4;++i)ck(edited.points[i].x==p.points[i].x&&edited.points[i].z==p.points[i].z);
    // Preserve cross-slope and custom edge settings while tilting crown.
    cs::Grades grades{};grades[0]=.1;const auto ramp=cs::Calculate(p,0,1,.5,.5,uniform_ramp::Unit::Percent,grades);ck(ramp.status==cs::Status::Ok);
    ck(ts::Adjust(ramp.plan,*longitudinal,{0,300,1,4},&edited)==cs::Status::Ok);ck(cs::Requested(edited)==grades);ck(cs::Matches(edited));ck(Near(edited.points[3].y-edited.points[0].y,ramp.plan.points[3].y-ramp.plan.points[0].y));
    const auto section=ts::Sample(ramp.plan,*transverse,5,[](float,float,float* h){*h=34.0f;return true;});const auto rp=ts::Evaluate(ramp.plan,section,10);
    ck(rp.points.front().target.has_value()&&rp.points.front().control.has_value());ck(*rp.points.front().target<*rp.points.front().control);
    // Transaction is a normal shared geometry history entry, not a second plan.
    site_edit_history::History hist;hist.Sync(site_edit_history::Context{1,2,3});hist.Record(site_edit_history::Capture(ramp.plan,0,1),site_edit_history::Capture(edited,0,1));ck(hist.CanUndo());auto entry=*hist.Peek(false);ck(site_edit_history::RestoreGeometry(entry,&edited));ck(cs::Matches(edited)&&cs::Requested(edited)==grades);ck(edited.points[1].y==ramp.plan.points[1].y);
    ck(ts::AdjustPoint(p,2,57,&edited)==cs::Status::Ok&&edited.points[2].y==57&&edited.points[0].y==40);const auto before=edited;
    ck(ts::AdjustPoint(ramp.plan,2,57,&edited)==cs::Status::NonPlanar);ck(edited.points[2].y==before.points[2].y);
    ck(ts::Adjust(p,*longitudinal,{0,0,1,2},&edited)==cs::Status::Invalid);ck(ts::Adjust(p,*longitudinal,{0,300,0,std::numeric_limits<double>::infinity()},&edited)==cs::Status::Invalid);
    // Custom section crosses a concave Site twice. No invented target in the gap or beyond footprint.
    Plan c=Rect();c.pointCount=8;c.points={Point{0,40,0},Point{100,40,0},Point{100,40,100},Point{70,40,100},Point{70,40,30},Point{30,40,30},Point{30,40,100},Point{0,40,100}};c.RefreshBounds();ck(ValidFootprint(c));
    const ts::Line line{{-20,50},{120,50}};const auto gaps=ts::Intervals(c,line);ck(gaps.size()==5);for(size_t i=0;i<gaps.size();++i)ck(gaps[i].inside==(i%2==1));
    const auto csurvey=ts::Sample(c,line,9,[](float x,float,float* h){*h=20.0f;return x<45||x>55;});const auto cp=ts::Evaluate(c,csurvey,10);bool foundGap=false,foundMissing=false;
    for(size_t i=0;i<cp.points.size();++i){const auto& v=cp.points[i];auto q=ts::At(line,csurvey.points[i].t);if(q.x>31&&q.x<69){ck(!v.target);foundGap=true;}if(!v.ground)foundMissing=true;if(i&&q.x>31&&q.x<69)ck(!cp.plannedSegments[i-1]);}
    ck(foundGap&&foundMissing);ck(!cp.points.front().target&&!cp.points.back().target);
    auto allOutside=ts::Sample(c,{{-40,-20},{-10,-20}},5,[](float,float,float* h){*h=-500.0f;return true;});const auto out=ts::Evaluate(c,allOutside,10);for(auto v:out.points)ck(v.ground&&*v.ground==-500&&!v.target);
    for(double lo:{-900.0,-0.00001,0.0,12.0,1000.0})for(double span:{0.0,0.001,1.0,42.0,1300.0}){auto a=ts::Scale(lo,lo+span);ck(a.lo<=lo&&a.hi>=lo+span&&a.step>0&&std::isfinite(a.step));}
    // Rotation and off-origin coordinates do not affect horizontal length.
    auto rot=p;for(unsigned i=0;i<4;++i){const float x=p.points[i].x,z=p.points[i].z;rot.points[i].x=1000+.6f*x-.8f*z;rot.points[i].z=-4000+.8f*x+.6f*z;}rot.RefreshBounds();const auto rl=ts::AxisLine(rot,ts::Mode::Longitudinal,.5);ck(rl&&Near(ts::Length(*rl),300,.001));
    const auto longSurvey=ts::Sample(p,{{-10000,125},{10000,125}},.01,[](float,float,float* h){*h=0.0f;return true;});ck(longSurvey.points.size()<=ts::MaxRegularSegments+20);ck(Near(longSurvey.points.back().t,1));
    TerrainGrid grid{};grid.originX=0;grid.originZ=0;grid.stepX=10;grid.stepZ=10;grid.width=31;grid.depth=26;
    unsigned nativeReads=0;const auto gr=ts::SampleGrid(p,{{-15,125},{315,125}},grid,[&](float x,float z,float* h){ck(x>=0&&x<=300&&z>=0&&z<=250);++nativeReads;*h=x==150.0f?-700.0f:34.0f;return true;});
    ck(nativeReads<gr.points.size());const auto gp=ts::Evaluate(p,gr,10);ck(ts::HeightAxis(gp).lo<=-700);ck(!gp.points.front().ground&&!gp.points.back().ground);ck(nativeReads>0);
    ts::Session session;auto key=ts::Key(1,2,3,p,*longitudinal);auto request=session.Request(key);ck(request.has_value()&&session.Pending());ck(!session.Request(key));
    ck(session.Accept(*request,std::make_shared<const ts::Survey>(s)));ck(session.Data()&&!session.Pending());
    auto heightOnly=p;heightOnly.points[0].y=75.0f;ck(!session.Request(ts::Key(1,2,3,heightOnly,*longitudinal)));ck(session.Data()!=nullptr);
    auto refreshed=session.Request(key,true);ck(refreshed&&session.Pending()&&!session.Data());ck(!session.Accept(*request,std::make_shared<const ts::Survey>(s)));ck(session.Accept(*refreshed,nullptr));ck(!session.Pending()&&!session.Request(key));
    auto moved=p;moved.points[0].x+=10.0f;auto newRequest=session.Request(ts::Key(1,2,3,moved,*longitudinal));ck(newRequest.has_value());session.Close();ck(!session.Accept(*newRequest,std::make_shared<const ts::Survey>(s)));
    auto reopened=session.Request(key);ck(reopened&&reopened->id!=request->id);ck(!session.Accept(*newRequest,nullptr));auto worldChanged=session.Request(ts::Key(2,2,3,p,*longitudinal));ck(worldChanged&&worldChanged->id!=reopened->id);ck(!session.Accept(*reopened,nullptr));ck(session.Accept(*worldChanged,std::make_shared<const ts::Survey>(s)));
    // Fix1: retain the last complete diagram while a different survey is pending.
    ts::Session live;auto reqA=live.Request(key);ck(reqA.has_value());
    const auto savedSurvey=std::make_shared<const ts::Survey>(s);ck(live.Accept(*reqA,savedSurvey));ck(live.Matches(key));
    auto keyB=key;keyB.line=ts::Line{{0,100},{300,100}};auto reqB=live.Request(keyB,false,true);
    ck(reqB&&live.Pending()&&live.Data()==savedSurvey);ck(!live.Matches(keyB)&&!live.Matches(key));ck(live.SameFootprint(keyB));
    ck(!live.Accept(*reqA,savedSurvey));ck(live.Accept(*reqB,nullptr));ck(live.Data()==savedSurvey&&!live.Pending()&&!live.Matches(keyB));
    ck(!live.Request(keyB,false,true));auto retry=live.Request(keyB,true,true);ck(retry&&live.Data()==savedSurvey);
    auto surveyB=std::make_shared<const ts::Survey>(ts::Sample(p,keyB.line,5,[](float,float,float* h){*h=20.0f;return true;}));
    ck(live.Accept(*retry,surveyB)&&live.Matches(keyB)&&live.Data()==surveyB);
    auto refreshB=live.Request(keyB,true,true);ck(refreshB&&live.Data()==surveyB&&!live.Matches(keyB));ck(live.Accept(*refreshB,nullptr)&&!live.Matches(keyB));
    auto movedKey=keyB;movedKey.points[0].x+=10.0f;ck(!live.SameFootprint(movedKey));
    live.Close();ck(!live.Data()&&!live.Matches(keyB)&&!live.Pending());
    std::cout<<"Terrain section foundation: "<<checks<<" checks PASS\n";
}
