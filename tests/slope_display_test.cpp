#include "../src/ui/edge_slope_display.h"
#include <cassert>
#include <iostream>
using namespace ew::slope_preview;
int main() {
    auto up = Measure(0,30,0,100,42,0);
    auto down = Measure(100,42,0,0,30,0);
    auto flat = Measure(0,30,0,100,30,0);
    assert(SlopeLabel(up)==u8"+6.84\u00b0 / +12.00%");
    assert(SlopeLabel(down)==u8"-6.84\u00b0 / -12.00%");
    assert(SlopeLabel(flat)==u8"0.00\u00b0 / 0.00%");
    assert(RiseLabel(up)=="+12.00 m");
    assert(RiseLabel(down)=="-12.00 m");
    assert(SlopeLabel(Measure(0,0,0,0,10,0))=="N/A");
    assert(SignedValue(-0.0001)=="0.00");
    assert(EdgeLabel(0,1,up)==u8"P1 -> P2: +6.84\u00b0 / +12.00%");
    std::size_t next=99;
    assert(NextPoint(0,4,true,next) && next==1);
    assert(NextPoint(3,4,true,next) && next==0);
    assert(!NextPoint(3,4,false,next));
    assert(!NextPoint(0,1,true,next));
    assert(!NextPoint(1,2,true,next));
    assert(!NextPoint(4,4,true,next));
    assert(NextPoint(0,2,false,next) && next==1);
    std::cout << "15/15 display and edge cases PASS\n";
}
