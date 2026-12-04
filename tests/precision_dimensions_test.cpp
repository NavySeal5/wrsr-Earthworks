// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/precision_dimensions.h"
#include "../src/core/custom_ramp.h"
#include "../src/core/site_edit_history.h"
#include <cassert>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <limits>
using namespace ew;
using namespace ew::precision_dimensions;
static unsigned count=0;
static void Check(bool v){++count;if(!v){std::cerr<<"Failed check "<<count<<'\n';std::abort();}}
static bool Near(double a,double b,double tolerance=0.003){return std::abs(a-b)<=tolerance;}
static Plan Make(std::initializer_list<Point> points){
    Plan p;p.complete=p.first=true;p.pointCount=static_cast<uint8_t>(points.size());
    std::copy(points.begin(),points.end(),p.points.begin());p.RefreshBounds();return p;
}
static void Heights(const Plan& a,const Plan& b){for(unsigned i=0;i<a.pointCount;++i)Check(a.points[i].y==b.points[i].y);}
static void Rigid(const Plan& a,const Plan& b){
    Heights(a,b);for(unsigned i=0;i<a.pointCount;++i)for(unsigned j=i+1;j<a.pointCount;++j)
        Check(Near(Length(Difference(a.points[i],a.points[j])),Length(Difference(b.points[i],b.points[j]))));
    Check(Near(a.FootprintArea(),b.FootprintArea(),0.3));
}
int main(){
    Check(WheelDegrees(120)==5.0&&WheelDegrees(-120)==-5.0);
    Check(WheelDegrees(240)==10.0&&WheelDegrees(-360)==-15.0);
    Check(WheelDegrees(60)==2.5&&WheelDegrees(-30)==-1.25&&WheelDegrees(0)==0);
    WheelRevisionChain chain{};Check(!chain.Matches(1,2,3,CenterPivot,7,7));
    chain.Record(1,2,3,CenterPivot,7,8);
    Check(chain.Matches(1,2,3,CenterPivot,8,7));Check(chain.Matches(1,2,3,CenterPivot,8,8));
    chain.Record(1,2,3,CenterPivot,8,9);
    Check(chain.Matches(1,2,3,CenterPivot,9,7)&&chain.Matches(1,2,3,CenterPivot,9,8));
    Check(!chain.Matches(2,2,3,CenterPivot,9,8));Check(!chain.Matches(1,4,3,CenterPivot,9,8));
    Check(!chain.Matches(1,2,4,CenterPivot,9,8));Check(!chain.Matches(1,2,3,0,9,8));
    Check(!chain.Matches(1,2,3,CenterPivot,10,8));Check(!chain.Matches(1,2,3,CenterPivot,9,6));
    Check(!chain.Matches(1,2,3,CenterPivot,9,10));
    chain.Record(1,2,3,0,9,10);Check(!chain.Matches(1,2,3,0,10,8));Check(chain.Matches(1,2,3,0,10,9));
    chain={};Check(!chain.Matches(1,2,3,0,10,9));
    const auto p=Make({{-7580,20,-2400},{-7480,23,-2400},{-7480,25,-2340},{-7580,22,-2340}});
    for(unsigned pivot:{0u,CenterPivot}){
        auto one=Rotate(p,pivot,WheelDegrees(120));Check(one.valid);Rigid(p,one.plan);
        auto two=Rotate(one.plan,pivot,WheelDegrees(240));Check(two.valid);Rigid(p,two.plan);
        Check(Near(MeasureRectangle(two.plan).degrees,15.0));
        auto back=Rotate(two.plan,pivot,WheelDegrees(-360));Check(back.valid);
        for(unsigned i=0;i<p.pointCount;++i)Check(Near(back.plan.points[i].x,p.points[i].x)&&Near(back.plan.points[i].z,p.points[i].z));
    }
    auto m=MeasureRectangle(p);Check(m.valid&&m.rectangular);Check(Near(m.length,100)&&Near(m.width,60));Check(Near(m.area,6000)&&Near(m.perimeter,320));Check(m.degrees==0);
    for(unsigned anchor=0;anchor<4;++anchor)for(double angle:{0.,35.,90.,180.,270.,359.,-35.,720.}){
        auto r=Rectangle(p,anchor,300,40,angle);Check(r.valid);auto q=MeasureRectangle(r.plan);
        Check(q.valid&&q.rectangular);Check(Near(q.length,300)&&Near(q.width,40));Check(Near(q.area,12000,0.3));
        Check(Near(q.perimeter,680));Check(std::abs(std::remainder(q.degrees-NormalizeDegrees(angle),360.0))<0.003);
        Check(r.plan.points[anchor].x==p.points[anchor].x&&r.plan.points[anchor].z==p.points[anchor].z);Heights(p,r.plan);
    }
    auto clockwise=Make({{0,10,0},{100,11,0},{100,12,-60},{0,13,-60}});
    auto r=Rectangle(clockwise,2,150,30,0);Check(r.valid);Check(r.plan.points[2].z==clockwise.points[2].z);Check(r.plan.points[3].z<r.plan.points[0].z);Heights(clockwise,r.plan);
    auto skew=Make({{0,20,0},{100,20,0},{95,20,60},{0,20,50}});
    Check(!MeasureRectangle(skew).rectangular);Check(Rectangle(skew,0,300,40,0).valid);
    const auto concave=Make({{0,0,0},{100,3,0},{100,3,100},{50,2,50},{0,0,100}});
    const auto triangle=Make({{0,0,0},{100,3,0},{0,0,80}});
    for(const auto& shape:{p,clockwise,skew,concave,triangle}){
        for(unsigned pivot:{0u,1u,CenterPivot})for(double angle:{0.,90.,-90.,33.5,180.,360.}){
            auto rot=Rotate(shape,pivot,angle);Check(rot.valid);Rigid(shape,rot.plan);
            if(pivot!=CenterPivot){Check(rot.plan.points[pivot].x==shape.points[pivot].x&&rot.plan.points[pivot].z==shape.points[pivot].z);}
            else {auto a=SiteCentroid(shape),b=SiteCentroid(rot.plan);Check(Near(a.x,b.x)&&Near(a.z,b.z));}
            auto back=Rotate(rot.plan,pivot,-angle);Check(back.valid);
            for(unsigned i=0;i<shape.pointCount;++i)Check(Near(back.plan.points[i].x,shape.points[i].x)&&Near(back.plan.points[i].z,shape.points[i].z));
        }
    }
    Plan many;many.complete=many.first=true;many.pointCount=static_cast<uint8_t>(MaxSitePoints);
    for(unsigned i=0;i<many.pointCount;++i){const double a=2*Pi*i/many.pointCount;many.points[i]={static_cast<float>(100*std::cos(a)),static_cast<float>(i),static_cast<float>(100*std::sin(a))};}
    many.RefreshBounds();auto manyRot=Rotate(many,CenterPivot,77.25);Check(manyRot.valid);Rigid(many,manyRot.plan);
    auto resized=Rectangle(p,0,300,60,0);Check(resized.valid);
    Check(Near(100*(resized.plan.points[1].y-resized.plan.points[0].y)/Length(Difference(resized.plan.points[1],resized.plan.points[0])),1));
    Check(!Rectangle(triangle,0,300,40,0).valid);Check(!Rectangle(p,4,300,40,0).valid);
    Check(!Rectangle(p,0,4.99,40,0).valid);Check(!Rectangle(p,0,300,0,0).valid);
    Check(!Rectangle(p,0,300,40,std::numeric_limits<double>::quiet_NaN()).valid);
    Check(!Rotate(p,4,90).valid);Check(!Rotate(p,0,std::numeric_limits<double>::infinity()).valid);
    auto unfinished=p;unfinished.complete=false;Check(!Rotate(unfinished,0,90).valid);
    TerrainGrid grid{-10000,-10000,9.765625f,9.765625f,800,2048,2048};
    Check(WithinTerrain(p,grid));Check(WithinTerrain(Rectangle(p,0,300,40,35).plan,grid));
    auto outside=Rectangle(p,0,30000,40,0);Check(outside.valid&&!WithinTerrain(outside.plan,grid));
    auto invalidGrid=grid;invalidGrid.width=0;Check(!WithinTerrain(p,invalidGrid));
    Check(!Rectangle(p,0,1e100,40,0).valid);
    double angle=0;Check(DragAngle({0,0,0},{10,0,0},{0,0,10},&angle)&&Near(angle,90));
    Check(DragAngle({0,0,0},{10,0,0},{0,0,-10},&angle)&&Near(angle,-90));
    Check(!DragAngle({0,0,0},{0,0,0},{0,0,10},&angle));Check(!DragAngle({0,0,0},{10,0,0},{0,0,0},&angle));
    Check(!DragAngle({0,0,0},{10,0,0},{0,0,10},nullptr));
    // Custom slope model: old samples/profile are not silently reused after transform.
    auto custom=Make({{0,4,0},{100,4,0},{100,4,100},{0,4,100}});
    custom.ground.fill(0);custom_slopes::Grades grades{};grades[0]=0.1;
    // Existing custom grade contract is a positive ratio.
    Check(custom_slopes::Attach(custom,grades)==custom_slopes::Status::Ok);
    auto transformed=Rotate(custom,CenterPivot,90);Check(transformed.valid&&!transformed.plan.customSlopes);
    Check(custom.customSlopes!=nullptr&&custom_slopes::Requested(custom)==grades);
    Check(custom_slopes::Attach(transformed.plan,grades)==custom_slopes::Status::Ok);
    Check(custom_slopes::Matches(transformed.plan));
    auto tilted=p;tilted.ground.fill(10.0f);
    custom_slopes::Grades tiltedGrades{};tiltedGrades[0]=0.5;tiltedGrades[2]=0.6;
    Check(custom_slopes::Attach(tilted,tiltedGrades)==custom_slopes::Status::Ok);
    auto tiltedRot=Rotate(tilted,CenterPivot,35);Check(tiltedRot.valid);tiltedRot.plan.ground.fill(10.0f);
    Check(custom_slopes::Attach(tiltedRot.plan,tiltedGrades)==custom_slopes::Status::Ok);Check(custom_slopes::Matches(tiltedRot.plan));Rigid(tilted,tiltedRot.plan);
    auto tiltedSize=Rectangle(tilted,1,300,80,30);Check(tiltedSize.valid);tiltedSize.plan.ground.fill(10.0f);
    Check(custom_slopes::Attach(tiltedSize.plan,tiltedGrades)==custom_slopes::Status::Ok);Check(custom_slopes::Matches(tiltedSize.plan));Heights(tilted,tiltedSize.plan);
    // An incompatible destination profile must fail; the source remains intact.
    auto incompatible=Rotate(tilted,CenterPivot,90);Check(incompatible.valid);incompatible.plan.ground.fill(1000.0f);
    Check(custom_slopes::Attach(incompatible.plan,tiltedGrades)!=custom_slopes::Status::Ok);
    Check(custom_slopes::Matches(tilted)&&custom_slopes::Requested(tilted)==tiltedGrades);
    site_edit_history::History history;history.Sync(site_edit_history::Context{1,1,0});
    auto before=site_edit_history::Capture(custom,0,1),after=site_edit_history::Capture(transformed.plan,0,1);
    history.Record(before,after);Check(history.CanUndo());auto restored=transformed.plan;
    Check(site_edit_history::RestoreGeometry(*history.Peek(false),&restored));Check(site_edit_history::Same(before,site_edit_history::Capture(restored,0,1)));
    Check(history.Accept(false,after)&&history.CanRedo());Check(site_edit_history::RestoreGeometry(*history.Peek(true),&restored));Check(site_edit_history::Same(after,site_edit_history::Capture(restored,0,1)));
    std::cout<<"Precision dimensions: "<<count<<" checks PASS\n";
}
