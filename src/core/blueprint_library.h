// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "blueprints.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <map>
#include <thread>
#include <exception>
#include <utility>

namespace ew::blueprints {
// Value-only jobs: no game API, GUI lock or periodic file access. One requested
// operation produces one result. UI owns the cache and applies results once.
enum class FileAction { ReadLibrary, Save, Import, Export, Rename, Delete, OpenFolder };
struct FileJob {
    FileAction action=FileAction::ReadLibrary;
    std::filesystem::path source,destination;
    Blueprint value;
    uint64_t generation=0;
    localization::Language language=localization::CurrentLanguage();
};
struct FileResult {
    FileAction action=FileAction::ReadLibrary;
    uint64_t generation=0;
    bool ok=false,removeSource=false;
    std::filesystem::path source;
    std::optional<Entry> added;
    std::vector<Entry> entries;
    std::string message;
};
inline FileResult ExecuteFileJob(const std::filesystem::path& plugins,const FileJob& job){
    namespace fs=std::filesystem;
    FileResult out{};out.action=job.action;out.generation=job.generation;out.source=job.source;
    fs::path saved;std::string error;auto value=job.value;
    if(plugins.empty()){out.message="Blueprint storage is unavailable.";return out;}
    if((job.action==FileAction::Rename||job.action==FileAction::Delete)&&
        !LibraryFileLocal(plugins,job.source)){out.message="Blueprint file or directory is redirected or unavailable.";return out;}
    switch(job.action){
    case FileAction::ReadLibrary:
        out.entries=List(plugins,error);out.ok=error.empty();out.message=out.ok?"Blueprint library loaded.":error;return out;
    case FileAction::Import:
        if(!Load(job.source,value,error)){out.message=error;return out;}
        [[fallthrough]];
    case FileAction::Save:
    case FileAction::Rename:
        if(job.action==FileAction::Rename){const auto name=value.name;if(!Load(job.source,value,error)){out.message=error;return out;}value.name=name;}
        if(!SaveNew(plugins,value,saved,error,job.language)){out.message=error;return out;}
        out.added=Entry{saved,std::move(value),{}};out.ok=true;
        if(job.action==FileAction::Rename){
            std::error_code ec;out.removeSource=fs::remove(job.source,ec)&&!ec;
            if(!out.removeSource){out.ok=false;out.message="Renamed copy saved, but old file could not be removed.";return out;}
        }
        out.message=(job.action==FileAction::Import?"Imported: ":job.action==FileAction::Rename?"Renamed: ":"Blueprint saved: ")+out.added->value.name;return out;
    case FileAction::Export:
        out.ok=ExportValue(value,job.destination,saved,error,job.language);out.message=out.ok?"Exported: "+value.name:error;return out;
    case FileAction::Delete:{
        std::error_code ec;out.ok=fs::remove(job.source,ec)&&!ec;out.removeSource=out.ok;
        out.message=out.ok?(value.name.empty()?"Blueprint file deleted.":"Blueprint deleted: "+value.name):"Could not delete Blueprint file.";return out;}
    case FileAction::OpenFolder:
        out.message="Folder opening requires the platform shell.";return out;
    }
    return out;
}
struct LibraryCache {
    bool readRequested=false;
    std::vector<Entry> entries;
    // This state is process-wide, not reset by window close or world changes.
    bool FirstRead(){if(readRequested)return false;readRequested=true;return true;}
    // Disambiguate identically named entries once when the cache changes.
    // These are presentation ordinals, not stored names or filenames.
    void UpdateDisplayOrdinals(){
        std::map<std::pair<Kind,std::string>,size_t> occurrences;
        for(auto& entry:entries)if(entry.error.empty())entry.displayOrdinal=++occurrences[{entry.value.kind,entry.value.name}];
    }
    void Apply(const FileResult& result){
        if(result.action==FileAction::ReadLibrary){readRequested=true;if(result.ok){entries=result.entries;UpdateDisplayOrdinals();}return;}
        if(result.removeSource)entries.erase(std::remove_if(entries.begin(),entries.end(),[&](const Entry& e){return e.path==result.source;}),entries.end());
        if(result.added){const auto& added=*result.added;entries.erase(std::remove_if(entries.begin(),entries.end(),[&](const Entry& e){return e.path==added.path;}),entries.end());entries.push_back(added);}
        if(result.added)std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){return a.path<b.path;});
        if(result.added||result.removeSource)UpdateDisplayOrdinals();
    }
};
// One-shot worker mailbox. No thread is kept alive to monitor directories.
// The plugin is process-lifetime; the worker never calls into the game or UI.
struct FileMailbox {
    std::atomic<bool> ready{false};
    FileResult result;
};
template<class Execute> void RunFileJob(std::shared_ptr<FileMailbox> mailbox,FileJob job,Execute execute){
    std::thread([mailbox,job=std::move(job),execute=std::move(execute)]() mutable {
        try{mailbox->result=execute(job);}
        catch(const std::exception&){mailbox->result.action=job.action;mailbox->result.generation=job.generation;mailbox->result.message="Blueprint file operation failed.";}
        catch(...){mailbox->result.action=job.action;mailbox->result.generation=job.generation;mailbox->result.message="Blueprint file operation failed.";}
        mailbox->ready.store(true,std::memory_order_release);
    }).detach();
}
} // namespace ew::blueprints
