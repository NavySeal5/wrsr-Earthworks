// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace ew::ui_layout {
inline constexpr int SiteDefaultWidth=500;
inline constexpr float SiteMinimumWidth=420.0f;
inline constexpr float SettingsMinimumWidth=440.0f;
// Automatic collapse is a rendering state, not a saved or manual preference.
inline bool PlacementCollapse(bool placementWindowVisible,bool ready,bool blueprintReference,bool hasPreview) noexcept {
    return placementWindowVisible&&ready&&blueprintReference&&hasPreview;
}
inline bool Collapsed(bool manual,bool placement) noexcept {return manual||placement;}
struct Window { int x=-1,y=-1,w=580,h=720; };
struct Layout {
    Window projects{-1,-1,580,728};
    Window editor{-1,-1,SiteDefaultWidth,894};
    Window dimensions{-1,-1,580,640};
    Window blueprints{-1,-1,620,820};
    Window section{-1,-1,720,820};
    Window settings{-1,-1,500,500};
    int pointHeight=190;
    std::array<int,3> columns{{230,84,172}};
};
inline bool operator==(const Window& a,const Window& b) noexcept {return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;}
inline bool operator==(const Layout& a,const Layout& b) noexcept {return a.projects==b.projects&&a.editor==b.editor&&a.dimensions==b.dimensions&&a.blueprints==b.blueprints&&a.section==b.section&&a.settings==b.settings&&a.pointHeight==b.pointHeight&&a.columns==b.columns;}
inline Layout Normalize(Layout l) noexcept {
    auto window=[](Window& w){w.x=std::clamp(w.x,-1,32768);w.y=std::clamp(w.y,-1,32768);w.w=std::clamp(w.w,1,32768);w.h=std::clamp(w.h,1,32768);};
    window(l.projects);window(l.editor);window(l.dimensions);window(l.blueprints);window(l.section);window(l.settings);l.pointHeight=std::clamp(l.pointHeight,80,1600);
    for(int& c:l.columns)c=std::clamp(c,1,32768);
    return l;
}
struct Rect {float x,y,w,h;};
inline Rect Fit(Window w,float sw,float sh,bool project,bool minimized=false,float nonProjectMinWidth=550.0f) noexcept {
    const float maxW=std::max(1.0f,sw-24.0f),maxH=std::max(1.0f,sh-82.0f);
    const float minW=std::min(project?560.0f:nonProjectMinWidth,maxW),minH=std::min(300.0f,maxH);
    const float width=std::clamp(static_cast<float>(w.w),minW,maxW);
    const float height=minimized?std::min(project?58.0f:52.0f,maxH):std::clamp(static_cast<float>(w.h),minH,maxH);
    const float x=w.x<0?(project?sw-width-20.0f:72.0f):static_cast<float>(w.x);
    const float y=w.y<0?155.0f:static_cast<float>(w.y);
    return {std::clamp(x,12.0f,std::max(12.0f,sw-width-12.0f)),std::clamp(y,70.0f,std::max(70.0f,sh-height-12.0f)),width,height};
}
// Keep the full-size window origin during automatic collapse. Do not change the stored size.
inline Rect FitPlacement(Window w,float sw,float sh,bool project,bool manual,bool placement,float minWidth=550.0f) noexcept {
    auto rect=Fit(w,sw,sh,project,manual,minWidth);
    if(placement&&!manual)rect.h=std::min(rect.h,project?58.0f:52.0f);
    return rect;
}
inline Window Move(Rect start,float dx,float dy,float sw,float sh,Window desired) noexcept {
    desired.x=static_cast<int>(std::lround(std::clamp(start.x+dx,12.0f,std::max(12.0f,sw-start.w-12.0f))));
    desired.y=static_cast<int>(std::lround(std::clamp(start.y+dy,70.0f,std::max(70.0f,sh-start.h-12.0f))));return desired;
}
inline int ResizePointTable(int height,float dy) noexcept {return std::clamp(height+static_cast<int>(std::lround(std::clamp(dy,-1600.0f,1600.0f))),80,1600);}
inline Window ResizeLeft(Rect start,float dx,float dy,float sw,float sh,bool project,float minimumWidth=0.0f) noexcept {
    const float right=std::min(start.x+start.w,sw-12.0f);
    const float minW=std::min(minimumWidth>0.0f?minimumWidth:(project?560.0f:550.0f),std::max(1.0f,right-12.0f));
    const float minH=std::min(300.0f,std::max(1.0f,sh-start.y-12.0f));
    const float left=std::clamp(start.x+dx,12.0f,std::max(12.0f,right-minW));
    const float height=std::clamp(start.h+dy,minH,std::max(minH,sh-start.y-12.0f));
    const int x=static_cast<int>(std::lround(left));
    return {x,static_cast<int>(std::lround(start.y)),std::max(1,static_cast<int>(std::lround(right))-x),static_cast<int>(std::lround(height))};
}
// Site editor: keep its left/top edge fixed when dragging the bottom-right grip.
inline Window ResizeRight(Rect start,float dx,float dy,float sw,float sh,float minWidth=550.0f) noexcept {
    const float maxW=std::max(1.0f,sw-start.x-12.0f),maxH=std::max(1.0f,sh-start.y-12.0f);
    const float width=std::clamp(start.w+dx,std::min(minWidth,maxW),maxW);
    const float height=std::clamp(start.h+dy,std::min(300.0f,maxH),maxH);
    return {static_cast<int>(std::lround(start.x)),static_cast<int>(std::lround(start.y)),
        static_cast<int>(std::lround(width)),static_cast<int>(std::lround(height))};
}

}
