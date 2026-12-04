// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "localization.h"
#include "state_store.h"
#include "custom_ramp.h"
#include "precision_dimensions.h"
#include <filesystem>
#include <functional>
#include <optional>
#include <string_view>

namespace ew::blueprints {
// Portable planning data only. Coordinates are relative to one shared reference
// (first point of first Site), so Project placement preserves all Site offsets.
struct Offset { double x=0,y=0,z=0; };
struct Site {
    std::string name;
    std::vector<Offset> points;
    SafeAnglesMode safeAngles=SafeAnglesMode::None;
    custom_slopes::Grades grades{};
};
enum class Kind { Site, Project };
struct Blueprint {
    Kind kind=Kind::Site;
    std::string name, description;
    Point reference{}; // Original P1 X/Z and absolute target Y.
    std::optional<double> referenceHeightOffset; // Target Y minus source sampled ground at P1.
    std::vector<Site> sites;
};
// Relative placement specifies the new target height at the shared reference,
// NOT a separate terrain offset per point or Site. Absolute keeps original Y.
struct Placement { double x=0,z=0,rotationDegrees=0,targetHeight=0; bool relative=false; };
using Sample=std::function<bool(Plan&)>;
using ValidatePlan=std::function<bool(const Plan&,std::string&)>;
struct Result { bool ok=false; std::string error; uint64_t projectId=0; std::vector<uint64_t> siteIds; };
bool CaptureSite(const Plan&,std::string_view siteName,std::string_view blueprintName,Blueprint&,std::string&);
bool CaptureProject(const DurableState&,uint64_t projectId,std::string_view blueprintName,Blueprint&,std::string&);
bool Validate(const Blueprint&,std::string&);
bool Geometry(const Blueprint&,const Placement&,std::vector<Plan>&,std::string&);
// Cursor/height sampling changes one shared reference, never per-point heights.
inline Placement AtReference(const Blueprint& b,Placement at,Point ground){
    at.x=ground.x;at.z=ground.z;
    if(at.relative)at.targetHeight=double(ground.y)+b.referenceHeightOffset.value_or(0.0);
    return at;
}
// Rotate the detached placement, not the source blueprint or its reference/height mode.
inline bool RotatePlacement(Placement& at,double delta){
    const auto angle=precision_dimensions::NormalizeDegrees(at.rotationDegrees+delta);
    if(!std::isfinite(angle))return false;
    at.rotationDegrees=angle;return true;
}
// Creates new queued plans, with no inherited facility or execution state.
// Validation and sampling must succeed for ALL Sites before state is modified.
// The runtime supplies the same placement rules it uses for normal Sites.
Result Instantiate(DurableState&,const Blueprint&,const Placement&,uint64_t destinationProject,
                   std::string_view name,const Sample&,const ValidatePlan&,
                   std::string_view newProjectName={});
// Produce a unique UTF-8 name within the existing save-format byte limit.
std::string FreeCopyName(std::string_view base,const std::vector<std::string>& used,bool copySuffix=true,localization::Language language=localization::CurrentLanguage());
bool Encode(const Blueprint&,std::string&,std::string&);
bool Decode(std::string_view,Blueprint&,std::string&);
// dataDirectory is the per-user EarthworksPlanning directory, not the DLL path.
std::filesystem::path LibraryRoot(const std::filesystem::path& dataDirectory);
// One-time migration: copy raw files from legacy plugin directories, never
// replace or remove existing files. Complete marker prevents resurrection.
bool PrepareLibrary(const std::filesystem::path& dataDirectory,
                    const std::vector<std::filesystem::path>& legacyPluginDirectories,std::string& error);
// Do not follow directory redirects to other disks during library operations.
bool LibraryFolderLocal(const std::filesystem::path& pluginDirectory,const std::filesystem::path& folder);
bool LibraryFileLocal(const std::filesystem::path& pluginDirectory,const std::filesystem::path& file);
// One standalone file per Blueprint, never replaces an existing file.
bool SaveNew(const std::filesystem::path& pluginDirectory,const Blueprint&,std::filesystem::path&,std::string&,localization::Language language=localization::CurrentLanguage());
bool Load(const std::filesystem::path&,Blueprint&,std::string&);
bool ImportFile(const std::filesystem::path& pluginDirectory,const std::filesystem::path& source,std::filesystem::path& saved,std::string&);
bool ExportValue(const Blueprint&,const std::filesystem::path& destinationFolder,std::filesystem::path& saved,std::string&,localization::Language language=localization::CurrentLanguage());
bool ExportFile(const std::filesystem::path& source,const std::filesystem::path& destinationFolder,std::filesystem::path& saved,std::string&);
// Publish the renamed document before removing the old one. If removal fails,
// return false and report the new path; neither document is lost.
bool RenameFile(const std::filesystem::path& pluginDirectory,const std::filesystem::path& source,std::string_view name,std::filesystem::path& saved,std::string&);
struct Entry { std::filesystem::path path; Blueprint value; std::string error; size_t displayOrdinal=1; };
std::vector<Entry> List(const std::filesystem::path& pluginDirectory,std::string&);
} // namespace ew::blueprints
