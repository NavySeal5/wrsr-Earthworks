// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/blueprint_library.h"
#include "../src/core/precision_dimensions.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <future>
#include <iostream>
using namespace ew;
namespace bp=ew::blueprints;
namespace fs=std::filesystem;
unsigned checks=0;
void Check(bool ok){++checks;if(!ok){std::cerr<<"Failed check "<<checks<<'\n';std::abort();}}
struct Temp{fs::path path;~Temp(){std::error_code ec;fs::remove_all(path,ec);}};
int main(int argc,char** argv){
    Check(argc==2);const auto fixture=fs::u8path(argv[1]);
    bp::Blueprint actual;std::string error;
    Check(bp::Load(fixture,actual,error));Check(actual.name=="Site-5-test"&&actual.sites.size()==1&&actual.sites[0].points.size()==4);
    std::vector<Plan> plans;bp::Placement at{actual.reference.x,actual.reference.z,0,0,false};
    Check(bp::Geometry(actual,at,plans,error));const auto m=precision_dimensions::MeasureRectangle(plans.front());
    Check(m.valid&&m.rectangular&&std::abs(m.length-74.05615234375)<0.002&&std::abs(m.width-134.249755859375)<0.002);
    Temp temp{fs::temp_directory_path()/("ew-library-fix1-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    fs::create_directory(temp.path);const auto plugins=temp.path/"plugins",outside=temp.path/"other-drive-simulation";fs::create_directory(outside);
    bp::LibraryCache cache;Check(cache.FirstRead());
    bp::FileJob job{};job.action=bp::FileAction::ReadLibrary;
    auto result=bp::ExecuteFileJob(plugins,job);Check(result.ok&&result.entries.empty()&&!fs::exists(plugins));cache.Apply(result);
    for(int i=0;i<100;++i)Check(!cache.FirstRead());
    job.action=bp::FileAction::Save;job.value=actual;
    result=bp::ExecuteFileJob(plugins,job);Check(result.ok&&result.added.has_value());cache.Apply(result);const auto first=result.added->path;
    Check(cache.entries.size()==1&&fs::exists(first));
    result=bp::ExecuteFileJob(plugins,job);Check(result.ok&&result.added->path!=first);cache.Apply(result);Check(cache.entries.size()==2);
    fs::path external;auto foreign=actual;foreign.name="External";Check(bp::SaveNew(outside,foreign,external,error));
    // External edits do not appear in the RAM cache until an explicit Refresh.
    fs::path newlyAdded;Check(bp::SaveNew(plugins,foreign,newlyAdded,error));Check(cache.entries.size()==2&&!cache.FirstRead());
    job.action=bp::FileAction::ReadLibrary;result=bp::ExecuteFileJob(plugins,job);cache.Apply(result);
    Check(result.ok&&cache.entries.size()==3);for(const auto& e:cache.entries)Check(e.path.parent_path()==bp::LibraryRoot(plugins)/"Sites");
    job.action=bp::FileAction::Export;job.value=actual;job.destination=outside;result=bp::ExecuteFileJob(plugins,job);cache.Apply(result);Check(result.ok&&cache.entries.size()==3);
    job.action=bp::FileAction::Import;job.source=external;result=bp::ExecuteFileJob(plugins,job);cache.Apply(result);Check(result.ok&&cache.entries.size()==4);const auto imported=result.added->path;
    job.action=bp::FileAction::Rename;job.source=imported;job.value=foreign;job.value.name="Umbenannt – Straße";result=bp::ExecuteFileJob(plugins,job);cache.Apply(result);
    Check(result.ok&&result.removeSource&&cache.entries.size()==4&&!fs::exists(imported)&&fs::exists(result.added->path));
    const auto renamed=result.added->path;bp::Blueprint read;Check(bp::Load(renamed,read,error)&&read.name==job.value.name);
    job.action=bp::FileAction::Delete;job.source=renamed;result=bp::ExecuteFileJob(plugins,job);cache.Apply(result);Check(result.ok&&cache.entries.size()==3&&!fs::exists(renamed)&&fs::exists(first));
    // No directory re-scan for save/delete/rename/export; cache is explicitly updated.
    Check(!cache.FirstRead());
    auto stale=cache;bp::FileResult failed{};failed.action=bp::FileAction::ReadLibrary;failed.ok=false;cache.Apply(failed);Check(cache.entries.size()==stale.entries.size());
    // Redirected folders are not traversed; no need for Windows symlink privilege.
    std::error_code ec;const auto link=bp::LibraryRoot(plugins)/"Sites"/"external.ewblueprint";
    fs::create_symlink(external,link,ec);if(!ec){auto entries=bp::List(plugins,error);Check(std::none_of(entries.begin(),entries.end(),[&](const bp::Entry& e){return e.path==link;}));
        bp::FileJob redirect{};redirect.action=bp::FileAction::Rename;redirect.source=link;redirect.value=actual;Check(!bp::ExecuteFileJob(plugins,redirect).ok);Check(fs::exists(external)&&fs::is_symlink(link));}
    // A deliberately stalled read cannot block cache/GUI consumers. No polling of disk.
    auto mailbox=std::make_shared<bp::FileMailbox>();std::promise<void> release;auto gate=release.get_future().share();std::atomic<unsigned> calls{0};
    job.action=bp::FileAction::ReadLibrary;job.generation=77;
    bp::RunFileJob(mailbox,job,[&](const bp::FileJob& request){++calls;gate.wait();return bp::ExecuteFileJob(plugins,request);});
    Check(!mailbox->ready.load(std::memory_order_acquire));
    for(int i=0;i<100;++i){Check(!cache.FirstRead());Check(cache.entries.size()==3);}
    release.set_value();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!mailbox->ready.load(std::memory_order_acquire)&&std::chrono::steady_clock::now()<deadline)std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Check(mailbox->ready.load(std::memory_order_acquire)&&mailbox->result.ok&&mailbox->result.generation==77&&calls==1);
    cache.Apply(mailbox->result);Check(cache.entries.size()==3);
    Check(bp::FreeCopyName("Site",{"Site - Copy","site - copy (2)"})=="Site - Copy (3)");
    const auto unicode=bp::FreeCopyName("äöüäöüäöüäöüäöüäöüäöüäöü",{});Check(unicode.size()<=MaxSavedNameBytes);
    auto unicodeBlueprint=actual;unicodeBlueprint.name=unicode;Check(bp::Validate(unicodeBlueprint,error));
    // A failed destination leaves project and site counts unchanged.
    DurableState state{};SavedProject p{};p.id=1;p.name="Original";state.projects.push_back(p);
    const auto sample=[](Plan& plan){plan.ground.fill(58);return true;};const auto accept=[](const Plan&,std::string&){return true;};
    auto placement=bp::Placement{1000,1000,0,0,false};
    auto copy=bp::Instantiate(state,actual,placement,0,"Site copied",sample,accept,"New Project");
    Check(copy.ok&&state.projects.size()==2&&state.earthworks.size()==1&&state.earthworks.back().projectId==2);
    auto group=actual;group.kind=bp::Kind::Project;group.sites.push_back(group.sites[0]);group.sites[1].name="Second";for(auto& pt:group.sites[1].points)pt.x+=200;
    copy=bp::Instantiate(state,group,placement,2,"Group",sample,accept);Check(copy.ok&&state.projects.size()==2&&state.earthworks.size()==3);
    copy=bp::Instantiate(state,group,placement,2,"Group",sample,accept);Check(copy.ok&&state.projects.size()==2&&state.earthworks.size()==5&&state.earthworks[3].name!=state.earthworks[1].name);
    copy=bp::Instantiate(state,actual,placement,0,"Site copied",sample,[](const Plan&,std::string&){return false;},"Rejected Project");Check(!copy.ok&&state.projects.size()==2&&state.earthworks.size()==5);
    // R8.3D: user-facing names come from the value, never from the filesystem.
    namespace loc=ew::localization;
    for(auto lang:{loc::Language::English,loc::Language::German,loc::Language::Russian}){
        loc::SetLanguage(lang);
        const std::string suffix=lang==loc::Language::German?" - Kopie":lang==loc::Language::Russian?" - Копия":" - Copy";
        Check(bp::FreeCopyName("Lunograd",{})=="Lunograd"+suffix);
        Check(bp::FreeCopyName("Lunograd",{"Lunograd"+suffix})=="Lunograd"+suffix+" (2)");
        Check(bp::FreeCopyName("",{})==std::string(loc::Tr("name.blueprint"))+suffix);
        auto longName=actual;longName.name=bp::FreeCopyName("УчастокУчастокУчастокУчастокУчасток",{});
        Check(longName.name.size()<=MaxSavedNameBytes&&bp::Validate(longName,error));
        Check(bp::FreeCopyName("Lunograd",{},false)=="Lunograd");
        const auto folder=temp.path/loc::LanguageTag(lang);fs::create_directory(folder);
        bp::FileJob named{};named.action=bp::FileAction::Save;named.value=actual;named.value.name="Straßendamm 3 % / Участок";
        const auto saved1=bp::ExecuteFileJob(folder,named);
        Check(saved1.ok&&saved1.added&&saved1.added->path.extension()==".ewblueprint");
        Check(saved1.message=="Blueprint saved: "+named.value.name);
        auto shown=loc::TrMessage(saved1.message);Check(shown.find(named.value.name)!=std::string::npos&&shown.find(".ewblueprint")==std::string::npos);
        auto saved2=bp::ExecuteFileJob(folder,named);Check(saved2.ok&&saved2.added->path!=saved1.added->path&&saved2.message==saved1.message);
        bp::LibraryCache names;names.Apply(saved1);names.Apply(saved2);Check(names.entries.size()==2&&names.entries[0].displayOrdinal==1&&names.entries[1].displayOrdinal==2);
        bp::Blueprint preserved;Check(bp::Load(saved1.added->path,preserved,error)&&preserved.name==named.value.name);
        named.action=bp::FileAction::Export;named.destination=folder;auto exported=bp::ExecuteFileJob(folder,named);
        Check(exported.ok&&exported.message=="Exported: "+named.value.name);
        named.action=bp::FileAction::Import;named.source=saved1.added->path;auto importedLocalized=bp::ExecuteFileJob(folder,named);
        Check(importedLocalized.ok&&importedLocalized.message=="Imported: "+named.value.name);
        named.action=bp::FileAction::Rename;named.source=importedLocalized.added->path;named.value.name="CON.txt";
        auto renamed2=bp::ExecuteFileJob(folder,named);
        Check(renamed2.ok&&renamed2.message=="Renamed: CON.txt");
        Check(renamed2.added->path.filename().u8string().find(std::string(loc::Tr("name.blueprint"))+" - ")==0);
        named.action=bp::FileAction::Delete;named.source=renamed2.added->path;auto deleted=bp::ExecuteFileJob(folder,named);
        Check(deleted.ok&&deleted.message=="Blueprint deleted: CON.txt");
        loc::SetLanguage(loc::Language::German);Check(loc::TrMessage(saved1.message)=="Vorlage \""+saved1.added->value.name+"\" erfolgreich gespeichert.");
        // The serialized name remains byte-identical after the language switch.
        Check(bp::Load(saved1.added->path,preserved,error)&&preserved.name==saved1.added->value.name);
    }
    // A queued file request retains its naming language even if the UI switches
    // before the file worker runs. Existing stored and legacy names are opaque.
    loc::SetLanguage(loc::Language::German);
    bp::FileJob queued{};queued.action=bp::FileAction::Save;queued.value=actual;queued.value.name="AUX";
    loc::SetLanguage(loc::Language::Russian);
    const auto delayed=bp::ExecuteFileJob(plugins,queued);
    Check(delayed.ok&&delayed.added->path.filename().u8string().find("Vorlage - ")==0);
    Check(loc::TrMessage(delayed.message)=="Шаблон \"AUX\" успешно сохранён.");
    DurableState originalState=state;
    originalState.draftName="Site-7";
    originalState.projects.front().name="Project 1";
    originalState.earthworks.front().name="План 3 %";
    std::vector<uint8_t> originalBytes;Check(EncodeState(originalState,&originalBytes));
    for(auto lang:{loc::Language::English,loc::Language::German,loc::Language::Russian}){
        loc::SetLanguage(lang);DurableState restored{};
        Check(DecodeState(originalBytes.data(),originalBytes.size(),&restored));
        Check(restored.draftName==originalState.draftName&&restored.projects.front().name==originalState.projects.front().name&&restored.earthworks.front().name==originalState.earthworks.front().name);
        std::vector<uint8_t> again;Check(EncodeState(restored,&again)&&again==originalBytes);
    }
    loc::SetLanguage(loc::Language::English);
    std::cout<<"Blueprint library/cache: "<<checks<<" checks PASS\n";
}
