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
    const auto editor=Fit(defaults.editor,2560,1440,false,false,SiteMinimumWidth);
    const auto projects=Fit(defaults.projects,2560,1440,true);
    check(editor.x==72&&editor.y==155&&editor.w==500&&editor.h==894);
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
    check(SiteDefaultWidth==500&&SiteMinimumWidth==420.0f);
    check(Fit(Window{72,155,580,894},2560,1440,false,false,SiteMinimumWidth).w==580); // preserve saved sizes
    check(Fit(Window{72,155,400,894},2560,1440,false,false,SiteMinimumWidth).w==420);
    check(Fit(Window{72,155,400,894},2560,1440,false).w==550); // other panels unchanged
    const auto compact=ResizeRight(editor,-1000,0,2560,1440,SiteMinimumWidth);
    check(compact.w==420&&compact.x==72&&compact.y==155&&compact.h==894);
    check(Fit(compact,2560,1440,false,false,SiteMinimumWidth).w==420);
    check(Fit(compact,2560,1440,false,true,SiteMinimumWidth).w==420);
    check(ResizeRight(Fit(compact,2560,1440,false,false,SiteMinimumWidth),80,0,2560,1440,SiteMinimumWidth).w==500);
    for(int sw:{400,444,800,1280,1920,2560,3840})for(int sh:{600,720,1080,1440,2160})for(int desired:{1,419,420,500,580,1100}){
        const Window saved{72,155,desired,894};
        const auto f=Fit(saved,float(sw),float(sh),false,false,SiteMinimumWidth);
        check(f.w>=std::min(SiteMinimumWidth,float(sw-24))&&f.x+f.w<=sw-12);
        check(f.y+f.h<=sh-12);
        const auto next=ResizeRight(f,-2000,0,float(sw),float(sh),SiteMinimumWidth);
        const auto after=Fit(next,float(sw),float(sh),false,false,SiteMinimumWidth);
        check(next.x==int(f.x)&&next.y==int(f.y));
        check(after.w==std::min(SiteMinimumWidth,float(sw-24))&&after.x+after.w<=sw-12);
        check(saved.w==desired);
    }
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
    check(defaults.settings.w==500&&defaults.settings.h==500);
    check(SettingsMinimumWidth==440.0f);
    for(int sw:{400,464,800,1280,1920,2560,3840})for(int sh:{360,600,720,1080,1440,2160}){
        const Window saved{1000,400,500,500};
        const auto f=Fit(saved,float(sw),float(sh),false,false,SettingsMinimumWidth);
        check(f.w>=std::min(SettingsMinimumWidth,float(sw-24))&&f.h>=std::min(300.0f,float(sh-82)));
        const auto tiny=ResizeLeft(f,10000,-10000,float(sw),float(sh),true,SettingsMinimumWidth);
        const auto fitted=Fit(tiny,float(sw),float(sh),false,false,SettingsMinimumWidth);
        check(tiny.x+tiny.w==int(f.x+f.w));
        check(fitted.w==std::min(SettingsMinimumWidth,float(sw-24)));
        check(fitted.h>=std::min(300.0f,float(sh-82)));
        check(fitted.x>=12&&fitted.y>=70&&fitted.x+fitted.w<=sw-12&&fitted.y+fitted.h<=sh-12);
        const auto expanded=ResizeLeft(f,-10000,10000,float(sw),float(sh),true,SettingsMinimumWidth);
        check(expanded.x+expanded.w==int(f.x+f.w)&&expanded.y==int(f.y));
        for(bool project:{false,true})for(bool manual:{false,true}){
            const auto prior=Fit(saved,float(sw),float(sh),project,manual,SettingsMinimumWidth);
            const auto active=FitPlacement(saved,float(sw),float(sh),project,manual,true,SettingsMinimumWidth);
            const auto restored=FitPlacement(saved,float(sw),float(sh),project,manual,false,SettingsMinimumWidth);
            check(active.x==prior.x&&active.y==prior.y&&active.w==prior.w);
            check(active.h==std::min(prior.h,project?58.0f:52.0f));
            check(restored.x==prior.x&&restored.y==prior.y&&restored.w==prior.w&&restored.h==prior.h);
            check(saved.x==1000&&saved.y==400&&saved.w==500&&saved.h==500);
        }
    }
    for(bool open:{false,true})for(bool ready:{false,true})for(bool reference:{false,true})for(bool preview:{false,true}){
        const bool active=PlacementCollapse(open,ready,reference,preview);
        check(active==(open&&ready&&reference&&preview));
        check(Collapsed(false,active)==active&&Collapsed(true,active));
    }
    Layout settings=defaults;settings.settings={800,120,600,400};
    check(!(settings==defaults)&&Normalize(settings)==settings&&settings.editor==defaults.editor);
    settings.settings.x=-999;settings.settings.h=-100;check(Normalize(settings).settings.x==-1&&Normalize(settings).settings.h==1);
    std::printf("UI layout: %d checks PASS\n",checks);
}
