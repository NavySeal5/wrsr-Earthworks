// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/blueprints.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
namespace fs=std::filesystem;
namespace bp=ew::blueprints;
unsigned checks=0;
void Check(bool ok){++checks;if(!ok){std::cerr<<"Migration check failed: "<<checks<<'\n';std::exit(1);}}
struct Temp{fs::path p;~Temp(){std::error_code ec;fs::remove_all(p,ec);}};
void Put(const fs::path& p,const std::string& value){fs::create_directories(p.parent_path());std::ofstream f(p,std::ios::binary);f.write(value.data(),static_cast<std::streamsize>(value.size()));f.close();Check(bool(f));}
std::string Get(const fs::path& p){std::ifstream f(p,std::ios::binary);Check(bool(f));return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){
    Check(argc==2);const auto fixture=Get(fs::u8path(argv[1]));
    Temp temp{fs::temp_directory_path()/("ew-migration-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    const auto game=temp.p/"game"/"plugins", workshop=temp.p/"workshop"/"plugins", data=temp.p/"AppData"/"Local"/"EarthworksPlanning";
    const auto old=game/"Earthworks Planning - Blueprints", other=workshop/"Earthworks Planning - Blueprints", root=bp::LibraryRoot(data);
    Check(root==data/"Blueprints");
    const auto name=fs::u8path(u8"Straßendamm Участок.ewblueprint");
    Put(old/"Sites"/name,fixture);
    Put(other/"Sites"/name,fixture); // same content is not duplicated
    Put(old/"Projects"/"Projekt.ewblueprint",fixture+"\n");
    Put(old/"Sites"/"raw.ewblueprint",std::string("bad\0raw",7)); // preserve even invalid templates
    Put(old/"Sites"/"notes.txt","ignore");
    Put(root/"Sites"/name,fixture+"\n"); // existing distinct file retained
    Put(root/"Sites"/"same.ewblueprint",fixture);
    Put(other/"Sites"/"same.ewblueprint",fixture);
    std::string e;Check(bp::PrepareLibrary(data,{game,workshop,game},e)&&e.empty());
    const auto renamed=root/"Sites"/fs::u8path(u8"Straßendamm Участок (2).ewblueprint");
    Check(Get(root/"Sites"/name)==fixture+"\n");Check(Get(renamed)==fixture);
    Check(!fs::exists(root/"Sites"/fs::u8path(u8"Straßendamm Участок (3).ewblueprint")));
    Check(Get(root/"Projects"/"Projekt.ewblueprint")==fixture+"\n");
    Check(Get(root/"Sites"/"raw.ewblueprint")==std::string("bad\0raw",7));
    Check(!fs::exists(root/"Sites"/"notes.txt"));Check(!fs::exists(root/"Sites"/"same (2).ewblueprint"));
    Check(Get(old/"Sites"/name)==fixture&&Get(other/"Sites"/name)==fixture);
    Check(fs::is_directory(root/".migration-v1-complete"));
    auto entries=bp::List(data,e);Check(e.empty()&&entries.size()==5);
    bp::Blueprint b;Check(bp::Load(renamed,b,e));
    fs::remove(renamed);Check(bp::PrepareLibrary(data,{game,workshop},e)&&!fs::exists(renamed));
    fs::path saved;Check(bp::SaveNew(data,b,saved,e)&&saved.parent_path()==root/"Sites");
    const auto empty=temp.p/"empty";Check(bp::PrepareLibrary(empty,{temp.p/"missing"},e));
    Check(fs::is_directory(bp::LibraryRoot(empty)/"Sites")&&fs::is_directory(bp::LibraryRoot(empty)/"Projects"));
    Check(!bp::PrepareLibrary({}, {},e));Check(!bp::PrepareLibrary("relative",{},e));
    const auto broken=temp.p/"broken", retry=temp.p/"retry";
    Put(broken/"Earthworks Planning - Blueprints"/"Sites","not directory");
    Check(!bp::PrepareLibrary(retry,{game,broken},e));
    Check(!fs::exists(bp::LibraryRoot(retry)/".migration-v1-complete"));
    fs::remove(broken/"Earthworks Planning - Blueprints"/"Sites");
    Check(bp::PrepareLibrary(retry,{game,broken},e));
    Check(!fs::exists(bp::LibraryRoot(retry)/"Sites"/fs::u8path(u8"Straßendamm Участок (2).ewblueprint")));
    Check(Get(bp::LibraryRoot(retry)/"Sites"/name)==fixture);
    std::cout<<"Blueprint migration: "<<checks<<" checks PASS\n";
}
