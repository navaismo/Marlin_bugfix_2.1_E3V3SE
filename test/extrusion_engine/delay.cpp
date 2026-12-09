// GPL-3.0-or-later. Delay guard and history continuity tests.
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../../Marlin/src/e3v3se/aura/PositionDelay.h"
int main(){
 for(unsigned delay=0;delay<104;delay++){
  e3v3se::PositionDelay<104> d;d.fill(12.0f);
  float oracle[104];for(auto &v:oracle)v=12.0f;
  for(unsigned n=0;n<10000;n++){
   unsigned i=n%104;float v=std::sin(n*.1f);
   oracle[i]=v;unsigned j=(i+104-delay)%104;
   assert(d.sample(v,i,delay)==oracle[j]);
   if(n%137==0){d.offset(4.0f);for(auto &p:oracle)p+=4.0f;}
   if(n%199==0){d.fill(v);for(auto &p:oracle)p=v;}
  }
 }
 puts("PASS 1040000 delay samples, ring wrap, rebase and pause/refill");
}
