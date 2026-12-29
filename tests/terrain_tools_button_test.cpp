#include "terrain_tools_button.h"
#include <cassert>
#include <cstring>
#include <string>

namespace {
namespace menu = ew::terrainTools;
using menu::Request;
TsmVanillaUIExtenderItem registered[3]{};
unsigned count = 0;
int (*indicators[3])(void*){};
int SetActiveIcon(const char* id, const char* path, int (*isActive)(void*))
{
    assert(std::string("gui/") + id + "_open.png" == path);
    for (unsigned i=0; i<count; ++i) {
        if (!std::strcmp(registered[i].id,id)) {
            indicators[i]=isActive;
            return 1;
        }
    }
    return 0;
}
int answer = 1;
int iconFound = 0;
int UseIcon(const char* id, const char* path)
{
    assert(std::string("gui/") + id + ".png" == path);
    return iconFound;
}
int Accept(const TsmVanillaUIExtenderItem* item)
{
    if (answer) registered[count++] = *item;
    return answer;
}
void Click(const TsmVanillaUIExtenderItem& item) { item.onClick(item.userData); }
}

int main()
{
    using menu::DraftAction;
    assert(menu::DraftButton(true,true,true)==DraftAction::Restore);
    assert(menu::DraftButton(true,true,false)==DraftAction::Hide);
    assert(menu::DraftButton(false,true,true)==DraftAction::Open);
    assert(menu::DraftButton(true,false,true)==DraftAction::Open);
    assert(menu::DraftButton(false,false,false)==DraftAction::Open);
    assert(!menu::Available(nullptr));
    TsmVanillaUIExtenderApi api{};
    api.registerItem = Accept;
    api.useIcon = UseIcon;
    api.structSize = offsetof(TsmVanillaUIExtenderApi, useIcon);
    assert(!menu::Available(&api));
    api.structSize = sizeof(api);
    assert(menu::Available(&api));
    api.useIcon = nullptr;
    assert(!menu::Available(&api));
    api.useIcon = UseIcon;
    api.registerItem = nullptr;
    assert(!menu::Available(&api));
    api.registerItem = Accept;
    menu::ExtenderNotice notice;
    for (int i=0; i<500; ++i) {
        notice.Update(true, false, false); // A long loading screen.
        assert(!notice.visible);
    }
    notice.Update(true, false, true); // One isolated menu draw is insufficient.
    assert(!notice.visible);
    notice.Update(true, false, false);
    assert(!notice.visible);
    notice.Update(true, false, true);
    assert(!notice.visible);
    notice.Update(true, false, true);
    assert(notice.visible);
    notice.Update(true, false, true);
    assert(notice.visible);
    notice.visible = false;
    notice.Update(true, false, true);
    assert(!notice.visible);
    notice.Update(true, true, false);
    assert(!notice.visible);
    notice.Update(true, false, true); // Return to the main menu.
    notice.Update(true, false, true);
    assert(!notice.visible);
    menu::ExtenderNotice nextSession;
    nextSession.Update(true, false, true);
    nextSession.Update(true, false, true);
    assert(nextSession.visible);
    nextSession.Update(true, false, false); // Leave the menu without dismissing it.
    assert(!nextSession.visible);
    nextSession.Update(true, false, true);
    nextSession.Update(true, false, true);
    assert(!nextSession.visible);
    menu::ExtenderNotice directLoad;
    directLoad.Update(true, true, false);
    assert(!directLoad.visible);
    directLoad.Update(true, false, true);
    directLoad.Update(true, false, true);
    assert(!directLoad.visible);
    assert(menu::Register(api, menu::buttons[0]) && !count);
    menu::ExtenderNotice missingIcon;
    missingIcon.Update(!menu::Available(&api), false, true);
    missingIcon.Update(!menu::Available(&api), false, true);
    assert(!missingIcon.visible);
    iconFound = 1;
    answer = 0;
    assert(menu::Register(api, menu::buttons[0]));
    answer = 1;
    assert(!menu::Register(api, menu::buttons[2]));
    assert(menu::menuState==menu::MenuState::Incomplete);
    count = 0;
    for (const auto& item : menu::buttons) assert(!menu::Register(api, item));
    assert(count == 3 && menu::menuState==menu::MenuState::Incomplete);
    assert(!menu::RegisterReset(api));
    api.registerRepublicReset=[](const char* id,void (*reset)(void*),void* data) {
        assert(!std::strcmp(id,"earthworks_planning"));
        reset(data);
        return 1;
    };
    api.structSize=offsetof(TsmVanillaUIExtenderApi,registerRepublicReset);
    assert(!menu::RegisterReset(api));
    api.structSize=sizeof(api);
    menu::menuState=menu::MenuState::Verified;
    Click(registered[0]);
    assert(menu::RegisterReset(api));
    assert(menu::menuState==menu::MenuState::Pending && menu::pending==Request::None);
    assert(!menu::RegisterIndicator(api, registered[0]));
    api.setActiveIcon = SetActiveIcon;
    api.structSize = offsetof(TsmVanillaUIExtenderApi, setActiveIcon);
    assert(!menu::RegisterIndicator(api, registered[0]));
    api.structSize = sizeof(api);
    for (const auto& item : registered) assert(menu::RegisterIndicator(api,item));
    for (unsigned mask=0; mask<8; ++mask) {
        menu::PublishWindows(true, mask&1, mask&2, true, mask&4);
        for (unsigned i=0; i<3; ++i)
            assert(indicators[i](registered[i].userData) == int((mask >> i)&1));
    }
    menu::PublishWindows(true, false, true, false, false); // A saved Site is not a draft.
    assert(!indicators[1](registered[1].userData));
    menu::PublishWindows(false, true, true, true, true);
    for (unsigned i=0; i<3; ++i) assert(!indicators[i](registered[i].userData));
    const Request expected[] = {Request::Projects, Request::NewSite, Request::Library};
    const char* ids[] = {"earthworks_planning", "earthworks_new_site", "earthworks_blueprints"};
    for (unsigned i = 0; i < count; ++i) {
        const auto& item = registered[i];
        assert(item.structSize == sizeof(item) && !std::strcmp(item.id, ids[i]));
        assert(!std::strcmp(item.category, "terraintools"));
        assert(!std::strcmp(item.section, registered[0].section));
        assert(item.sectionOrder == registered[0].sectionOrder);
        assert(!i || item.itemOrder > registered[i-1].itemOrder);
        assert(!menu::ShouldClose(expected[i],false,false));
        assert(menu::ShouldClose(expected[i],true,false));
        assert(!menu::ShouldClose(expected[i],true,true));
        Click(item);
        assert(menu::TakeRequest(true, true, true) == Request::None);
        assert(menu::TakeRequest(true, false, true) == expected[i]);
        assert(menu::TakeRequest(true, false, true) == Request::None);
        Click(item);
        assert(menu::TakeRequest(false, false, true) == Request::None);
        assert(menu::TakeRequest(true, false, true) == Request::None);
    }
    Click(registered[1]);
    assert(menu::TakeRequest(true, false, false) == Request::ShowProjects);
    assert(!menu::ShouldClose(Request::ShowProjects,true,false));
    Click(registered[2]);
    assert(menu::TakeRequest(true, false, false) == Request::Library);
    iconFound = 0;
    assert(menu::Register(api, menu::buttons[1]) && menu::menuState!=menu::MenuState::Verified);
}
