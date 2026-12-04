// SPDX-License-Identifier: GPL-3.0-only
#include "localization.h"
#include <algorithm>
#include <atomic>
#include <iterator>

namespace ew::localization {
namespace {
struct Entry { const char* key; const char* en; const char* de; const char* ru; };
constexpr Entry catalog[] = {
#include "localization_catalog.inc"
};
std::atomic<Language> language{Language::English};
const Entry* Find(std::string_view key) noexcept
{
    const auto it=std::lower_bound(std::begin(catalog),std::end(catalog),key,
        [](const Entry& entry,std::string_view value){return std::string_view(entry.key)<value;});
    return it!=std::end(catalog)&&std::string_view(it->key)==key?it:nullptr;
}
}
Language CurrentLanguage() noexcept { return language.load(std::memory_order_relaxed); }
void SetLanguage(Language value) noexcept
{
    if(value!=Language::English&&value!=Language::German&&value!=Language::Russian)value=Language::English;
    language.store(value,std::memory_order_relaxed);
}
Language ParseLanguage(std::string_view tag) noexcept
{
    if(tag=="de")return Language::German;
    if(tag=="ru")return Language::Russian;
    return Language::English;
}
const char* LanguageTag(Language value) noexcept
{
    switch(value){case Language::German:return "de";case Language::Russian:return "ru";default:return "en";}
}
const char* LanguageName(Language value) noexcept
{
    switch(value){case Language::German:return "Deutsch";case Language::Russian:return "Русский";default:return "English";}
}
std::size_t CatalogSize() noexcept { return std::size(catalog); }
bool Contains(std::string_view key) noexcept { return Find(key)!=nullptr; }
const char* Translate(const char* key,Language value) noexcept
{
    if(!key)return "";
    const auto* entry=Find(key);
    if(!entry)return key;
    switch(value){case Language::German:return entry->de;case Language::Russian:return entry->ru;default:return entry->en;}
}
const char* Tr(const char* key) noexcept { return Translate(key,CurrentLanguage()); }
std::string FacilityDisplayName(std::string_view asset,std::string_view name,bool generated,Language value)
{
    if(!generated)return std::string(name);
    const auto slash=asset.find_last_of('/');
    const auto object=slash==std::string_view::npos?asset:asset.substr(slash+1);
    const char* key="Earthworks facility";
    if(object=="EarthworksFacility"||object=="EarthworksDevelopmentFacility")key="facility.small.name";
    else if(object=="EarthworksFacilityMedium"||object=="EarthworksDevelopmentFacilityMedium")key="facility.medium.name";
    else if(object=="EarthworksFacilityLarge"||object=="EarthworksDevelopmentFacilityLarge")key="facility.large.name";
    std::string result(name);
    if(!result.empty())result+=' ';
    result+=Translate(key,value);
    return result;
}
namespace {
// Match the exact, known single-argument canonical format. The parameter is
// opaque, not a catalog key or a printf format. Preserve its bytes verbatim.
bool ExtractArgument(std::string_view message,std::string_view pattern,std::string_view& argument)
{
    const auto slot=pattern.find("%s");
    if(slot==std::string_view::npos)return false;
    const auto prefix=pattern.substr(0,slot),suffix=pattern.substr(slot+2);
    if(message.size()<prefix.size()+suffix.size()||message.substr(0,prefix.size())!=prefix
        ||message.substr(message.size()-suffix.size())!=suffix)return false;
    argument=message.substr(prefix.size(),message.size()-prefix.size()-suffix.size());
    return true;
}
std::string InsertArgument(std::string_view pattern,std::string_view argument)
{
    const auto slot=pattern.find("%s");
    if(slot==std::string_view::npos)return std::string(pattern);
    std::string result;
    result.reserve(pattern.size()-2+argument.size());
    result.append(pattern.substr(0,slot));result.append(argument);result.append(pattern.substr(slot+2));
    return result;
}
}
std::string TranslateMessage(std::string_view message,Language value)
{
    if(message.empty())return {};
    // Exact catalog keys take precedence over the composite forms.
    if(const auto* entry=Find(message))return Translate(entry->key,value);
    constexpr const char* overlap="This Site overlaps %s in another Project. Move it or cancel that unfinished Site first.";
    std::string_view argument;
    if(ExtractArgument(message,overlap,argument))return InsertArgument(Translate(overlap,value),argument);
    // The restart suffix has a fixed meaning; translate it separately, never
    // infer a status from a user-controlled name or an arbitrary error.
    constexpr const char* retained="The Site remains completed.";
    for(const auto* pattern:{"Native terrain writer is unavailable. %s",
        "Assigned Earthworks facility is missing or unreadable. %s",
        "Assigned facility readings are incomplete. %s",
        "Cannot read the current Site terrain. %s",
        "Could not measure current terrain work. %s"}){
        if(ExtractArgument(message,pattern,argument)&&argument==retained)
            return InsertArgument(Translate(pattern,value),Translate(retained,value));
    }
    // File jobs supply the stored display name, not a sanitized filename.
    // Do not strip an extension that the user intentionally included in a name.
    for(const auto* pattern:{"Imported: %s","Renamed: %s","Blueprint saved: %s","Exported: %s","Blueprint deleted: %s"}){
        if(ExtractArgument(message,pattern,argument)&&!argument.empty())
            return InsertArgument(Translate(pattern,value),argument);
    }
    return std::string(message);
}
std::string TrMessage(std::string_view message) { return TranslateMessage(message,CurrentLanguage()); }
std::string NumberedSiteName(uint32_t number,Language value)
{
    return std::string(Translate("Site",value))+" "+std::to_string(number);
}
std::string FreeProjectName(const std::vector<std::string>& used,Language value)
{
    const auto fold=[](std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');return s;};
    for(std::size_t n=1;;++n){
        const auto candidate=std::string(Translate("Project",value))+" "+std::to_string(n);
        if(std::none_of(used.begin(),used.end(),[&](const std::string& existing){return fold(existing)==fold(candidate);}))return candidate;
    }
}
std::string Label(const char* key)
{
    const std::string_view original=key?key:"";
    if(original.empty()||original.substr(0,2)=="##")return std::string(original);
    std::string display=Tr(key);
    const auto hidden=display.find("##");
    if(hidden!=std::string::npos)display.resize(hidden);
    const auto stable=original.find("###");
    display+="###";
    display+=stable==std::string_view::npos?original:original.substr(stable+3);
    return display;
}
}
