#include "../src/ui/edge_slope.h"
#include <cassert>
#include <cmath>
#include <limits>
#include <iostream>
using ew::slope_preview::Measure;
static bool near(double a,double b,double tol=1e-8){return std::abs(a-b)<tol;}
int main(){
 auto a=Measure(0,30,0,100,42,0);
 assert(a.valid && near(a.horizontalMeters,100) && near(a.riseMeters,12) && near(a.percent,12) && near(a.degrees,6.84277341263));
 auto b=Measure(100,42,0,0,30,0);
 assert(b.valid && near(b.percent,-12) && near(b.degrees,-a.degrees));
 auto c=Measure(0,0,0,60,12,80);
 assert(c.valid && near(c.horizontalMeters,100) && near(c.percent,12));
 auto d=Measure(0,10,0,100,10,0);
 assert(d.valid && near(d.percent,0) && near(d.degrees,0));
 auto e=Measure(0,0,0,100,100*std::tan(12/57.29577951308232),0);
 assert(e.valid && near(e.degrees,12) && near(e.percent,21.255656167));
 assert(!Measure(0,0,0,0,5,0).valid);
 assert(!Measure(0,0,0,0,0,0).valid);
 assert(!Measure(0,0,0,std::numeric_limits<double>::quiet_NaN(),0,1).valid);
 assert(!Measure(0,0,0,1,std::numeric_limits<double>::infinity(),1).valid);
 auto f=Measure(-8000,13,-2000,-7900,25,-2000);
 assert(f.valid && near(f.percent,12));
 std::cout << "10/10 cases PASS\n";
}
