// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/blueprints.h"
#include "../src/core/precision_dimensions.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <cstdlib>
using namespace ew;
namespace bp=ew::blueprints;
namespace cs=ew::custom_slopes;
namespace fs=std::filesystem;
unsigned count=0;
void Check(bool ok){++count;if(!ok){std::cerr<<"Failed check "<<count<<'\n';std::abort();}}
bool Near(double a,double b,double tol=0.002){return std::abs(a-b)<=tol;}
Plan Rect(float x,float z,float y,bool tilt=false){Plan p{};p.complete=p.first=true;p.pointCount=4;p.points[0]={x,y,z};p.points[1]={x+300,y+(tilt?3.f:0.f),z};p.points[2]={x+300,y+(tilt?4.f:0.f),z+250};p.points[3]={x,y+(tilt?1.f:0.f),z+250};p.ground.fill(y-6);p.RefreshBounds();return p;}
std::string Bytes(const fs::path& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
struct Temp{fs::path p;~Temp(){std::error_code e;fs::remove_all(p,e);}};
int main(){
    DurableState source{};source.selectedProjectId=8;SavedProject project{};project.id=8;project.name="Original";project.facilityIds={71};source.projects.push_back(project);
    SavedEarthwork site{};site.id=20;site.projectId=8;site.name="Damm – Böschung";site.plan=Rect(-7500,-2400,40);site.plan.safeAngles=SafeAnglesMode::Vanilla;cs::Grades grades{};grades[0]=0.1;Check(cs::Attach(site.plan,grades)==cs::Status::Ok);
    site.status=ProjectStatus::Running;site.progress=.4f;site.executionCursor=17;site.totalWorkM3=123;site.workRemainderM3=5;site.allocatedWorkers=8;site.allocatedMachines=2;site.allocatedRateUnits=13;site.needsReview=true;source.earthworks.push_back(site);
    auto second=site;second.id=22;second.name="Rampe";second.plan=Rect(-6900,-2100,45,true);second.status=ProjectStatus::Completed;second.progress=1;source.earthworks.push_back(second);
    bp::Blueprint s{},p{},decoded{};std::string err,encoded;
    Check(bp::CaptureSite(site.plan,site.name,"Damm – Vorlage",s,err));Check(s.sites.size()==1&&s.sites[0].grades==grades&&s.sites[0].safeAngles==SafeAnglesMode::Vanilla);
    Check(bp::CaptureProject(source,8,"Bahnhof – Gesamt",p,err));Check(p.sites.size()==2&&p.kind==bp::Kind::Project&&p.sites[1].points[0].x==600&&p.sites[1].points[0].y==5&&p.sites[1].points[0].z==300);
    Check(p.referenceHeightOffset&&*p.referenceHeightOffset==6&&s.referenceHeightOffset==p.referenceHeightOffset);
    p.description="Umlaute: äöü ß. \"Zitat\"\nNeue Zeile, Herz ♥";
    Check(bp::Encode(p,encoded,err));Check(encoded.find("executionCursor")==std::string::npos&&encoded.find("facilityIds")==std::string::npos&&encoded.find("ground")==std::string::npos);
    Check(bp::Decode(encoded,decoded,err)&&decoded.description==p.description&&decoded.name==p.name&&decoded.referenceHeightOffset==p.referenceHeightOffset);std::string roundtrip;Check(bp::Encode(decoded,roundtrip,err)&&roundtrip==encoded);
    std::vector<Plan> plans;Check(bp::Geometry(decoded,{p.reference.x,p.reference.z,0,0,false},plans,err));
    for(size_t i=0;i<plans.size();++i){Check(!plans[i].customSlopes);for(unsigned j=0;j<plans[i].pointCount;++j){const auto& a=plans[i].points[j];const auto& b=source.earthworks[i].plan.points[j];Check(a.x==b.x&&a.y==b.y&&a.z==b.z);}}
    for(double angle:{0.,45.,90.,180.,270.,-45.,360.})for(bool relative:{false,true}){
        Check(bp::Geometry(p,{1000,2000,angle,64,relative},plans,err));
        Check(plans[0].points[0].x==1000&&plans[0].points[0].z==2000&&plans[0].points[0].y==(relative?64:40));
        Check(plans[1].points[0].y-plans[0].points[0].y==5);
        Check(Near(std::hypot(double(plans[1].points[0].x)-plans[0].points[0].x,double(plans[1].points[0].z)-plans[0].points[0].z),std::hypot(600.,300.)));
        for(size_t i=0;i<plans.size();++i){auto m=precision_dimensions::MeasureRectangle(plans[i]);Check(m.rectangular&&Near(m.length,300)&&Near(m.width,250));
            for(unsigned j=0;j<plans[i].pointCount;++j)Check(Near(plans[i].points[j].y-plans[0].points[0].y,p.sites[i].points[j].y));}
    }
    auto sample=[](Plan& plan){plan.ground.fill(58);return true;};auto accept=[](const Plan&,std::string&){return true;};
    auto copy=source;auto result=bp::Instantiate(copy,p,{1000,2000,90,64,true},0,"Kopie",sample,accept);
    Check(result.ok&&result.projectId==9&&result.siteIds==std::vector<uint64_t>({23,24}));Check(copy.projects.back().facilityIds.empty()&&copy.projects.back().facilityAnchors.empty());
    for(size_t i=2;i<copy.earthworks.size();++i){const auto& v=copy.earthworks[i];Check(v.status==ProjectStatus::Queued&&v.progress==0&&v.executionCursor==0&&v.totalWorkM3==0&&v.workRemainderM3==0&&v.allocatedWorkers==0&&v.allocatedMachines==0&&v.allocatedRateUnits==0&&!v.needsReview);Check(v.plan.ground[0]==58);}
    Check(copy.earthworks[2].plan.customSlopes&&cs::Matches(copy.earthworks[2].plan)&&cs::Requested(copy.earthworks[2].plan)==grades);Check(copy.earthworks[0].progress==.4f&&copy.earthworks[0].plan.ground[0]==34);
    std::vector<uint8_t> save;Check(EncodeState(copy,&save));DurableState restored;Check(DecodeState(save.data(),save.size(),&restored));Check(restored.earthworks[2].plan.customSlopes&&cs::Matches(restored.earthworks[2].plan));
    auto single=bp::Instantiate(copy,s,{0,0,0,64,true},9,"Damm 2",sample,accept);Check(single.ok&&single.siteIds[0]==25&&copy.earthworks.back().projectId==9);
    auto old=copy.earthworks.size();auto oldp=copy.projects.size();unsigned calls=0;
    Check(!bp::Instantiate(copy,p,{1000,2000,0,64,true},0,"Nicht fertig",[&](Plan& a){++calls;return calls==1&&sample(a);},accept).ok);Check(calls==2&&copy.earthworks.size()==old&&copy.projects.size()==oldp);
    Check(!bp::Instantiate(copy,p,{1000,2000,0,64,true},0,"Nicht fertig",sample,[](const Plan&,std::string& e){e="Existing placement rule";return false;}).ok&&copy.earthworks.size()==old);
    Check(!bp::Instantiate(copy,s,{0,0,0,64,true},9,"Damm 2",sample,accept).ok);Check(!bp::Instantiate(copy,s,{0,0,0,64,true},99,"Other",sample,accept).ok);
    Check(!bp::Instantiate(copy,s,{0,0,0,64,true},9,"Slope failure",[](Plan& a){a.ground.fill(-10000);return true;},accept).ok&&copy.earthworks.size()==old);
    // Reject malformed or wrong-version files without replacing the prior value.
    for(std::string bad:std::vector<std::string>{"", "{}", "null", "{\"format\":\"earthworks-blueprint\"}",encoded+"x",encoded.substr(0,encoded.size()/2)})Check(!bp::Decode(bad,decoded,err)&&decoded.name==p.name);
    auto wrong=encoded;wrong.replace(wrong.find("\"version\": 1"),12,"\"version\": 2");Check(!bp::Decode(wrong,decoded,err));
    auto invalid=p;invalid.sites[0].grades[8]=.1;Check(!bp::Validate(invalid,err));invalid=p;invalid.sites[0].points[1]=invalid.sites[0].points[0];Check(!bp::Validate(invalid,err));
    invalid=p;invalid.sites[0].points[1].x=std::numeric_limits<double>::quiet_NaN();Check(!bp::Validate(invalid,err));
    // Typical manually exchanged JSON: BOM, arbitrary member order, escaped Unicode.
    std::string reordered=R"({"sites":[{"sideGrades":[0,0,0],"points":[[0,0,0],[10,0,0],[0,0,10]],"safeAngles":0,"name":"\u00dcber"}],"reference":[0,0,0],"description":"\ud83d\ude00","name":"\u00c4","kind":"site","version":1,"format":"earthworks-blueprint"})";
    Check(bp::Decode("\xef\xbb\xbf"+reordered,decoded,err)&&decoded.name=="Ä"&&decoded.sites[0].name=="Über"&&decoded.description=="😀"&&!decoded.referenceHeightOffset);
    // Existing freeform geometry (concave shape) survives without rectangular conversion.
    Plan concave{};concave.first=concave.complete=true;concave.pointCount=5;
    concave.points[0]={100,20,100};concave.points[1]={200,22,100};concave.points[2]={200,23,200};concave.points[3]={150,21,150};concave.points[4]={100,21,200};concave.RefreshBounds();
    bp::Blueprint freeform;Check(bp::CaptureSite(concave,"Freeform","Freeform copy",freeform,err));Check(bp::Geometry(freeform,{500,500,35,30,true},plans,err)&&plans[0].pointCount==5&&Near(plans[0].FootprintArea(),concave.FootprintArea(),0.05));
    Plan many{};many.first=many.complete=true;many.pointCount=static_cast<uint8_t>(MaxSitePoints);
    for(unsigned i=0;i<many.pointCount;++i){const double a=6.283185307179586*static_cast<double>(i)/many.pointCount;many.points[i]={static_cast<float>(100*std::cos(a)),static_cast<float>(i),static_cast<float>(100*std::sin(a))};}many.RefreshBounds();
    Check(bp::CaptureSite(many,"Polygon","Polygon copy",freeform,err));Check(bp::Geometry(freeform,{-500,1500,70,30,true},plans,err)&&plans[0].pointCount==MaxSitePoints);
    auto full=source;full.projects.resize(MaxSavedProjects);Check(!bp::Instantiate(full,p,{1000,2000,0,64,true},0,"Limit",sample,accept).ok);
    full=source;full.earthworks.resize(MaxSavedEarthworks);Check(!bp::Instantiate(full,p,{1000,2000,0,64,true},0,"Limit",sample,accept).ok);
    // File exchange, duplicate filename preservation, path sanitization.
    Temp root{fs::temp_directory_path()/("ew-bp-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    fs::create_directory(root.p);const auto plugins=root.p/"plugins";fs::path first,next,prj;
    Check(bp::List(plugins,err).empty()&&err.empty()&&!fs::exists(plugins));
    Check(bp::SaveNew(plugins,s,first,err));Check(fs::is_directory(bp::LibraryRoot(plugins)/"Projects"));Check(first.parent_path()==bp::LibraryRoot(plugins)/"Sites"&&first.extension()==".ewblueprint");const auto original=Bytes(first);
    Check(bp::SaveNew(plugins,s,next,err)&&next!=first&&Bytes(first)==original&&Bytes(next)==original);
    Check(bp::SaveNew(plugins,p,prj,err)&&prj.parent_path()==bp::LibraryRoot(plugins)/"Projects");Check(bp::Load(prj,decoded,err)&&decoded.name==p.name);
    Check(bp::List(plugins,err).size()==3&&err.empty());
    auto badname=s;badname.name="../CON: Test";fs::path sanitized;Check(bp::SaveNew(plugins,badname,sanitized,err)&&sanitized.parent_path()==first.parent_path());
    auto reserved=s;reserved.name="CON.txt";Check(bp::SaveNew(plugins,reserved,sanitized,err)&&sanitized.filename().u8string().find("Blueprint - ")==0);
    {std::ofstream f(first.parent_path()/"broken.ewblueprint");f<<"broken";}
    const auto list=bp::List(plugins,err);Check(list.size()==6);unsigned failures=0;for(const auto& item:list){failures+=!item.error.empty();Check(item.path.extension()==".ewblueprint");}Check(failures==1);
    for(const auto& item:fs::directory_iterator(first.parent_path()))Check(!item.is_directory());
    Check(copy.nextSiteNumber==source.nextSiteNumber+3);
    const auto absolute=bp::AtReference(p,{0,0,45,64,false},{123,58,456});Check(absolute.x==123&&absolute.z==456&&absolute.rotationDegrees==45&&!absolute.relative&&absolute.targetHeight==64);
    const auto relative=bp::AtReference(p,{0,0,45,0,true},{123,58,456});Check(relative.targetHeight==64&&relative.relative&&relative.x==123&&relative.z==456);
    auto noOffset=p;noOffset.referenceHeightOffset.reset();Check(bp::AtReference(noOffset,{0,0,0,0,true},{123,58,456}).targetHeight==58);
    const auto exchange=root.p/"exchange";fs::create_directory(exchange);fs::path exported,exported2,imported,renamed;
    Check(bp::ExportFile(prj,exchange,exported,err)&&exported.parent_path()==exchange&&Bytes(exported)==Bytes(prj));
    Check(bp::ExportFile(prj,exchange,exported2,err)&&exported2!=exported&&Bytes(exported)==Bytes(exported2));
    Check(bp::ImportFile(plugins,exported,imported,err)&&imported!=prj&&imported.parent_path()==prj.parent_path()&&Bytes(imported)==Bytes(prj));
    Check(bp::RenameFile(plugins,imported,"Umbenannt – Projekt",renamed,err)&&!fs::exists(imported)&&fs::exists(renamed)&&fs::exists(prj));
    Check(bp::Load(renamed,decoded,err)&&decoded.name=="Umbenannt – Projekt"&&decoded.sites.size()==2&&decoded.sites[1].points[0].x==600);
    fs::path same;Check(bp::RenameFile(plugins,renamed,decoded.name,same,err)&&same==renamed);
    Check(!bp::RenameFile(plugins,renamed,"",same,err)&&fs::exists(renamed)&&same.empty());
    Check(!bp::ImportFile(plugins,first.parent_path()/"broken.ewblueprint",same,err)&&same.empty());
    Check(!bp::ExportFile(prj,exchange/"missing",same,err)&&same.empty()&&fs::exists(prj));
    Check(!bp::SaveNew({},s,same,err)&&same.empty());
    Check(Bytes(first)==original&&Bytes(next)==original);
    std::cout<<"Blueprint core: "<<count<<" checks PASS\n";
}
