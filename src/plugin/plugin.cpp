#include <windows.h>
#include <cstddef>
#include <filesystem>
#include "tesmio_api.h"
#include "earthworks_version.h"
#include "../runtime/runtime.h"
#include "../runtime/native_building_language.h"
#include "../core/user_settings.h"
#include "terrain_tools_button.h"

namespace {
const TsmHost* g_host = nullptr;
#if defined(EARTHWORKS_TRACE_FAULT)
LONG CALLBACK TraceFault(EXCEPTION_POINTERS* exception)
{
    if (exception->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && g_host) {
        MEMORY_BASIC_INFORMATION memory{};
        const auto address = exception->ExceptionRecord->ExceptionAddress;
        VirtualQuery(address,&memory,sizeof(memory));
        char path[MAX_PATH]{};
        GetModuleFileNameA(static_cast<HMODULE>(memory.AllocationBase),path,MAX_PATH);
        g_host->log("earthworks  AV trace module=%s offset=0x%llX address=%p accessed=%p rsp=%p",
            path,reinterpret_cast<uintptr_t>(address)-reinterpret_cast<uintptr_t>(memory.AllocationBase),address,
            reinterpret_cast<void*>(exception->ExceptionRecord->ExceptionInformation[1]),reinterpret_cast<void*>(exception->ContextRecord->Rsp));
        for (int i=0;i<6;++i) {
            const auto value=reinterpret_cast<void**>(exception->ContextRecord->Rsp)[i];
            MEMORY_BASIC_INFORMATION frame{}; VirtualQuery(value,&frame,sizeof(frame));
            char framePath[MAX_PATH]{}; GetModuleFileNameA(static_cast<HMODULE>(frame.AllocationBase),framePath,MAX_PATH);
            g_host->log("earthworks  AV stack[%d]=%p module=%s offset=0x%llX",i,value,framePath,
                reinterpret_cast<uintptr_t>(value)-reinterpret_cast<uintptr_t>(frame.AllocationBase));
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

// Optional. Without the service or the icon, only the launcher and Ctrl+comma open the panel.
void RegisterTerrainToolsButtons()
{
    const TsmVanillaUIExtenderApi* api = nullptr;
    if (g_host->structSize >= offsetof(TsmHost, consume) + sizeof(g_host->consume) && g_host->consume)
        api = static_cast<const TsmVanillaUIExtenderApi*>(
            g_host->consume(TSM_SERVICE_VANILLA_UI_EXTENDER, TSM_VANILLA_UI_EXTENDER_VERSION));
    if (!ew::terrainTools::Available(api)) {
        ew::terrainTools::extenderUnavailable = true;
        g_host->log("earthworks  no Terrain tools buttons: Vanilla UI Extender 1.21 or later is unavailable. Use the Earthworks button or Ctrl+comma.");
        return;
    }
    bool complete = true;
    for (const auto& item : ew::terrainTools::buttons) {
        if (const char* reason = ew::terrainTools::Register(*api, item)) {
            complete = false;
            g_host->log("earthworks  no Terrain tools button %s (%s): %s", item.id, item.icon, reason);
        } else {
            g_host->log("earthworks  Terrain tools button registered: %s", item.id);
            if (!ew::terrainTools::RegisterIndicator(*api, item))
                g_host->log("earthworks  no open indicator for %s. Check Vanilla UI Extender 1.26 and the active PNG.", item.id);
        }
    }
    if (complete) {
        ew::terrainTools::menuState = ew::terrainTools::MenuState::Pending;
        // Older extenders use the ordinary load and world reset paths.
        if (!ew::terrainTools::RegisterReset(*api))
            g_host->log("earthworks  no menu reset callback. Checking Terrain tools on republic load.");
    } else {
        g_host->log("earthworks  incomplete Terrain tools registration. Keeping the Earthworks launcher.");
    }
}

}

extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(void)
{
    return TSM_API_VERSION;
}

extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* host, TsmPluginInfo* info)
{
    g_host = nullptr;
    if (!host || !info || host->apiVersion < TSM_API_VERSION
        || host->structSize < offsetof(TsmHost, installInlineHook) + sizeof(host->installInlineHook)
        || !host->log) {
        return 1;
    }

    info->name = "Earthworks Planning - dedicated facility prototype";
    info->version = EARTHWORKS_VERSION;

    g_host = host;
    host->log("earthworks  planning prototype initialized; API %u", TSM_API_VERSION);
    return 0;
}

extern "C" __declspec(dllexport) int TsmPluginStart(void)
{
    if (!g_host) {
        return 1;
    }
    ew::host = g_host;
    ew::LoadGlobalSettings();
    if (ew::InstallNativeBuildingLanguage(g_host)) {
        g_host->log("earthworks  native building language candidate hooks installed");
    } else {
        g_host->log("earthworks  native building language unavailable; English registration retained");
    }
#if defined(EARTHWORKS_TRACE_FAULT)
    if(ew::BoundaryDebugEnabled())AddVectoredExceptionHandler(0,TraceFault);
#endif
    if (ew::InstallRuntime()) {
        if (ew::StartOverlay()) RegisterTerrainToolsButtons(); // No button without an overlay.
    } else {
        g_host->log("earthworks  native runtime unavailable; overlay disabled");
    }
    // A failed partial installation must remain resident: the host owns the
    // trampolines and cannot safely unload a DLL containing active detours.
    return 0;
}
