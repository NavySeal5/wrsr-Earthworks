#include "user_settings.h"
#include "localization.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <string>
#include <iterator>
#include <string_view>

namespace ew {
namespace {
std::atomic<int> speedPercent{100};
std::atomic<bool> boundaryDebug{false};
std::atomic<bool> highContrastColors{false};
std::atomic<bool> distanceBasedContribution{false};
std::atomic<int> closeDistanceMeters{3500};
std::atomic<int> mediumDistanceMeters{5000};
std::atomic<int> farDistanceMeters{10000};
LauncherPosition launcherPosition;
ui_layout::Layout uiLayout;

std::wstring SettingsPath()
{
    wchar_t localAppData[MAX_PATH]{};
    const DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",localAppData,MAX_PATH);
    if(!length||length>=MAX_PATH)return {};
    std::wstring folder(localAppData,length);
    folder+=L"\\EarthworksPlanning";
    if(!CreateDirectoryW(folder.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return {};
    return folder+L"\\settings.ini";
}
}

void LoadGlobalSettings()
{
    boundaryDebug.store(false,std::memory_order_relaxed);
    uiLayout={};
    localization::SetLanguage(localization::Language::English);
    const auto path=SettingsPath();
    if(path.empty())return;
    wchar_t languageTag[16]{};
    GetPrivateProfileStringW(L"earthworks",L"language",L"en",languageTag,static_cast<DWORD>(std::size(languageTag)),path.c_str());
    const std::wstring_view tag(languageTag);
    localization::SetLanguage(tag==L"de"?localization::Language::German:tag==L"ru"?localization::Language::Russian:localization::Language::English);
    boundaryDebug.store(GetPrivateProfileIntW(L"earthworks",L"boundary_debug",0,path.c_str())==1,std::memory_order_relaxed);
    auto readLayout=[&](const wchar_t* key,int value){return static_cast<int>(GetPrivateProfileIntW(L"ui_layout",key,value,path.c_str()));};
    uiLayout.projects={readLayout(L"projects_x",-1),readLayout(L"projects_y",-1),readLayout(L"projects_w",580),readLayout(L"projects_h",728)};
    uiLayout.editor={readLayout(L"editor_x",-1),readLayout(L"editor_y",-1),readLayout(L"editor_w",ui_layout::SiteDefaultWidth),readLayout(L"editor_h",894)};
    uiLayout.dimensions={readLayout(L"dimensions_x",-1),readLayout(L"dimensions_y",-1),readLayout(L"dimensions_w",580),readLayout(L"dimensions_h",640)};
    uiLayout.section={readLayout(L"section_x",-1),readLayout(L"section_y",-1),readLayout(L"section_w",720),readLayout(L"section_h",820)};
    uiLayout.blueprints={readLayout(L"blueprints_x",-1),readLayout(L"blueprints_y",-1),readLayout(L"blueprints_w",620),readLayout(L"blueprints_h",820)};
    uiLayout.settings={readLayout(L"settings_x",-1),readLayout(L"settings_y",-1),readLayout(L"settings_w",500),readLayout(L"settings_h",500)};
    uiLayout.pointHeight=readLayout(L"point_table_height",190);
    uiLayout.columns={readLayout(L"point_column",230),readLayout(L"height_column",84),readLayout(L"slope_column",172)};
    uiLayout=ui_layout::Normalize(uiLayout);
    launcherPosition.x = static_cast<int>(GetPrivateProfileIntW(L"earthworks", L"launcher_x", -1, path.c_str()));
    launcherPosition.y = static_cast<int>(GetPrivateProfileIntW(L"earthworks", L"launcher_y", -1, path.c_str()));
    const int loadedSpeed=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"construction_speed_percent",100,path.c_str()));
    speedPercent.store(std::clamp(loadedSpeed,10,1000),std::memory_order_relaxed);
    const int loadedContrast=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"high_contrast_colors",0,path.c_str()));
    highContrastColors.store(loadedContrast!=0,std::memory_order_relaxed);
    const int loadedDistance=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"distance_based_facility_contribution",0,path.c_str()));
    distanceBasedContribution.store(loadedDistance!=0,std::memory_order_relaxed);
    int closeMetersValue=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"facility_close_distance_m",3500,path.c_str()));
    int mediumMetersValue=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"facility_medium_distance_m",5000,path.c_str()));
    int farMetersValue=static_cast<int>(GetPrivateProfileIntW(L"earthworks",L"facility_far_distance_m",10000,path.c_str()));
    closeMetersValue=std::clamp(closeMetersValue,1,INT_MAX-2);
    mediumMetersValue=std::clamp(mediumMetersValue,closeMetersValue+1,INT_MAX-1);
    farMetersValue=std::clamp(farMetersValue,mediumMetersValue+1,INT_MAX);
    closeDistanceMeters.store(closeMetersValue,std::memory_order_relaxed);
    mediumDistanceMeters.store(mediumMetersValue,std::memory_order_relaxed);
    farDistanceMeters.store(farMetersValue,std::memory_order_relaxed);
}

