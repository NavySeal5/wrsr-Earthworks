// SPDX-License-Identifier: GPL-3.0-only
#include "tesmio_api.h"
#include "terrain_tools_button.h"
#include "native_layout.h"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {
using namespace ew::terrainTools;
std::vector<unsigned char> image(ew::native::WorldRva+0xC968+24);
unsigned reads=0;
bool resetDuringRead=false;
int Readable(const void* ptr,size_t n)
{
    ++reads;
    if(resetDuringRead) { resetDuringRead=false; ResetMenu(); }
    const auto offset=reinterpret_cast<uintptr_t>(ptr)-reinterpret_cast<uintptr_t>(image.data());
    return offset<=image.size() && n<=image.size()-offset;
}
template<class T> void Put(size_t offset,T value)
{
    std::memcpy(&image.at(offset),&value,sizeof value);
}
void Vector(size_t at,size_t begin,size_t bytes)
{
    auto address=reinterpret_cast<uintptr_t>(&image.at(begin));
    Put(at,address);
    Put(at+8,address+bytes);
    Put(at+16,address+bytes);
}
void Expect(TsmHost& host,MenuState expected)
{
    ResetMenu();
    assert(menuState==MenuState::Pending);
    CheckMenuWhenReady(host);
    assert(menuState==expected);
    if(expected==MenuState::Pending)return;
    auto before=reads;
    CheckMenuWhenReady(host);
    assert(reads==before && menuState==expected);
}
}

int main()
{
    TsmHost host{};
    host.structSize=sizeof host;
    host.exeBase=image.data();
    host.exeSize=image.size();
    host.readablePtr=Readable;
    ResetMenu();
    CheckMenuWhenReady(host);
    assert(!reads && menuState==MenuState::Incomplete);
    menuState=MenuState::Pending;
    Expect(host,MenuState::Failed);

    std::memcpy(&image[0x30DCCA],"\x48\x8D\x0D\x4F\x12\x71\x00\xE8\xDA\x73\xD4\xFF",12);
    std::memcpy(&image[0x8A436],"\x48\x8D\x15\x3B\x58\x83\x00\x48\x8B\xC8\xE8\xDB\xAA\xFC\xFF",15);
    std::memcpy(&image[0x8BFC78],"terraintools",13);
    std::memcpy(&image[0x8A49F],"\x48\x81\xC1\x68\xC9\x00\x00\x48\x8B\xD0\xE8\x72\xBC\x01\x00\x48\x83\xC0\x50",19);
    std::memcpy(&image[0xA6120],"\x48\x69\xC2\xB0\x00\x00\x00\x48\x03\x01\xC3",11);
    std::memcpy(&image[0xA63CE],"\x48\x83\x43\x08\x30",5);
    std::memcpy(&image[0x54E93],"\x48\x89\x2F\x48\x8B\x6C\x24\x58\x44\x89\x7F\x20",12);
    Expect(host,MenuState::Failed); // No categories yet.
    constexpr size_t list=ew::native::WorldRva+0xC968, category=0x10B0, items=0x2000;
    Vector(list,0x1000,2*0xB0);
    Vector(category+0x50,items,5*0x30);
    Vector(category+0x68,0x3000,8);
    Vector(category+0x80,0x4000,8);
    Put(0x3000,101); Put(0x3004,102);
    Put(0x4000,2); Put(0x4004,5);
    auto tool=[](size_t i) {return reinterpret_cast<uintptr_t>(&image[0x5000+i*64]);};
    for(size_t i=0;i<3;++i) {
        std::memcpy(&image[0x5000+i*64],buttons[i].id,std::strlen(buttons[i].id)+1);
        Put(items+(4-i)*0x30,tool(i));
    }
    Put(items,tool(3));
    std::memcpy(&image[0x50C0],"other_tool",11);
    Expect(host,MenuState::Failed); // Right ids, wrong category.
    std::memcpy(&image[category],"terraintools",13);
    Expect(host,MenuState::Verified);
    for(size_t i=0;i<3;++i) {
        Put(items+(4-i)*0x30,uintptr_t{});
        Expect(host,MenuState::Failed);
        Put(items+(4-i)*0x30,tool(i));
    }
    Put(items,tool(0)); Expect(host,MenuState::Failed);
    Put(items,UINTPTR_MAX-7); Expect(host,MenuState::Failed);
    Put(items,uintptr_t{0x1000}); Expect(host,MenuState::Failed);
    Put(items,tool(3));
    Put(0x4004,4); Expect(host,MenuState::Failed);
    Put(0x4004,5);
    Vector(category+0x50,items,5*0x30-1); Expect(host,MenuState::Failed);
    Vector(category+0x50,items,5*0x30);
    Vector(list,0x1000,129*0xB0); Expect(host,MenuState::Failed);
    Vector(list,0x1000,2*0xB0);
    host.structSize=offsetof(TsmHost,readablePtr); Expect(host,MenuState::Failed);
    host.structSize=sizeof host;
    host.readablePtr=nullptr; Expect(host,MenuState::Failed);
    host.readablePtr=Readable;
    ++image[0xA6120]; Expect(host,MenuState::Failed);
    --image[0xA6120];
    resetDuringRead=true;
    Expect(host,MenuState::Pending);
    Expect(host,MenuState::Verified);
}
