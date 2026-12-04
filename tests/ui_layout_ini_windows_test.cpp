// SPDX-License-Identifier: GPL-3.0-only
// Isolated integration test: never touches a real player's settings.
#include "../src/core/user_settings.h"
#include "../src/core/localization.h"
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <string>
int main(){
    wchar_t temp[MAX_PATH]{},folder[MAX_PATH]{};
    const DWORD n=GetTempPathW(MAX_PATH,temp);assert(n>0&&n<MAX_PATH);
    assert(GetTempFileNameW(temp,L"ewl",0,folder)!=0);
    assert(DeleteFileW(folder));assert(CreateDirectoryW(folder,nullptr));
    struct Cleanup {std::filesystem::path folder;~Cleanup(){std::error_code ec;std::filesystem::remove_all(folder,ec);}} cleanup{folder};
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    const std::wstring dir=std::wstring(folder)+L"\\EarthworksPlanning";
    assert(CreateDirectoryW(dir.c_str(),nullptr));
    const std::wstring ini=dir+L"\\settings.ini";
    assert(WritePrivateProfileStringW(L"earthworks",L"boundary_debug",L"1",ini.c_str()));
    assert(WritePrivateProfileStringW(L"earthworks",L"construction_speed_percent",L"125",ini.c_str()));
    ew::LoadGlobalSettings();
    namespace loc=ew::localization;
    assert(loc::CurrentLanguage()==loc::Language::English); // old INI has no language key
    for(const auto language:{loc::Language::German,loc::Language::Russian,loc::Language::English}){
        loc::SetLanguage(language);ew::SaveGlobalSettings();
        loc::SetLanguage(loc::Language::English);ew::LoadGlobalSettings();
        assert(loc::CurrentLanguage()==language);
    }
    assert(WritePrivateProfileStringW(L"earthworks",L"language",L"unknown",ini.c_str()));
    ew::LoadGlobalSettings();assert(loc::CurrentLanguage()==loc::Language::English);
    const ew::ui_layout::Layout defaults{};
    assert(ew::GetUiLayout()==defaults&&ew::BoundaryDebugEnabled());
    assert(defaults.editor.w==500&&defaults.settings.w==500&&defaults.settings.h==500);
    assert(WritePrivateProfileStringW(L"ui_layout",L"editor_w",L"580",ini.c_str()));
    ew::LoadGlobalSettings();assert(ew::GetUiLayout().editor.w==580);
    assert(WritePrivateProfileStringW(L"ui_layout",L"editor_w",L"420",ini.c_str()));
    ew::LoadGlobalSettings();assert(ew::GetUiLayout().editor.w==420);
    assert(ew::ConstructionSpeedMultiplier()==1.25f);
    auto edited=defaults;edited.projects={120,90,850,650};edited.editor={40,80,900,850};edited.dimensions={800,120,730,660};edited.blueprints={500,100,810,850};edited.section={710,120,840,910};edited.settings={900,130,650,470};edited.pointHeight=330;edited.columns={350,110,220};
    ew::SetUiLayout(edited);
    assert(ew::GetUiLayout()==edited);
    ew::LoadGlobalSettings();assert(ew::GetUiLayout()==edited&&ew::BoundaryDebugEnabled());
    ew::SaveGlobalSettings();ew::LoadGlobalSettings();assert(ew::GetUiLayout()==edited);
    assert(GetPrivateProfileIntW(L"earthworks",L"boundary_debug",0,ini.c_str())==1);
    assert(GetPrivateProfileIntW(L"ui_layout",L"point_column",0,ini.c_str())==350);
    assert(GetPrivateProfileIntW(L"ui_layout",L"dimensions_w",0,ini.c_str())==730);
    assert(GetPrivateProfileIntW(L"ui_layout",L"blueprints_w",0,ini.c_str())==810);
    assert(GetPrivateProfileIntW(L"ui_layout",L"section_w",0,ini.c_str())==840);
    assert(GetPrivateProfileIntW(L"ui_layout",L"settings_w",0,ini.c_str())==650);
    assert(GetPrivateProfileIntW(L"ui_layout",L"settings_x",0,ini.c_str())==900);
    ew::SetUiLayout(defaults);ew::LoadGlobalSettings();assert(ew::GetUiLayout()==defaults);
    assert(GetPrivateProfileIntW(L"earthworks",L"construction_speed_percent",0,ini.c_str())==125);
    std::puts("UI layout INI: isolated Win32 save/load/reset and existing settings PASS");
}