void SaveGlobalSettings()
{
    const auto path=SettingsPath();
    if(path.empty())return;
    const auto language=localization::CurrentLanguage();
    const wchar_t* languageTag=language==localization::Language::German?L"de":language==localization::Language::Russian?L"ru":L"en";
    WritePrivateProfileStringW(L"earthworks",L"language",languageTag,path.c_str());
    const auto speed=std::to_wstring(speedPercent.load(std::memory_order_relaxed));
    const wchar_t contrast[]=L"high_contrast_colors";
    const wchar_t enabled[]=L"1";
    const wchar_t disabled[]=L"0";
    WritePrivateProfileStringW(L"earthworks",L"construction_speed_percent",speed.c_str(),path.c_str());
    WritePrivateProfileStringW(L"earthworks",contrast,highContrastColors.load(std::memory_order_relaxed)?enabled:disabled,path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"distance_based_facility_contribution",distanceBasedContribution.load(std::memory_order_relaxed)?enabled:disabled,path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"facility_close_distance_m",std::to_wstring(CloseFacilityDistanceMeters()).c_str(),path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"facility_medium_distance_m",std::to_wstring(MediumFacilityDistanceMeters()).c_str(),path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"facility_far_distance_m",std::to_wstring(FarFacilityDistanceMeters()).c_str(),path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"launcher_x",std::to_wstring(launcherPosition.x).c_str(),path.c_str());
    WritePrivateProfileStringW(L"earthworks",L"launcher_y",std::to_wstring(launcherPosition.y).c_str(),path.c_str());
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,path.c_str());
}

ui_layout::Layout GetUiLayout() noexcept { return uiLayout; }
void SetUiLayout(const ui_layout::Layout& layout)
{
    const auto normalized=ui_layout::Normalize(layout);
    if(normalized==uiLayout)return;
    uiLayout=normalized;
    const auto path=SettingsPath();if(path.empty())return;
    auto write=[&](const wchar_t* key,int value){WritePrivateProfileStringW(L"ui_layout",key,std::to_wstring(value).c_str(),path.c_str());};
    write(L"projects_x",uiLayout.projects.x);write(L"projects_y",uiLayout.projects.y);write(L"projects_w",uiLayout.projects.w);write(L"projects_h",uiLayout.projects.h);
    write(L"editor_x",uiLayout.editor.x);write(L"editor_y",uiLayout.editor.y);write(L"editor_w",uiLayout.editor.w);write(L"editor_h",uiLayout.editor.h);
    write(L"dimensions_x",uiLayout.dimensions.x);write(L"dimensions_y",uiLayout.dimensions.y);write(L"dimensions_w",uiLayout.dimensions.w);write(L"dimensions_h",uiLayout.dimensions.h);
    write(L"section_x",uiLayout.section.x);write(L"section_y",uiLayout.section.y);write(L"section_w",uiLayout.section.w);write(L"section_h",uiLayout.section.h);
    write(L"blueprints_x",uiLayout.blueprints.x);write(L"blueprints_y",uiLayout.blueprints.y);write(L"blueprints_w",uiLayout.blueprints.w);write(L"blueprints_h",uiLayout.blueprints.h);
    write(L"settings_x",uiLayout.settings.x);write(L"settings_y",uiLayout.settings.y);write(L"settings_w",uiLayout.settings.w);write(L"settings_h",uiLayout.settings.h);
    write(L"point_table_height",uiLayout.pointHeight);write(L"point_column",uiLayout.columns[0]);write(L"height_column",uiLayout.columns[1]);write(L"slope_column",uiLayout.columns[2]);
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,path.c_str());
}

