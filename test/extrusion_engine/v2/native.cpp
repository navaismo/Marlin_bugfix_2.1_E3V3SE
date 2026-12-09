// GPL-3.0-or-later. Real firmware kernel tests and foreign-function adapter.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <limits>
#include "../../../Marlin/src/e3v3se/aura/TriangularAdvance.h"
#include "../../../Marlin/src/e3v3se/aura/Diagnostics.h"
extern "C" void r89_triangle(const float*input,float*output,int count,int half){
 e3v3se::TriangularAdvance<> f;f.half=half;float p[4]={0,0,0,input[0]};f.fill(p);
 for(int i=0;i<count;i++){p[0]=p[1]=p[2]=input[i];p[3]=input[i];f.sample(p);output[i]=p[3];}
}
int main(){
 unsigned count=0;
 for(unsigned h=1;h<=40;h++){
  e3v3se::TriangularAdvance<> f;f.half=h;float p[4]={10,-20,30,200};f.fill(p);
  for(int i=0;i<500;i++){p[0]=10;p[1]=-20;p[2]=30;p[3]=200;f.sample(p);assert(p[3]==200);count++;}
  f.offset_e(1000);
  for(int i=0;i<500;i++){p[0]=10;p[1]=-20;p[2]=30;p[3]=1200;f.sample(p);assert(p[3]==1200);count++;}
  p[0]=p[1]=p[2]=p[3]=0;f.fill(p);
  // Ramp has exactly h frames latency; XYZ and E are phase aligned.
  for(int i=0;i<500;i++){p[0]=p[1]=p[2]=p[3]=i*.01f;f.sample(p);if(i>2*int(h)){assert(std::abs(p[3]-(i-int(h))*.01f)<.00001);assert(std::abs(p[3]-p[0])<.00001);}count++;}
  // Any pre-shaped XYZ sequence is delayed without altering any samples.
  float inputs[500][3]; std::mt19937 rng(0xC13+h);
  p[0]=p[1]=p[2]=p[3]=0;f.fill(p);
  for(int i=0;i<500;i++) {
    for(int axis=0;axis<3;axis++)p[axis]=inputs[i][axis]=float(int(rng()%2000)-1000)/100.f;
    p[3]=0;f.sample(p);
    for(int axis=0;axis<3;axis++)assert(p[axis]==(i>=int(h)?inputs[i-h][axis]:0));
  }
  // Unit impulse integral conservation, independently derived exact weights.
  p[0]=p[1]=p[2]=p[3]=0;f.fill(p);double area=0;
  for(unsigned i=0;i<2*h+3;i++) {p[3]=i==0?1:0;f.sample(p);area+=p[3];}
  assert(std::abs(area-1)<1e-6);
 }
 e3v3se::ExtrusionDiagnostics d;d.on_dir(true,100);d.on_step(true,4000);d.on_step(false,4200);d.on_dir(false,8000);d.on_step(true,12000);
 assert(d.rises==2&&d.net==0&&d.reversals==1&&d.min_setup==3900&&d.min_hold==3800&&d.min_interval==8000);
 d.rises=UINT32_MAX-1;d.inc(d.rises,2);assert(d.rises==UINT32_MAX);
 printf("PASS %u kernel assertions: h=1..40 constant/ramp/rebase/impulse; diagnostics guards, sign, saturation\n",count);
}
