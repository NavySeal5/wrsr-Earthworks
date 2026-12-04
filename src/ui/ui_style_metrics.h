// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
namespace ew::ui_style_metrics {
inline float InfoDiameter(float fontSize) noexcept {return std::max(1.0f,std::round(fontSize*0.90f));}
inline float WarningDiameter(float fontSize) noexcept {return InfoDiameter(fontSize)*1.25f;}
inline float ModeHeight(float fontSize) noexcept {return std::max(32.0f,fontSize+16.0f);}
inline constexpr float ModeGap=4.0f;
struct StepLayout {float button,input,gap;};
inline StepLayout PrecisionStepLayout(float available,float preferred) noexcept {
    const float width=std::max(1.0f,std::min(available,preferred));
    const float button=std::min(24.0f,width*0.25f);
    const float gap=std::min(4.0f,width*0.0625f);
    return {button,width-2.0f*(button+gap),gap};
}
// Keep exact typed offsets; correct only floating-point noise around step-grid values.
// In particular, returning to zero must restore the standard edge transition.
inline double PrecisionStep(double value,double step,int direction) noexcept {
    const double units=value/step;
    if(std::isfinite(units)&&std::abs(units)<1.0e12){
        const double nearest=std::round(units);
        if(std::abs(units-nearest)<=4.0*std::numeric_limits<double>::epsilon()*std::max(1.0,std::abs(units)))
            return (nearest+direction)*step;
    }
    return value+direction*step;
}
// Reserve the measured translated label width before choosing a numeric input width.
// A stacked label uses the full row when the label and a readable input cannot fit.
struct LabeledInput {float width;bool stacked;};
inline LabeledInput LabeledInputLayout(float available,float preferred,float labelWidth,float spacing,float minimum) noexcept {
    available=std::max(1.0f,available);
    preferred=std::max(1.0f,std::min(available,preferred));
    const float room=available-std::max(0.0f,labelWidth)-std::max(0.0f,spacing)-1.0f;
    if(room<std::min(available,std::max(1.0f,minimum)))return {available,true};
    return {std::min(preferred,room),false};
}
struct HelpPlacement {float centerY,slotHeight;};
inline HelpPlacement PlaceHelp(float cursorY,float previousMinY,float previousMaxY,float diameter,bool sameLine) noexcept {
    return sameLine?HelpPlacement{(previousMinY+previousMaxY)*0.5f,std::max(diameter,previousMaxY-cursorY)}:
        HelpPlacement{cursorY+diameter*0.5f,diameter};
}
}
