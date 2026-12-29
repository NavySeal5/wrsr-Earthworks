// SPDX-License-Identifier: GPL-3.0-only
#include <windows.h>
#include "tesmio_api.h"
#include "native_layout.h"
#include "../plugin/terrain_tools_button.h"
#include <cstdint>
#include <cstring>
#include <iterator>

namespace ew::terrainTools {
namespace {
// Steam build 26953348. Read only on the game thread. Keep no game pointers.
constexpr size_t CategoriesRva = native::WorldRva + 0xC968;
constexpr size_t MaxEntries = 128;
struct List { uintptr_t begin, end, limit; };
struct Category {
    char key[64];
    unsigned char reserved[16];
    List items, titles, ends;
    unsigned char tail[24];
};
static_assert(sizeof(Category)==0xB0 && offsetof(Category,items)==0x50);
constexpr size_t ItemStride = 0x30;

bool Read(const TsmHost& host, uintptr_t address, void* dest, size_t bytes)
{
    if (!address || address > UINTPTR_MAX - bytes) return false;
    const void* source = reinterpret_cast<const void*>(address);
    __try {
        if (!host.readablePtr(source,bytes)) return false;
        std::memcpy(dest,source,bytes);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template<size_t N>
bool Matches(const TsmHost& host, size_t rva, const char (&pattern)[N])
{
    char bytes[N-1];
    return Read(host,reinterpret_cast<uintptr_t>(host.exeBase)+rva,bytes,sizeof bytes)
        && !std::memcmp(bytes,pattern,sizeof bytes);
}

bool KnownLayout(const TsmHost& host)
{
    return host.structSize >= offsetof(TsmHost,readablePtr)+sizeof(host.readablePtr)
        && host.readablePtr && host.exeBase && host.exeSize >= CategoriesRva+sizeof(List)
        && reinterpret_cast<uintptr_t>(host.exeBase) <= UINTPTR_MAX-host.exeSize
        // World address and Terrain tools category lookup.
        && Matches(host,0x30DCCA,"\x48\x8D\x0D\x4F\x12\x71\x00\xE8\xDA\x73\xD4\xFF")
        && Matches(host,0x8A436,"\x48\x8D\x15\x3B\x58\x83\x00\x48\x8B\xC8\xE8\xDB\xAA\xFC\xFF")
        && Matches(host,0x8BFC78,"terraintools\0")
        // Category and item vectors, their strides, and the first field of each item.
        && Matches(host,0x8A49F,"\x48\x81\xC1\x68\xC9\x00\x00\x48\x8B\xD0\xE8\x72\xBC\x01\x00\x48\x83\xC0\x50")
        && Matches(host,0xA6120,"\x48\x69\xC2\xB0\x00\x00\x00\x48\x03\x01\xC3")
        && Matches(host,0xA63CE,"\x48\x83\x43\x08\x30")
        && Matches(host,0x54E93,"\x48\x89\x2F\x48\x8B\x6C\x24\x58\x44\x89\x7F\x20");
}

size_t Count(List v, size_t stride)
{
    if (!v.begin || v.begin % (stride==4 ? 4 : 8) || v.end<=v.begin || v.end>v.limit) return 0;
    const auto bytes=v.end-v.begin;
    return bytes%stride || bytes>MaxEntries*stride ? 0 : bytes/stride;
}

const char* CheckButtons(const TsmHost& host, const Category& category)
{
    const size_t count=Count(category.items,ItemStride);
    const size_t sections=Count(category.ends,sizeof(int));
    int titles[MaxEntries], ends[MaxEntries];
    if (!count || !sections || Count(category.titles,sizeof(int))!=sections
        || !Read(host,category.titles.begin,titles,sections*sizeof(int))
        || !Read(host,category.ends.begin,ends,sections*sizeof(int))
        || ends[sections-1]!=static_cast<int>(count)) return "invalid Terrain tools sections";
    for (size_t i=0;i<sections;++i) {
        if (ends[i]<(i ? ends[i-1] : 0)) return "invalid Terrain tools order";
        for (size_t j=0;j<i;++j) if (titles[j]==titles[i]) return "duplicate section";
    }
    bool found[std::size(buttons)]{};
    for (size_t i=0;i<count;++i) {
        uintptr_t tool{};
        if (!Read(host,category.items.begin+i*ItemStride,&tool,sizeof tool)) return "unreadable menu item";
        if (!tool) continue;
        char id[64];
        if (tool%8 || !Read(host,tool,id,sizeof id) || !std::memchr(id,0,sizeof id)) return "invalid tool name";
        for (size_t j=0;j<std::size(buttons);++j) {
            if (std::strcmp(id,buttons[j].id)) continue;
            if (found[j]) return "duplicate Earthworks button";
            found[j]=true;
        }
    }
    for (size_t j=0;j<std::size(buttons);++j) if (!found[j]) return buttons[j].id;
    return nullptr;
}

const char* CheckMenu(const TsmHost& host)
{
    if (!KnownLayout(host)) return "unsupported menu layout or host";
    List categories{};
    if (!Read(host,reinterpret_cast<uintptr_t>(host.exeBase)+CategoriesRva,&categories,sizeof categories)
        || !Count(categories,sizeof(Category))) return "invalid category list";
    for (auto at=categories.begin;at<categories.end;at+=sizeof(Category)) {
        Category category{};
        if (!Read(host,at,&category,sizeof category)) return "unreadable category";
        if (!std::memcmp(category.key,"terraintools",sizeof "terraintools")) return CheckButtons(host,category);
    }
    return "Terrain tools category missing";
}
}

void CheckMenuWhenReady(const TsmHost& host)
{
    if (menuState!=MenuState::Pending) return;
    auto expected=MenuState::Pending;
    if (!menuState.compare_exchange_strong(expected,MenuState::Checking)) return;
    const char* failure=CheckMenu(host);
    // A rebuild during the check invalidates the result.
    expected=MenuState::Checking;
    if (!menuState.compare_exchange_strong(expected,failure ? MenuState::Failed : MenuState::Verified)) return;
    if (host.log) {
        if (failure) host.log("earthworks  Terrain tools check failed (%s). Keeping the Earthworks launcher.",failure);
        else host.log("earthworks  verified all three Earthworks buttons in Terrain tools. Hiding the launcher.");
    }
}
}
