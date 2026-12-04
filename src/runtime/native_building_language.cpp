#include "native_building_language.h"
#include "tesmio_api.h"
#include <atomic>
#include <cstddef>
#include <string>
#include <string_view>

namespace ew {
namespace {
// Native language instance and EXE import slots verified in 1.2.0.9.
constexpr std::size_t LanguageRva = 0x9e15a0;
constexpr std::size_t InitializeSlotRva = 0x8b1f08;
constexpr std::size_t RegisterSlotRva = 0x8b26f8;
constexpr char Engine[] = "C3DDLL64.dll";
constexpr char InitializeSymbol[] = "?Initialize@C3D_LANGUAGE@@QEAAXPEAD0@Z";
constexpr char RegisterSymbol[] = "?ChangeStringsWithID@C3D_LANGUAGE@@QEAAXPEAD@Z";
using InitializeFn = void(*)(void*, char*, char*);
using RegisterFn = void(*)(void*, char*);
InitializeFn originalInitialize = nullptr;
RegisterFn originalRegister = nullptr;
void* gameLanguage = nullptr;
const TsmHost* diagnosticHost = nullptr;
enum class ClientLanguage { English, German, Russian };
std::atomic<ClientLanguage> clientLanguage{ClientLanguage::English};

std::string_view Basename(std::string_view path) noexcept {
    const auto i = path.find_last_of("/\\");
    return i == std::string_view::npos ? path : path.substr(i + 1);
}
bool EqualAscii(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    for (std::size_t i = 0; i < a.size(); ++i) if (lower(a[i]) != lower(b[i])) return false;
    return true;
}
ClientLanguage FromPrimary(const char* primary) noexcept {
    const auto name = Basename(primary ? primary : "");
    if (EqualAscii(name, "sovietGerman.btf")) return ClientLanguage::German;
    if (EqualAscii(name, "sovietRussian.btf")) return ClientLanguage::Russian;
    return ClientLanguage::English;
}
bool OwnMarker(std::string_view path) noexcept {
    const auto name = Basename(path);
    return EqualAscii(name, "earthworks_planning_9100000012_native_en.txt") ||
           EqualAscii(name, "earthworks_planning_9100000013_native_en.txt") ||
           EqualAscii(name, "earthworks_planning_9100000014_native_en.txt");
}
void Initialize(void* self, char* primary, char* fallback) {
    if (self == gameLanguage) {
        const auto detected=FromPrimary(primary);
        clientLanguage.store(detected, std::memory_order_relaxed);
        if(diagnosticHost&&diagnosticHost->log)diagnosticHost->log("earthworks native language init: primary=%s selected=%s",primary?primary:"(null)",detected==ClientLanguage::German?"de":detected==ClientLanguage::Russian?"ru":"en");
    }
    originalInitialize(self, primary, fallback);
}
void Register(void* self, char* path) {
    const auto language = clientLanguage.load(std::memory_order_relaxed);
    if (self != gameLanguage || !path || !OwnMarker(path)) {
        originalRegister(self, path);
        return;
    }
    if(language==ClientLanguage::English){
        originalRegister(self,path);
        if(diagnosticHost&&diagnosticHost->log)diagnosticHost->log("earthworks native text registration returned: %s",path);
        return;
    }
    // Native registration consumes the filename synchronously. Keep the
    // original directory, and replace only the two letters in our marker.
    std::string selected;
    try {
        selected.assign(path);
        selected.replace(selected.size() - 6, 2, language == ClientLanguage::German ? "de" : "ru");
    } catch (...) {
        originalRegister(self, path);
        return;
    }
    originalRegister(self, selected.data());
    if(diagnosticHost&&diagnosticHost->log)diagnosticHost->log("earthworks native text registration returned: %s",selected.c_str());
}
}

bool InstallNativeBuildingLanguage(const TsmHost* host) {
    if (originalInitialize || originalRegister) return originalInitialize && originalRegister;
    if (!host || !host->exeBase || !host->exeModule || !host->findIatSlot || !host->patchIat ||
        host->exeSize <= LanguageRva) return false;
    // Scope the optional localization binding to the observed native imports.
    // Never use a whole-executable hash gate or disable planning on failure.
    auto* initializeSlot = host->findIatSlot(host->exeModule, Engine, InitializeSymbol);
    auto* registerSlot = host->findIatSlot(host->exeModule, Engine, RegisterSymbol);
    if (reinterpret_cast<void*>(initializeSlot) != host->exeBase + InitializeSlotRva ||
        reinterpret_cast<void*>(registerSlot) != host->exeBase + RegisterSlotRva) return false;
    gameLanguage = host->exeBase + LanguageRva;
    diagnosticHost=host;
    if (!host->patchIat(host->exeModule, Engine, InitializeSymbol, reinterpret_cast<void*>(Initialize),
        reinterpret_cast<void**>(&originalInitialize), "Earthworks native client language")) return false;
    if (!host->patchIat(host->exeModule, Engine, RegisterSymbol, reinterpret_cast<void*>(Register),
        reinterpret_cast<void**>(&originalRegister), "Earthworks native building texts")) return false;
    return true;
}
}
