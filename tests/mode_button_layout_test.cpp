// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ui/mode_button_layout.h"
#include "../src/ui/ui_style_metrics.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
    using ew::mode_button_layout::Calculate;
    int checks=0;
    auto verify=[&](float available,float gap,float min,int n,int expected){
        const auto result=Calculate(available,gap,min,n);
        assert(result.columns==expected);++checks;
        assert(result.width>0);++checks;
        assert(std::abs(result.columns*result.width+(result.columns-1)*gap-std::max(1.0f,available))<0.01f);++checks;
        if(result.columns>1){assert(result.width>=min);++checks;}
        assert(n%result.columns==0);++checks;
    };
    verify(450,8,90,3,3);verify(286,8,90,3,3);verify(285,8,90,3,1);
    verify(450,8,150,2,2);verify(307,8,150,2,1);verify(308,8,150,2,2);
    verify(430,8,80,4,4);verify(250,8,80,4,2);verify(160,8,80,4,1);
    verify(0,8,150,2,1);verify(200,8,250,3,1);verify(500,8,190,2,2);
    // Dense width sweep: each group occupies the available row without gaps at the end.
    for(int n=2;n<=4;++n)for(int w=1;w<=1000;++w){
        const auto l=Calculate(float(w),8,115,n);
        assert(l.columns>=1&&l.columns<=n&&n%l.columns==0);++checks;
        assert(std::abs(l.width*l.columns+8*(l.columns-1)-w)<0.01f);++checks;
        if(l.columns>1){assert(l.width>=115);++checks;}
        assert(l.width>0);++checks;
    }
    // Geometry only; actual drawing and glyphs require the in-game check.
    unsigned styleChecks=0;
    for(int f=12;f<=32;++f){
        const float font=static_cast<float>(f);
        const float d=ew::ui_style_metrics::InfoDiameter(font);
        assert(d>0&&d<=font);++styleChecks;
        assert(ew::ui_style_metrics::WarningDiameter(font)==d*1.25f);++styleChecks;
        assert(ew::ui_style_metrics::ModeHeight(font)>=font+16.0f);++styleChecks;
        for(int h=f;h<=f+24;h+=4){
            const auto body=ew::ui_style_metrics::PlaceHelp(100,103,103+static_cast<float>(h),d,true);
            assert(body.centerY==103+static_cast<float>(h)*0.5f);++styleChecks;
            assert(body.slotHeight>=d);++styleChecks;
            const auto header=ew::ui_style_metrics::PlaceHelp(100,0,0,d,false);
            assert(header.centerY==100+d*0.5f&&header.slotHeight==d);++styleChecks;
        }
        const auto row=Calculate(600,ew::ui_style_metrics::ModeGap,100,4);
        assert(row.columns==4&&std::abs(row.width*4+3*ew::ui_style_metrics::ModeGap-600)<0.01f);++styleChecks;
    }
    std::printf("ui_style_metrics: %u assertions passed\n",styleChecks);
    std::printf("mode_button_layout: %d assertions passed\n",checks);
}
