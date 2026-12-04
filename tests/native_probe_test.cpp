// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/native_probe.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace ew::native_probe;
int main(){
 Samples a{},b{},c{};int n=0;
 auto test=[&](bool ok){assert(ok);++n;};
 auto r=Analyze(a,b,c);test(r.valid);test(!Suspicious(r));test(r.center==0);test(r.noise==0);
 c.value[Center]=.05f;r=Analyze(a,b,c);test(r.center>.049);test(r.otherVertex==0);test(!Suspicious(r));
 c.value[Center]=-.05f;r=Analyze(a,b,c);test(r.center<-.049);test(!Suspicious(r));
 c.value[Center+1]=.03f;r=Analyze(a,b,c);test(r.interpolated>.029);test(!Suspicious(r));
 c.value[Center+2]=.04f;r=Analyze(a,b,c);test(r.otherVertex>.039);test(Suspicious(r));
 c={};c.value[0]=.03f;r=Analyze(a,b,c);test(r.outer>.029);test(Suspicious(r));
 c={};b.value[Center]=.03f;r=Analyze(a,b,c);test(r.noise>.029);test(Suspicious(r));
 b={};c.value[0]=std::numeric_limits<float>::quiet_NaN();test(!Analyze(a,b,c).valid);test(Suspicious(Analyze(a,b,c)));
 c={};c.value[Center+2]=.01f;r=Analyze(a,b,c);test(!Suspicious(r));
 c={};c.value[Center+Side]=.05f;r=Analyze(a,b,c);test(r.interpolated>.049);test(r.otherVertex==0);test(!Suspicious(r));
 std::printf("%d/%d native probe checks PASS\n",n,n);
}