bool BoundaryDebugEnabled() noexcept { return boundaryDebug.load(std::memory_order_relaxed); }

LauncherPosition GetLauncherPosition() noexcept { return launcherPosition; }
void SetLauncherPosition(LauncherPosition position) noexcept { launcherPosition = position; }

float ConstructionSpeedMultiplier() noexcept
{
    return static_cast<float>(speedPercent.load(std::memory_order_relaxed))*0.01f;
}

void SetConstructionSpeedMultiplier(float value) noexcept
{
    const int percent=static_cast<int>(value*100.0f+0.5f);
    speedPercent.store(std::clamp(percent,10,1000),std::memory_order_relaxed);
}

bool HighContrastColors() noexcept
{
    return highContrastColors.load(std::memory_order_relaxed);
}

void SetHighContrastColors(bool enabled) noexcept
{
    highContrastColors.store(enabled,std::memory_order_relaxed);
}

bool DistanceBasedFacilityContribution() noexcept
{
    return distanceBasedContribution.load(std::memory_order_relaxed);
}

void SetDistanceBasedFacilityContribution(bool enabled) noexcept
{
    distanceBasedContribution.store(enabled,std::memory_order_relaxed);
}

int CloseFacilityDistanceMeters() noexcept { return closeDistanceMeters.load(std::memory_order_relaxed); }
int MediumFacilityDistanceMeters() noexcept { return mediumDistanceMeters.load(std::memory_order_relaxed); }
int FarFacilityDistanceMeters() noexcept { return farDistanceMeters.load(std::memory_order_relaxed); }

void SetFacilityDistanceThresholds(int closeMeters,int mediumMeters,int farMeters) noexcept
{
    closeMeters=std::clamp(closeMeters,1,INT_MAX-2);
    mediumMeters=std::clamp(mediumMeters,closeMeters+1,INT_MAX-1);
    farMeters=std::clamp(farMeters,mediumMeters+1,INT_MAX);
    closeDistanceMeters.store(closeMeters,std::memory_order_relaxed);
    mediumDistanceMeters.store(mediumMeters,std::memory_order_relaxed);
    farDistanceMeters.store(farMeters,std::memory_order_relaxed);
}

double FacilityDistanceContribution(double distanceMeters) noexcept
{
    if(!DistanceBasedFacilityContribution()||!std::isfinite(distanceMeters))return 1.0;
    const double closeThreshold=static_cast<double>(CloseFacilityDistanceMeters());
    const double mediumThreshold=static_cast<double>(MediumFacilityDistanceMeters());
    const double farThreshold=static_cast<double>(FarFacilityDistanceMeters());
    if(distanceMeters<=closeThreshold)return 1.0;
    if(distanceMeters<=mediumThreshold)return 1.0-0.5*(distanceMeters-closeThreshold)/(mediumThreshold-closeThreshold);
    if(distanceMeters<=farThreshold)return 0.5-0.25*(distanceMeters-mediumThreshold)/(farThreshold-mediumThreshold);
    return 0.25;
}
}
