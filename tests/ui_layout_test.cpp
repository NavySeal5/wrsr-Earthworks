// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/ui_layout.h"
#include <cassert>
#include <cstdio>
using namespace ew::ui_layout;
int main(){
    const Layout defaults{};
    int checks=0;
    auto check=[&](bool ok){++checks;assert(ok);};
    check(Normalize(defaults)==defaults);
    check(defaults.columns[0]==230&&defaults.columns[1]==84&&defaults.columns[2]==172);
    const auto editor=Fit(defaults.editor,2560,1440,false);
    const auto projects=Fit(defaults.projects,2560,1440,true);
    check(editor.x==72&&editor.y==155&&editor.w==580&&editor.h==894);
    check(projects.x==1960&&projects.y==155&&projects.w==580&&projects.h==728);
    Window placed{900,200,700,600};
    const auto start=Fit(placed,2560,1440,false);
    auto grown=ResizeLeft(start,-250,130,2560,1440,false);
    check(grown.x==650&&grown.y==200&&grown.w==950&&grown.h==730);
    check(grown.x+grown.w==placed.x+placed.w);
    auto shrunk=ResizeLeft(start,999,-999,2560,1440,false);
    check(shrunk.w==550&&shrunk.h==300&&shrunk.x+shrunk.w==1600);
    auto limits=ResizeLeft(start,-9999,9999,2560,1440,false);
    check(limits.x==12&&limits.w==1588&&limits.h==1228&&limits.y==200);
    const auto rightGrown=ResizeRight(start,250,130,2560,1440);
    check(rightGrown.x==900&&rightGrown.y==200&&rightGrown.w==950&&rightGrown.h==730);
    const auto rightShrunk=ResizeRight(start,-999,-999,2560,1440);
    check(rightShrunk.x==900&&rightShrunk.y==200&&rightShrunk.w==550&&rightShrunk.h==300);
    const auto rightLimits=ResizeRight(start,9999,9999,2560,1440);
    check(rightLimits.x==900&&rightLimits.y==200&&rightLimits.w==1648&&rightLimits.h==1228);
    const auto unchangedRight=ResizeRight(start,0,0,2560,1440);
    check(unchangedRight==placed);
    auto moved=Move(start,100,50,2560,1440,placed);
    check(moved.x==1000&&moved.y==250&&moved.w==700&&moved.h==600);
    auto constrained=Move(start,5000,5000,2560,1440,placed);
    check(constrained.x==1848&&constrained.y==828);
    const Window large{1000,400,1700,1100};
    const auto small=Fit(large,1280,720,false);
    check(small.x==12&&small.y==70&&small.w==1256&&small.h==638);
    check(large.x==1000&&large.w==1700&&large.h==1100); // fitting doesn't rewrite saved layout
    const auto back=Fit(large,3840,2160,false);
    check(back.x==1000&&back.y==400&&back.w==1700&&back.h==1100);
    const auto minimized=Fit(placed,2560,1440,false,true);
    check(minimized.w==700&&minimized.h==52&&placed.h==600);
    const auto projectMin=Fit(defaults.projects,2560,1440,true,true);
    check(projectMin.h==58&&projectMin.w==580);
    check(Fit(placed,2560,1440,false).h==600);
    check(ResizePointTable(190,123)==313);
    check(ResizePointTable(190,-1000)==80);
    check(ResizePointTable(190,2000)==1600);
    Layout changed=defaults;changed.editor=grown;changed.pointHeight=ResizePointTable(defaults.pointHeight,80);changed.columns[0]=400;changed.columns[2]=250;
    check(!(changed==defaults));check(changed.projects==defaults.projects);check(changed.columns[1]==defaults.columns[1]);
    check(Normalize(changed)==changed);
    check(changed.editor.w==950&&changed.pointHeight==270);
    changed.pointHeight=-42;changed.columns={-10,9999,112};changed.editor.w=-10;changed.editor.x=-999;
    auto normalized=Normalize(changed);
    check(normalized.pointHeight==80&&normalized.columns[0]==1&&normalized.columns[1]==9999&&normalized.columns[2]==112);
    check(normalized.editor.x==-1&&normalized.editor.w==1);
    check(Normalize(normalized)==normalized);
    for(int w:{800,1280,1920,2560,3840})for(int h:{600,720,1080,1440,2160})for(bool project:{false,true}){
        const auto f=Fit(large,static_cast<float>(w),static_cast<float>(h),project);
        check(f.x>=12&&f.y>=70&&f.x+f.w<=static_cast<float>(w)-12&&f.y+f.h<=static_cast<float>(h)-12);
        const auto next=ResizeLeft(f,-200,180,static_cast<float>(w),static_cast<float>(h),project);
        const auto fitted=Fit(next,static_cast<float>(w),static_cast<float>(h),project);
        check(next.x+next.w==static_cast<int>(std::lround(f.x+f.w)));
        check(fitted.x>=12&&fitted.y>=70&&fitted.x+fitted.w<=static_cast<float>(w)-12&&fitted.y+fitted.h<=static_cast<float>(h)-12);
    }
    for(int w:{800,1280,1920,2560,3840})for(int h:{600,720,1080,1440,2160}){
        const auto f=Fit(large,static_cast<float>(w),static_cast<float>(h),false);
        const auto next=ResizeRight(f,200,180,static_cast<float>(w),static_cast<float>(h));
        const auto fitted=Fit(next,static_cast<float>(w),static_cast<float>(h),false);
        check(next.x==static_cast<int>(std::lround(f.x))&&next.y==static_cast<int>(std::lround(f.y)));
        check(fitted.x>=12&&fitted.y>=70&&fitted.x+fitted.w<=static_cast<float>(w)-12&&fitted.y+fitted.h<=static_cast<float>(h)-12);
    }
    Layout dim=defaults;dim.dimensions={700,155,720,680};check(!(dim==defaults));
    check(dim.editor==defaults.editor&&dim.projects==defaults.projects&&dim.columns==defaults.columns);
    check(Normalize(dim)==dim);const auto fitDim=Fit(dim.dimensions,2560,1440,false);
    check(fitDim.x==700&&fitDim.w==720&&fitDim.h==680);
    dim.dimensions=ResizeRight(fitDim,100,150,2560,1440);check(dim.dimensions.x==700&&dim.dimensions.w==820&&dim.dimensions.h==830);
    dim.dimensions.x=-999;dim.dimensions.h=-2;const auto normDim=Normalize(dim);check(normDim.dimensions.x==-1&&normDim.dimensions.h==1);
    check(Normalize(normDim)==normDim);check(normDim.editor==defaults.editor);
    Layout library=defaults;library.blueprints={420,155,720,780};check(!(library==defaults));
    check(library.dimensions==defaults.dimensions&&library.editor==defaults.editor&&library.projects==defaults.projects&&library.columns==defaults.columns);
    check(Normalize(library)==library);const auto fitLibrary=Fit(library.blueprints,2560,1440,false);
    check(fitLibrary.x==420&&fitLibrary.w==720&&fitLibrary.h==780);
    library.blueprints=ResizeRight(fitLibrary,100,150,2560,1440);check(library.blueprints.x==420&&library.blueprints.w==820&&library.blueprints.h==930);
    library.blueprints.x=-999;library.blueprints.h=-2;const auto normLibrary=Normalize(library);check(normLibrary.blueprints.x==-1&&normLibrary.blueprints.h==1);
    check(Normalize(normLibrary)==normLibrary);check(normLibrary.dimensions==defaults.dimensions);
    Layout section=defaults;section.section={420,155,720,820};check(!(section==defaults));check(Normalize(section)==section);check(section.blueprints==defaults.blueprints&&section.editor==defaults.editor);const auto fitSection=Fit(section.section,2560,1440,false);check(fitSection.x==420&&fitSection.w==720&&fitSection.h==820);section.section=ResizeRight(fitSection,100,150,2560,1440);check(section.section.w==820&&section.section.h==970);section.section.x=-999;check(Normalize(section).section.x==-1);
    std::printf("UI layout: %d checks PASS\n",checks);
}
