// GPL-3.0-or-later. Native hardware/type shims; real ISR functions are extracted by run.py.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <random>
#include <climits>
#include <cmath>
using hal_timer_t=uint32_t;
enum AxisEnum { X_AXIS,Y_AXIS,Z_AXIS,E_AXIS };
struct AxisBits {
  union { uint8_t bits;struct {uint8_t x:1,y:1,z:1,e:1;};struct {uint8_t X:1,Y:1,Z:1,E:1;}; };
  AxisBits(uint8_t n=0):bits(n){}
  operator bool()const{return bits;}
  bool operator!=(AxisBits a)const{return bits!=a.bits;}
  AxisBits operator&(AxisBits a)const{return bits&a.bits;}
  AxisBits operator|(AxisBits a)const{return bits|a.bits;}
  AxisBits operator^(AxisBits a)const{return bits^a.bits;}
  AxisBits operator~()const{return uint8_t(~bits);}
  struct Proxy{AxisBits& b;int a;operator bool()const{return b.bits>>a&1;}void operator=(bool v){b.bits=(b.bits&~(1<<a))|(int(v)<<a);}};
  Proxy operator[](int a){return {*this,a};}
  void reset(){bits=0;}void set(AxisEnum a){bits|=1<<a;}void clear(AxisEnum a){bits&=~(1<<a);}bool test(AxisEnum a)const{return bits>>a&1;}
};
using AxisFlags=AxisBits;
template<class T>struct Values {
 union{struct{T x,y,z,e;};struct{T X,Y,Z,E;};T data[4];};
 T &operator[](int a){return data[a];}const T &operator[](int a)const{return data[a];}
 Values&operator=(T v){for(auto &a:data)a=v;return *this;}
 Values&operator+=(T v){for(auto &a:data)a+=v;return *this;}
 Values&operator+=(Values v){for(int a=0;a<4;a++)data[a]+=v[a];return *this;}
 Values&operator-=(T v){for(auto &a:data)a-=v;return *this;}
 void reset(){*this=0;}T small()const{return *std::min_element(data,data+4);}
 Values<uint32_t> asUInt32()const{Values<uint32_t>v{};for(int a=0;a<4;a++)v[a]=data[a];return v;}
};
template<class T>using XYZEval=Values<T>;
using xyze_uint_t=Values<uint16_t>;
using xyze_ulong_t=Values<uint32_t>;
template<int N>struct Flags{unsigned bits;bool operator[](int n)const{return bits>>n&1;}};
#define FORCE_INLINE inline
#define TEST32(X,N) ((X)>>(N)&1)
#define POW(A,B) (uint32_t(1)<<(B))
#define STRINGIFY(X) #X
#define _MIN(A,B) ((A)<(B)?(A):(B))
#define NOMORE(A,B) (A=std::min(A,B))
#define NOLESS(A,B) (A=std::max(A,B))
#define LOGICAL_AXIS_LIST_1(V) V,V,V,V
#define LOGICAL_AXIS_CALL(M) M(X_AXIS);M(Y_AXIS);M(Z_AXIS);M(E_AXIS)
#define LOGICAL_AXIS_MAP(M) M(X) M(Y) M(Z) M(E)
#define MAIN_AXIS_MAP(M) M(X) M(Y) M(Z)
#define LOGICAL_AXIS_ANY(E,X,Y,Z,...) ((E)||(X)||(Y)||(Z))
#define _AXIS(A) A##_AXIS
#define _STEP_STATE(A) STEP_STATE_##A
#define _APPLY_STEP(A,V,Q) A##_APPLY_STEP(V,Q)
#define ENABLED(N) (N)
#define DISABLED(N) (!(N))
#define TERN0(C,...) TERN(C,(__VA_ARGS__),false)
#define TERN_0(...)
#define TERN_1(...) __VA_ARGS__
#define TERN_PICK(C,...) TERN_##C(__VA_ARGS__)
#define TERN_(C,...) TERN_PICK(C,__VA_ARGS__)
#define TERN_A_0(A,B) B
#define TERN_A_1(A,B) A
#define TERN_SEL(C,A,B) TERN_A_##C(A,B)
#define TERN(C,A,B) TERN_SEL(C,A,B)
#define TERF(C,M) TERN(C,M,NOOP)
#define NOOP(...) (void)0
#define ANY(A,B) ((A)||(B))
#define HAS_STANDARD_MOTION 1
#define FT_MOTION 1
#define EXPERIMENTAL_EXTRUDER_ENGINE 1
#define HAS_EXTRUDERS 1
#define HAS_X_STEP 1
#define HAS_Y_STEP 1
#define HAS_Z_STEP 1
#define HAS_E0_STEP 1
#define HAS_ZV_SHAPING 0
#define RESONANCE_TEST 0
#define NO_STANDARD_MOTION 0
#define LIN_ADVANCE 0
#define SMOOTH_LIN_ADVANCE 0
#define HAS_ROUGH_LIN_ADVANCE 0
#define DIRECT_STEPPING 0
#define SOFT_FEED_HOLD 0
#define FREEZE_FEATURE 0
#define ISR_MULTI_STEPS 0
#define ISR_PULSE_CONTROL 1
#define MIXING_EXTRUDER 0
#define BABYSTEPPING 0
#define I2S_STEPPER_STREAM 0
#define INPUT_SHAPING_X 0
#define INPUT_SHAPING_Y 0
#define INPUT_SHAPING_Z 0
#define E_DUAL_STEPPER_DRIVERS 0
#define E_STEPPERS 1
#define EXTRUDERS 1
#define REPEAT(N,M) M(0)
#define TOOL_ESTEPPER(N) N
#define FTM_FS 1000
#define FTM_BUFFER_SIZE 128
#define STEPPER_TIMER_RATE 2000000u
#define HAL_TIMER_TYPE_MAX 65535u
#define STEP_STATE_X 1
#define STEP_STATE_Y 1
#define STEP_STATE_Z 1
#define STEP_STATE_E 1
#define DEDGE_X 1
#define DEDGE_Y 1
#define DEDGE_Z 1
#define DEDGE_E0 0
#define AXIS_HAS_DEDGE(A) DEDGE_##A
struct Event{uint64_t cycle;int pin;bool level;};
static uint64_t now=0;
static std::vector<Event> events;
static bool levels[5]{};
static bool enabled=true;
static void pin(int p,bool v){now+=12;if(levels[p]!=v){levels[p]=v;events.push_back({now,p,v});}}
struct IO{static uint32_t clock(){return now;}static void step(bool v){assert(enabled);pin(3,v);}static void dir(bool v){pin(4,v);}};
#include "../../Marlin/src/e3v3se/aura/PulseExecutor.h"
static e3v3se::PulseExecutor<IO,144,144,3600,3600> e_executor;
static uint32_t e_prepare(bool dir){return e_executor.prepare(dir);}
static hal_timer_t e_wait_ticks(uint32_t cycles){return (cycles+35)/36;}
#define X_APPLY_STEP(V,Q) do{if(V)pin(0,!levels[0]);}while(0)
#define Y_APPLY_STEP(V,Q) do{if(V)pin(1,!levels[1]);}while(0)
#define Z_APPLY_STEP(V,Q) do{if(V)pin(2,!levels[2]);}while(0)
#define E_APPLY_STEP(V,Q) do{if(V)e_executor.rise();}while(0)
#define SET_STEP_DIR(A) count_direction.A=last_direction_bits.A?1:-1
#define DIR_WAIT_AFTER() (now+=3600)
#define USING_TIMED_PULSE() uint64_t pulse_start=0
#define START_TIMED_PULSE() (pulse_start=now)
#define AWAIT_HIGH_PULSE() (now=std::max(now,pulse_start+uint64_t(8)))
#define AWAIT_LOW_PULSE() NOOP()
static struct {void isr_on(){}void isr_off(){}} hal;

#define FTM_TS .001f
#define AXIS_DRIVER_TYPE_X(T) 1
#define AXIS_DRIVER_TYPE_Y(T) 1
#define AXIS_DRIVER_TYPE_Z(T) 1
