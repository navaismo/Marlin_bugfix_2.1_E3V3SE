// GPL-3.0-or-later. Deterministic GPIO/clock test of the firmware implementation.
#include <cassert>
#include <cstdint>
#include <vector>
#include <cstdio>
#include <algorithm>
#include <random>
#include "../../Marlin/src/e3v3se/aura/PulseExecutor.h"
struct Event { uint64_t time; char signal; bool value; };
struct IO {
  static uint64_t now;
  static uint32_t clock_cost;
  static std::vector<Event> events;
  static uint32_t clock() { now+=clock_cost;return uint32_t(now); }
  static void step(bool v) { now += 12; events.push_back({now,'S',v}); }
  static void dir(bool v) { now += 12; events.push_back({now,'D',v}); }
};
uint64_t IO::now = 0;
uint32_t IO::clock_cost = 0;
std::vector<Event> IO::events;
using Executor = e3v3se::PulseExecutor<IO,144,144,3600,3600>;
int main() {
  // Deadline crosses between service() and prepare() clock reads. A pending
  // physical high must still return a retry, never permission for another rise.
  {
    IO::clock_cost=0;Executor e;
    auto w=e.prepare(true);IO::now+=w;assert(e.prepare(true)==0);e.rise();
    IO::now+=142;IO::clock_cost=1;
    assert(e.prepare(true)>0);
    IO::clock_cost=0;IO::now+=200;e.service();
  }

 for(auto cost : {0u,1u,12u,36u,72u,144u,900u}){
  IO::events.clear();IO::clock_cost=cost;
  Executor e;
  auto step = [&](bool dir) {
    for (unsigned n=0;;n++) {
      assert(n<20);
      e.service();
      const auto wait = e.prepare(dir);
      if (!wait) break;
      IO::now += wait;
    }
    e.rise();
  };
  // Back-to-back requests force every guard; GPIO stores themselves consume cycles.
  for (int i=0;i<20;i++) step(i&1);
  while (auto wait = e.next_edge()) { IO::now += wait; e.service(); }
  uint64_t last_rise=0,last_fall=0,last_dir=0;
  bool high=false,have_fall=false,have_dir=false;
  unsigned rising=0,falling=0;
  for (auto a: IO::events) {
    if (a.signal=='D') {
      assert(!high);
      if(have_fall) assert(a.time-last_fall>=3600);
      last_dir=a.time;have_dir=true;
    } else if(a.value) {
      assert(!high);
      if(have_fall) assert(a.time-last_fall>=144);
      assert(have_dir && a.time-last_dir>=3600);
      high=true;last_rise=a.time;rising++;
    } else {
      assert(high && a.time-last_rise>=144);
      high=false;last_fall=a.time;have_fall=true;falling++;
    }
  }
  assert(rising==20 && falling==20 && !high);
  printf("PASS pulse edges=%u size=%zu clock_cost=%u\n",rising,sizeof(e),cost);
 }
}
