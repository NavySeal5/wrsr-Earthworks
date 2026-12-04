// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/productive_scheduler_frame.h"
#include "../src/core/optional_debug.h"
#include <cassert>
#include <limits>
#include <iostream>
#include <stdexcept>
unsigned checks=0;
void Check(bool ok){++checks;assert(ok);}
namespace ew { bool debug=false; bool BoundaryDebugEnabled() noexcept{return debug;} }
struct Host { unsigned emitted=0;void log(int){++emitted;} } testHost;
Host* host=&testHost;
int main(){
    using namespace ew::productive;
    double last=-1;Check(AdvanceClock(last,10)==0);Check(last==10);
    double legacyLast=10;legacyLast=10.25;Check(AdvanceClock(legacyLast,10.25)==0); // reproduces original start-time reset erasing Site A's elapsed time
    const auto elapsed=AdvanceClock(last,10.25);Check(elapsed==0.25);Check(last==10.25);
    // New Site 2 has just started/resumed, Site 1 was already working.
    const std::vector<uint64_t> activated{2,3};Check(SiteElapsed(activated,1,elapsed)==elapsed);Check(SiteElapsed(activated,2,elapsed)==0);Check(SiteElapsed(activated,3,elapsed)==0);
    Check(SiteElapsed({},2,AdvanceClock(last,10.5))==0.25);Check(AdvanceClock(last,10.5)==0);Check(AdvanceClock(last,9)==0);Check(AdvanceClock(last,11)==1);
    Check(AdvanceClock(last,std::numeric_limits<double>::quiet_NaN())==0);Check(AdvanceClock(last,12)==0);Check(AdvanceClock(last,12.5)==0.5);
    // Debug-off never evaluates logging arguments or optional measurement.
    int calls=0;EW_DEBUG_LOG(++calls);Check(calls==0);Check(host->emitted==0);
    ew::optional_debug::Run(false,[&]{++calls;throw std::runtime_error("disabled");});Check(calls==0);
    ew::debug=true;EW_DEBUG_LOG(++calls);Check(calls==1);Check(host->emitted==1);
    ew::optional_debug::Run(true,[&]{++calls;throw std::runtime_error("diagnostic fault");});Check(calls==2);
    // A runtime-dependent throw keeps the call expression reachable to MSVC /O2.
    volatile bool failArgument=true;
    EW_DEBUG_LOG(([&]()->int{if(failArgument)throw std::runtime_error("argument fault");return 0;})());Check(host->emitted==1);
    ew::debug=false;EW_DEBUG_LOG(++calls);Check(calls==2);Check(host->emitted==1);
    std::cout<<checks<<" scheduler clock and optional debug policy checks passed\n";
}
