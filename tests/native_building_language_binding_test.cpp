#include "../src/runtime/native_building_language.h"
#include "tesmio_api.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
namespace {
using Init = void(*)(void*, char*, char*);
using Register = void(*)(void*, char*);
std::vector<unsigned char> image(0xa00000);
void* const game = image.data()+0x9e15a0;
int other = 0;
int patchCount = 0;
int initCalls = 0;
int regCalls = 0;
int checks = 0;
int failPatch = 0;
bool wrongSlot = false;
Init initHook = nullptr;
Register regHook = nullptr;
char* lastOriginalPath = nullptr;
char* lastPrimary = nullptr;
char* lastFallback = nullptr;
void* lastSelf = nullptr;
std::string registered;
std::vector<std::string> diagnostics;
void log(const char* fmt,...) {
    char text[1024]{};va_list args;va_start(args,fmt);std::vsnprintf(text,sizeof(text),fmt,args);va_end(args);
    diagnostics.emplace_back(text);
}
void check(bool pass) { ++checks; assert(pass); }
void initOriginal(void* self,char* primary,char* fallback) { ++initCalls; lastSelf=self; lastPrimary=primary; lastFallback=fallback; }
void registerOriginal(void* self,char* path) { ++regCalls; lastSelf=self; lastOriginalPath=path; registered=path?path:""; }
bool initSymbol(const char* symbol) { return std::strcmp(symbol,"?Initialize@C3D_LANGUAGE@@QEAAXPEAD0@Z")==0; }
void** slot(void* module,const char* engine,const char* symbol) {
    check(module==image.data() && std::strcmp(engine,"C3DDLL64.dll")==0);
    return reinterpret_cast<void**>(image.data()+(initSymbol(symbol)?0x8b1f08:wrongSlot?0x8b2700:0x8b26f8));
}
int patch(void* module,const char* engine,const char* symbol,void* replacement,void** original,const char*) {
    check(module==image.data() && std::strcmp(engine,"C3DDLL64.dll")==0);
    ++patchCount;
    if(patchCount==failPatch)return false;
    if(initSymbol(symbol)) { initHook=reinterpret_cast<Init>(replacement); *original=reinterpret_cast<void*>(initOriginal); }
    else { regHook=reinterpret_cast<Register>(replacement); *original=reinterpret_cast<void*>(registerOriginal); }
    return true;
}
void initialize(void* self,const char* name) {
    std::string primary(name), fallback("media_soviet/sovietEnglish.btf");
    int before=initCalls;
    initHook(self,primary.data(),fallback.data());
    check(initCalls==before+1 && lastSelf==self && lastPrimary==primary.data() && lastFallback==fallback.data());
}
void registration(void* self,const std::string& path,const std::string& expected,bool unchanged) {
    std::string input=path;
    int before=regCalls;
    regHook(self,input.data());
    check(regCalls==before+1 && lastSelf==self && registered==expected && input==path);
    if(unchanged)check(lastOriginalPath==input.data());
}
}
int main(int argc,char** argv) {
    TsmHost host{image.data(),image.data(),image.size(),slot,log,patch};
    check(!ew::InstallNativeBuildingLanguage(nullptr));
    wrongSlot=true; check(!ew::InstallNativeBuildingLanguage(&host) && patchCount==0); wrongSlot=false;
    if(argc>1) {
        failPatch=std::strcmp(argv[1],"first")==0?1:2;
        check(!ew::InstallNativeBuildingLanguage(&host) && patchCount==failPatch);
        if(failPatch==2) { check(initHook!=nullptr && regHook==nullptr); initialize(game,"sovietGerman.btf"); }
        else check(initHook==nullptr && regHook==nullptr);
        std::cout<<"Partial patch case PASS: "<<checks<<" checks\n"; return 0;
    }
    check(ew::InstallNativeBuildingLanguage(&host) && patchCount==2 && initHook && regHook);
    check(ew::InstallNativeBuildingLanguage(&host) && patchCount==2);
    const std::string prefix="media_soviet/workshop_wip/9100000015/earthworks_planning_91000000";
    for(auto id:{"12","13","14"}) {
        const auto base=prefix+id+"_native_";
        registration(game,base+"en.txt",base+"en.txt",true);
        initialize(game,"media_soviet/SOVIETGERMAN.BTF");
        registration(game,base+"en.txt",base+"de.txt",false);
        check(diagnostics.back().find(base+"de.txt")!=std::string::npos);
        const auto beforeOther=diagnostics.size();
        initialize(&other,"media_soviet/sovietRussian.btf");
        check(diagnostics.size()==beforeOther);
        registration(game,base+"en.txt",base+"de.txt",false);
        registration(&other,base+"en.txt",base+"en.txt",true);
        initialize(game,"media_soviet\\sovietRussian.btf");
        registration(game,base+"en.txt",base+"ru.txt",false);
        const auto beforeForeign=diagnostics.size();
        registration(game,"foreign_native_en.txt","foreign_native_en.txt",true);
        check(diagnostics.size()==beforeForeign);
        registration(game,base+"en.txt.bak",base+"en.txt.bak",true);
        initialize(game,"media_soviet/sovietFrench.btf");
        registration(game,base+"en.txt",base+"en.txt",true);
        initialize(game,"media_soviet/sovietEnglish.btf");
        registration(game,base+"en.txt",base+"en.txt",true);
    }
    regHook(game,nullptr); check(lastOriginalPath==nullptr);
    std::cout<<"Native binding mock PASS: "<<checks<<" checks, "<<initCalls<<" initializations, "<<regCalls<<" registrations\n";
}
