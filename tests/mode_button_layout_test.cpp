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
    // Precision controls must fit as one minus / input / plus group at every width.
    unsigned stepChecks=0;
    auto stepCheck=[&](bool ok){assert(ok);++stepChecks;};
    using ew::ui_style_metrics::PrecisionStepLayout;
    using ew::ui_style_metrics::PrecisionStep;
    for(int w=1;w<=1000;++w)for(float preferred:{125.0f,171.0f,1000.0f}){
        const auto l=PrecisionStepLayout(static_cast<float>(w),preferred);
        stepCheck(l.button>0&&l.button<=24.0f&&l.input>0&&l.gap>=0&&l.gap<=4.0f);
        stepCheck(std::abs(2*(l.button+l.gap)+l.input-std::min(static_cast<float>(w),preferred))<0.001f);
        if(w>=171&&preferred>=171)stepCheck(l.input>=115.0f);
    }
    for(double step:{0.1,1.0}){
        for(int i=-1000;i<=1000;++i){
            const double x=i*step;
            const double up=PrecisionStep(x,step,1);
            const double down=PrecisionStep(x,step,-1);
            stepCheck(up==(i+1)*step&&down==(i-1)*step);
            stepCheck(PrecisionStep(up,step,-1)==x&&PrecisionStep(down,step,1)==x);
        }
        for(double x:{-123.456789,0.0123456789,3.456789,89.9999,1234.56789}){
            stepCheck(PrecisionStep(x,step,1)==x+step);
            stepCheck(PrecisionStep(x,step,-1)==x-step);
        }
        double x=0;
        for(int i=0;i<100;++i)x=PrecisionStep(x,step,1);
        for(int i=0;i<100;++i)x=PrecisionStep(x,step,-1);
        stepCheck(x==0.0);
        // Negative inputs remain available. Existing validators own domain rules.
        stepCheck(PrecisionStep(0.0,step,-1)==-step);
    }
    // Blueprint reference fields must leave space for the complete translated label.
    unsigned referenceChecks=0;
    auto referenceCheck=[&](bool ok){assert(ok);++referenceChecks;};
    using ew::ui_style_metrics::LabeledInputLayout;
    for(int w=1;w<=1000;++w)for(float label:{60.0f,180.0f,260.0f,400.0f,800.0f})for(float gap:{4.0f,8.0f}){
        const float available=static_cast<float>(w),preferred=available*0.65f;
        const auto row=LabeledInputLayout(available,preferred,label,gap,116.0f);
        referenceCheck(row.width>0&&row.width<=available);
        if(row.stacked){referenceCheck(row.width==available);referenceCheck(available-label-gap-1.0f<std::min(available,116.0f));}
        else{referenceCheck(row.width+label+gap<=available);referenceCheck(row.width<=std::max(1.0f,preferred));}
    }
    const auto russian=LabeledInputLayout(700,455,260,4,116);
    referenceCheck(!russian.stacked&&russian.width==435);
    const auto narrow=LabeledInputLayout(350,227,260,4,116);
    referenceCheck(narrow.stacked&&narrow.width==350);
    std::printf("blueprint_reference_layout: %u assertions passed\n",referenceChecks);
    std::printf("precision_step_controls: %u assertions passed\n",stepChecks);
    std::printf("ui_style_metrics: %u assertions passed\n",styleChecks);
    std::printf("mode_button_layout: %d assertions passed\n",checks);
}
