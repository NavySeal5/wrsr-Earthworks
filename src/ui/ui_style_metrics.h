// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
namespace ew::ui_style_metrics {
inline float InfoDiameter(float fontSize) noexcept {return std::max(1.0f,std::round(fontSize*0.90f));}
inline float WarningDiameter(float fontSize) noexcept {return InfoDiameter(fontSize)*1.25f;}
inline float ModeHeight(float fontSize) noexcept {return std::max(32.0f,fontSize+16.0f);}
inline constexpr float ModeGap=4.0f;
struct HelpPlacement {float centerY,slotHeight;};
inline HelpPlacement PlaceHelp(float cursorY,float previousMinY,float previousMaxY,float diameter,bool sameLine) noexcept {
    return sameLine?HelpPlacement{(previousMinY+previousMaxY)*0.5f,std::max(diameter,previousMaxY-cursorY)}:
        HelpPlacement{cursorY+diameter*0.5f,diameter};
}
}
