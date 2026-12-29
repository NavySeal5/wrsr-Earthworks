#pragma once
#include <atomic>
#include <cstddef>
#include "vanilla_ui_extender_api.h"

struct TsmHost;
namespace ew::terrainTools {
enum class Request { None, Projects, NewSite, Library, ShowProjects };
// A missing Project redirects New Site to Projects. It must never close Projects.
inline bool ShouldClose(Request request, bool open, bool minimized)
{
    return open && !minimized && request != Request::ShowProjects && request != Request::None;
}

// Restore the window without sending a command that starts drawing again.
enum class DraftAction { Open, Restore, Hide };
inline DraftAction DraftButton(bool editorOpen, bool creatingSite, bool minimized)
{
    if (!editorOpen || !creatingSite) return DraftAction::Open;
    return minimized ? DraftAction::Restore : DraftAction::Hide;
}

// The native draw callback reads only these flags, never the overlay or runtime.
inline std::atomic<bool> projectsOpen{false}, newSiteOpen{false}, libraryOpen{false};
inline void PublishWindows(bool ready, bool projects, bool editor, bool creatingSite, bool library)
{
    projectsOpen = ready && projects;
    newSiteOpen = ready && editor && creatingSite;
    libraryOpen = ready && library;
}
inline int IsOpen(void* state)
{
    return static_cast<std::atomic<bool>*>(state)->load() ? 1 : 0;
}
// Native menu callbacks only post a request. The overlay consumes it after mouse release.
inline std::atomic<Request> pending{Request::None};
inline std::atomic<bool> extenderUnavailable{false};

// Registration precedes menu construction. Only a verified menu replaces the launcher.
enum class MenuState { Incomplete, Pending, Checking, Failed, Verified };
inline std::atomic<MenuState> menuState{MenuState::Incomplete};
inline void ResetMenu(void* = nullptr)
{
    pending = Request::None;
    PublishWindows(false,false,false,false,false);
    if (menuState != MenuState::Incomplete) menuState = MenuState::Pending;
}
inline bool RegisterReset(const TsmVanillaUIExtenderApi& api)
{
    return api.structSize >= offsetof(TsmVanillaUIExtenderApi, registerRepublicReset) + sizeof(api.registerRepublicReset)
        && api.registerRepublicReset && api.registerRepublicReset("earthworks_planning", ResetMenu, nullptr);
}
void CheckMenuWhenReady(const TsmHost& host);

// Only the initial game startup can show the notice. Returning to the menu cannot.
struct ExtenderNotice {
    bool pending = true;
    bool visible = false;
    bool previousMenuFrame = false;

    void Update(bool unavailable, bool republicReady, bool mainMenuDrawn)
    {
        if (republicReady) {
            pending = visible = false;
        } else if (!mainMenuDrawn) {
            visible = false;
        } else if (pending && unavailable && previousMenuFrame) {
            // Present the main menu once without the notice.
            pending = false;
            visible = true;
        }
        previousMenuFrame = mainMenuDrawn;
    }
};

inline constexpr TsmVanillaUIExtenderItem buttons[] = {
    {sizeof(TsmVanillaUIExtenderItem), "earthworks_planning", "terraintools",
     "earthworks_planning.section", L"Earthworks", "gui/earthworks_planning.png", 100, 10,
     [](void*) { pending = Request::Projects; }, &projectsOpen},
    {sizeof(TsmVanillaUIExtenderItem), "earthworks_new_site", "terraintools",
     "earthworks_planning.section", L"Earthworks", "gui/earthworks_new_site.png", 100, 20,
     [](void*) { pending = Request::NewSite; }, &newSiteOpen},
    {sizeof(TsmVanillaUIExtenderItem), "earthworks_blueprints", "terraintools",
     "earthworks_planning.section", L"Earthworks", "gui/earthworks_blueprints.png", 100, 30,
     [](void*) { pending = Request::Library; }, &libraryOpen}
};

inline bool Available(const TsmVanillaUIExtenderApi* api)
{
    return api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, useIcon) + sizeof(api->useIcon)
        && api->registerItem && api->useIcon;
}

// Register each item separately so a missing icon does not disable other buttons.
inline const char* Register(const TsmVanillaUIExtenderApi& api, const TsmVanillaUIExtenderItem& item)
{
    if (!api.useIcon(item.id, item.icon)) return "icon missing from Workshop item";
    if (!api.registerItem(&item)) return "Vanilla UI Extender rejected the item";
    return nullptr;
}

inline bool RegisterIndicator(const TsmVanillaUIExtenderApi& api, const TsmVanillaUIExtenderItem& item)
{
    if (api.structSize < offsetof(TsmVanillaUIExtenderApi, setActiveIcon) + sizeof(api.setActiveIcon)
        || !api.setActiveIcon) return false;
    const char* path = item.userData == &projectsOpen ? "gui/earthworks_planning_open.png"
        : item.userData == &newSiteOpen ? "gui/earthworks_new_site_open.png" : "gui/earthworks_blueprints_open.png";
    return api.setActiveIcon(item.id, path, IsOpen) != 0;
}

inline Request TakeRequest(bool available, bool leftButtonDown, bool hasProject)
{
    if (!available) { pending = Request::None; return Request::None; }
    if (leftButtonDown) return Request::None;
    const auto request = pending.exchange(Request::None);
    return request == Request::NewSite && !hasProject ? Request::ShowProjects : request;
}
}
