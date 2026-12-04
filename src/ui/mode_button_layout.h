// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
namespace ew::mode_button_layout {
struct Layout { int columns; float width; };
// Prefer a complete row, or balanced rows of equal-width controls.
inline Layout Calculate(float available,float gap,float minimum,int count) noexcept {
    available=std::max(1.0f,available);
    gap=std::max(0.0f,gap);
    minimum=std::max(1.0f,minimum);
    for(int columns=std::max(1,count);columns>1;--columns) {
        if(count%columns==0&&available>=columns*minimum+(columns-1)*gap)
            return {columns,(available-(columns-1)*gap)/columns};
    }
    return {1,available};
}
}
