// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/localization.h"
#include "../src/core/generated_building_name.h"
#include <cassert>
#include <cstdio>
#include <string_view>
#include <string>
#include <iterator>

namespace loc=ew::localization;
struct Expected { const char* key; const char* en; const char* de; const char* ru; };
static constexpr Expected expected[]={
#include "../src/core/localization_catalog.inc"
};
int main()
{
    assert(loc::CatalogSize()==std::size(expected));
    assert(loc::CatalogSize()==753);
    for(const auto* raw:{"Building 26","Building 25","Building 92","Building #26","Building 026","Building 26 East","Building North",""})
        assert(ew::IsGeneratedBuildingName(raw));
    for(const auto* raw:{"Lunograd","Zelenorkuta Earthworks Facility (Large)","Lunograd Großer Earthworks-Betriebshof","building 26","Building","Building-26","Nord Building 26"})
        assert(!ew::IsGeneratedBuildingName(raw));
    assert(std::string_view(loc::Translate("Slope",loc::Language::German))=="Neigung");
    assert(std::string_view(loc::Translate("Slope",loc::Language::English))=="Slope");
    assert(std::string_view(loc::Translate("Slope",loc::Language::Russian))==u8"Уклон");
    assert(loc::CurrentLanguage()==loc::Language::English);
    for(std::size_t i=0;i<std::size(expected);++i){
        const auto& row=expected[i];
        if(i)assert(std::string_view(expected[i-1].key)<row.key);
        assert(loc::Contains(row.key));
        assert(std::string_view(loc::Translate(row.key,loc::Language::English))==row.en);
        assert(std::string_view(loc::Translate(row.key,loc::Language::German))==row.de);
        assert(std::string_view(loc::Translate(row.key,loc::Language::Russian))==row.ru);
        for(const auto lang:{loc::Language::German,loc::Language::English,loc::Language::Russian}){
            loc::SetLanguage(lang);
            assert(loc::ParseLanguage(loc::LanguageTag(lang))==lang);
            assert(std::string_view(loc::Tr(row.key))==loc::Translate(row.key,lang));
        }
    }
    assert(loc::ParseLanguage("")==loc::Language::English);
    assert(loc::ParseLanguage("invalid")==loc::Language::English);
    assert(loc::ParseLanguage("DE")==loc::Language::English);
    assert(!loc::Contains("__unknown__"));
    assert(std::string_view(loc::Tr("__unknown__"))=="__unknown__");
    assert(std::string_view(loc::Tr(nullptr)).empty());
    assert(std::string_view(loc::LanguageName(loc::Language::Russian))=="Русский");
    for(const auto lang:{loc::Language::German,loc::Language::English,loc::Language::Russian}){
        loc::SetLanguage(lang);
        const std::string_view notice=loc::Tr("terrainTools.extenderUnavailable");
        assert(notice.find("Vanilla UI Extender")!=std::string_view::npos);
        assert(notice.find("Earthworks")!=std::string_view::npos);
        assert(notice.find('\n')==std::string_view::npos);
        for(const auto* key:{"High contrast colors","Distance-based facility contribution","Reset UI layout","Anchor P##Ramp","Save as Blueprint##Project","Save as Blueprint##Site"}){
            const auto label=loc::Label(key);
            const auto hidden=label.find("###");
            assert(hidden!=std::string::npos);
            assert(label.substr(hidden+3)==key);
        }
        for(const auto* key:{"Point Slope Editor","Ramp Editor","Apply Ramp","Apply Slope","Heading (degrees)",
                             "Rotation change (degrees)","Free draw","Square","Rectangle","Site name","Undo","Redo"}){
            const auto label=loc::Label(key);
            const auto delimiter=label.find("###");
            assert(delimiter!=std::string::npos);
            assert(label.substr(delimiter+3)==key);
            assert(label.substr(0,delimiter)==loc::Tr(key));
        }
        assert(std::string_view(loc::Tr("Ramp Editor"))==(lang==loc::Language::German?"Flächeneditor":lang==loc::Language::Russian?"Редактор планировки участка":"Grading Editor"));
        char point[256]{},span[256]{},pivot[64]{};
        const int pointLength=std::snprintf(point,sizeof(point),loc::Tr("Point %u  (%.1f, %.1f)"),32u,100000.0,-100000.0);
        const int spanLength=std::snprintf(span,sizeof(span),loc::Tr(u8"%.2f m span | Δh %+.2f m"),100000.0,-10000.0);
        const int pivotLength=std::snprintf(pivot,sizeof(pivot),"%s",loc::Tr("Center"));
        assert(pointLength>=0&&static_cast<std::size_t>(pointLength)<sizeof(point));
        assert(spanLength>=0&&static_cast<std::size_t>(spanLength)<sizeof(span));
        assert(pivotLength>=0&&static_cast<std::size_t>(pivotLength)<sizeof(pivot));
        // A profile axis represents both existing and planned terrain.
        assert(std::string_view(loc::Tr("section.axis.height"))==(lang==loc::Language::German?"Höhe (m)":lang==loc::Language::Russian?"Высота (м)":"Height (m)"));
        assert(std::string_view(loc::Tr("section.axis.height"))!=loc::Tr("Height (m)"));
        assert(std::string_view(loc::Tr("Distance (m)"))==(lang==loc::Language::German?"Profilstrecke (m)":lang==loc::Language::Russian?"Расстояние по профилю (м)":"Profile distance (m)"));
        assert(std::string_view(loc::Tr("inspector.other_building.unavailable"))!=loc::Tr("Building fields: UNAVAILABLE"));
        assert(std::string_view(loc::Tr("inspector.other_building.unreadable"))!=loc::Tr("Building fields unreadable. No staffing or equipment conclusions are available."));
        for(const auto* key:{"All","Sites","Projects","Relative Heights","Absolute Heights","Longitudinal","Transverse","Custom","Auto","Precise placement","Import / Export"}){
            auto label=loc::Label(key);
            assert(label.substr(label.find("###")+3)==key);
        }
        char site[128]{},grip[256]{},control[256]{};
        int n=std::snprintf(site,sizeof(site),loc::Tr("Site %u"),1024u);
        assert(n>=0&&static_cast<std::size_t>(n)<sizeof(site));
        n=std::snprintf(grip,sizeof(grip),loc::Tr("P%d target %.2f m"),32,-10000.0);
        assert(n>=0&&static_cast<std::size_t>(n)<sizeof(grip));
        n=std::snprintf(control,sizeof(control),loc::Tr("Control %s"),"A");
        assert(n>=0&&static_cast<std::size_t>(n)<sizeof(control));
        assert(std::string_view(control)==(lang==loc::Language::German?"Profilpunkt A":lang==loc::Language::Russian?u8"Точка профиля A":"Profile Point A"));
        assert(loc::Label("##ExistingID")=="##ExistingID");
        assert(loc::Label("Visible###OriginalID")=="Visible###OriginalID");
        assert(std::string_view(loc::Tr("dimensions.orientation.help")).find("45°")!=std::string_view::npos);
        assert(std::string_view(loc::Tr("dimensions.rotation.help")).find("75°")!=std::string_view::npos);
    }
    // Check native/legacy object identities, a city with UTF-8 and user names.
    const char* assets[]={"EarthworksFacility","EarthworksFacilityMedium","EarthworksFacilityLarge"};
    const char* legacy[]={"EarthworksDevelopmentFacility","EarthworksDevelopmentFacilityMedium","EarthworksDevelopmentFacilityLarge"};
    const char* names[][3]={{"Earthworks Facility (Small)","Earthworks Facility (Medium)","Earthworks Facility (Large)"},
        {u8"Earthworks-Betriebshof (Klein)",u8"Earthworks-Betriebshof (Mittel)",u8"Earthworks-Betriebshof (Groß)"},
        {u8"База Earthworks (малая)",u8"База Earthworks (средняя)",u8"База Earthworks (большая)"}};
    const loc::Language langs[]={loc::Language::English,loc::Language::German,loc::Language::Russian};
    const std::string city=u8"Луноград Ä %s";
    unsigned facilityChecks=0;
    for(unsigned l=0;l<3;++l)for(unsigned i=0;i<3;++i) {
        const auto lang=langs[l];
        const std::string expectedName=names[l][i];
        assert(loc::FacilityDisplayName(assets[i],"",true,lang)==expectedName);++facilityChecks;
        assert(loc::FacilityDisplayName(std::string("3839682596/")+assets[i],city,true,lang)==city+" "+expectedName);++facilityChecks;
        assert(loc::FacilityDisplayName(legacy[i],city,true,lang)==city+" "+expectedName);++facilityChecks;
        assert(loc::FacilityDisplayName(assets[i],city,false,lang)==city);++facilityChecks;
        assert(loc::FacilityDisplayName(assets[i],names[0][i],false,lang)==names[0][i]);++facilityChecks;
        assert(loc::FacilityDisplayName(assets[i],"",false,lang).empty());++facilityChecks;
    }
    std::printf("Facility name checks: %u PASS\n",facilityChecks);
    // Dynamic messages retain original names/paths, even when they contain
    // percent signs, catalog words, or text resembling a message suffix.
    const std::string name=u8"Участок Ä %s 100% in another Project. Move it or cancel that unfinished Site first.";
    const std::string blueprintName=u8"Straßendamm 3 % / Участок %s";
    constexpr const char* overlap="This Site overlaps %s in another Project. Move it or cancel that unfinished Site first.";
    constexpr const char* retained="The Site remains completed.";
    const auto replace=[](std::string format,const std::string& value){const auto pos=format.find("%s");assert(pos!=std::string::npos);format.replace(pos,2,value);return format;};
    const auto originalOverlap=replace(overlap,name);
    std::size_t dynamicChecks=0;
    for(auto lang:{loc::Language::German,loc::Language::English,loc::Language::Russian}){
        loc::SetLanguage(lang);
        assert(loc::TrMessage(originalOverlap)==replace(loc::Tr(overlap),name));++dynamicChecks;
        for(const auto* pattern:{"Native terrain writer is unavailable. %s",
            "Assigned Earthworks facility is missing or unreadable. %s",
            "Assigned facility readings are incomplete. %s",
            "Cannot read the current Site terrain. %s",
            "Could not measure current terrain work. %s"}){
            assert(loc::Contains(pattern));
            const auto original=replace(pattern,retained);
            assert(loc::TrMessage(original)==replace(loc::Tr(pattern),loc::Tr(retained)));++dynamicChecks;
            const auto unknown=replace(pattern,"Unknown suffix");
            assert(loc::TrMessage(unknown)==unknown);
        }
        for(const auto* pattern:{"Imported: %s","Renamed: %s","Blueprint saved: %s","Exported: %s","Blueprint deleted: %s"}){
            assert(loc::Contains(pattern));
            const auto original=replace(pattern,blueprintName);
            assert(loc::TrMessage(original)==replace(loc::Tr(pattern),blueprintName));++dynamicChecks;
        }
        assert(loc::TrMessage("Blueprint saved: deliberately.ewblueprint")==replace(loc::Tr("Blueprint saved: %s"),"deliberately.ewblueprint"));
        const auto site=loc::NumberedSiteName(1,lang);
        assert(site==(lang==loc::Language::German?"Planungsfläche 1":lang==loc::Language::Russian?"Участок 1":"Site 1"));
        const auto project=loc::FreeProjectName({},lang);
        assert(project==(lang==loc::Language::German?"Projekt 1":lang==loc::Language::Russian?"Проект 1":"Project 1"));
        assert(loc::FreeProjectName({project},lang)==std::string(loc::Tr("Project"))+" 2");
        assert(loc::NumberedSiteName(UINT32_MAX,lang).size()<=48);
        // Static status strings retain the same meaning and do not depend on a
        // previous language selection; unknown messages are returned verbatim.
        assert(loc::TrMessage("Finished Sites cannot be edited.")==loc::Tr("Finished Sites cannot be edited."));
        assert(loc::TrMessage("unknown message %s Ä")=="unknown message %s Ä");
        assert(loc::TrMessage("").empty());
        for(const auto& row:expected)assert(loc::TrMessage(row.key)==loc::Translate(row.key,lang));
    }
    assert(dynamicChecks==33);
    loc::SetLanguage(loc::Language::Russian);
    assert(loc::TrMessage(originalOverlap).size()>192);
    loc::SetLanguage(loc::Language::German);
    assert(loc::TrMessage(originalOverlap)==replace(loc::Tr(overlap),name));
    std::printf("Dynamic messages: %zu localized combinations; opaque names, exact-key precedence, unknown fallback and live language switching PASS\n",dynamicChecks);
    loc::SetLanguage(static_cast<loc::Language>(99));
    assert(loc::CurrentLanguage()==loc::Language::English);
    std::printf("Localization: %zu catalog keys, all %zu translations, language switching, fallback and stable label suffixes PASS\n",std::size(expected),std::size(expected)*3);
}
