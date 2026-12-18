#!/usr/bin/env python3
"""Exercise the patched production monitor/switch/counter with a simulated clock.

Usage: python3 test_runout_debounce.py /path/to/patched/Marlin/repository
No firmware build, serial command, flash, or source modification is performed.
"""
from pathlib import Path
import argparse
import json
import re
import subprocess
import tempfile

def block(text, signature):
    start=text.index(signature)
    first=text.index('{',start)
    depth=1
    end=first+1
    while depth:
        depth+=(text[end]=='{')-(text[end]=='}')
        end+=1
    return text[start:end]

PRE=r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#include <cstring>
#include "Marlin/src/core/macros.h"
#include "Marlin/src/core/millis_t.h"
millis_t clock_ms=0;
millis_t millis() { return clock_ms; }
#define MB(...) TEST_SUPPORTED_BOARD
#define FILAMENT_MOTION_SENSOR 0
#define HAS_FILAMENT_MOTION 0
#define HAS_FILAMENT_SWITCH 1
#define FILAMENT_SWITCH_AND_MOTION 0
#define HAS_FILAMENT_RUNOUT_DISTANCE 0
#if NUM_RUNOUT_SENSORS > 1
  #define MULTI_FILAMENT_SENSOR 1
#else
  #define MULTI_FILAMENT_SENSOR 0
#endif
#define EXTENSIBLE_UI 0
#define TOOLCHANGE_MIGRATION_FEATURE 0
#define HOST_ACTION_COMMANDS TEST_HOST
#define HOST_PROMPT_SUPPORT 0
#define FILAMENT_RUNOUT_SCRIPT "M600"
#define FILAMENT_RUNOUT_THRESHOLD 5
#define FIL_RUNOUT_STATE HIGH
#define FIL_RUNOUT_PIN 0
#define HIGH 1
#define FIL_RUNOUT_PULLUP 1
#define FIL_RUNOUT1_PIN 0
#define FIL_RUNOUT2_PIN 1
#define FIL_RUNOUT3_PIN 2
#define FIL_RUNOUT4_PIN 3
#define FIL_RUNOUT5_PIN 4
#define FIL_RUNOUT6_PIN 5
#define FIL_RUNOUT7_PIN 6
#define FIL_RUNOUT8_PIN 7
#define FIL_RUNOUT1_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT2_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT3_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT4_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT5_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT6_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT7_STATE TEST_OUT_LEVEL
#define FIL_RUNOUT8_STATE TEST_OUT_LEVEL
#define SET_INPUT_PULLUP(...) NOOP
#define SET_INPUT_PULLDOWN(...) NOOP
#define SET_INPUT(...) NOOP
#define FILAMENT_RUNOUT_SENSOR_DEBUG 0
#define WATCH_ALL_RUNOUT_SENSORS 0
#define SERIAL_ECHOPGM(...) NOOP
#define SERIAL_CHAR(...) NOOP
#define SERIAL_EOL() NOOP
#define ACTION_REASON_ON_FILAMENT_RUNOUT "filament_runout"
#define F(S) S
#define C(S) S
template<int N> struct Flags {
  uint8_t bits=0;
  void set(uint8_t n){ bits|=uint8_t(1U<<n); }
  bool test(uint8_t n)const{return bits & uint8_t(1U<<n);}
  bool operator[](uint8_t n)const{return test(n);}
  explicit operator bool()const{return bits!=0;}
};
using runout_flags_t=Flags<NUM_RUNOUT_SENSORS>;
bool pins[8]={};
#define READ(P) pins[P]
bool paused_for_filament_change=false;
struct { bool active=false; bool printingIsActive(){return active;} } marlin;
struct { uint8_t extruder=0; } motion;
int synchronized=0, event_calls=0;
struct {void synchronize(){++synchronized;}} planner;
std::vector<std::string> injected;
template<size_t N> struct MString {
  std::string value;
  void setf(const char *text, char){value=text;}
};
struct {
  void inject(const char *s){injected.push_back(s);}
  template<size_t N> void inject(MString<N> *s){injected.push_back(s->value);}
} queue;
int host_paused=0,host_pause=0;
struct {void paused(bool){++host_paused;} void pause(bool){++host_pause;}} hostui;
struct block_t {};
void event_filament_runout(const uint8_t);
'''

MAIN=r'''
bool is_absent() {return TEST_OUT_LEVEL;}
void sample(uint32_t elapsed) {clock_ms+=elapsed;runout.run();}
void fresh(millis_t now=0) {
  clock_ms=now;marlin.active=true;paused_for_filament_change=false;
  motion.extruder=0;
  runout.enabled=true;runout.filament_ran_out=false;
  #if TEST_HOST
    runout.host_handling=false;
  #endif
  injected.clear();host_paused=host_pause=synchronized=0;
  for(auto &p:pins)p=!is_absent();
  runout.setup();
}
void repeat(int n,uint32_t step=0){while(n--)sample(step);}
void expect_event(){assert(runout.filament_ran_out);assert(injected.size()==1 && injected[0]=="M600");}
int main() {
  constexpr bool filtered=TEST_SUPPORTED_BOARD && E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS>0;
  fresh();repeat(10000);assert(injected.empty());
  pins[0]=is_absent();repeat(6);
  if(!filtered) {expect_event();puts("PASS original loop-count mode");return 0;}
  assert(injected.empty());
  sample(499);repeat(10000);assert(injected.empty());
  sample(1);repeat(5);expect_event();
  repeat(1000,1);assert(injected.size()==1); // Event remains latched.

  fresh();pins[0]=is_absent();sample(0);sample(490);assert(injected.empty());
  pins[0]=!is_absent();sample(0); // One observed presence restarts the timer.
  pins[0]=is_absent();sample(0);sample(499);repeat(10);assert(injected.empty());
  sample(1);repeat(5);expect_event();

  fresh(); // Repeated short glitches cannot accumulate elapsed time.
  for(int i=0;i<100;i++){
    pins[0]=is_absent();sample(0);repeat(5,20);assert(injected.empty());
    pins[0]=!is_absent();sample(1);
  }
  fresh();pins[0]=is_absent();sample(0);
  for(int t:{37,3,119,1,221,118})sample(t);
  assert(clock_ms==499 && injected.empty());sample(1);repeat(5);expect_event();

  fresh(0xFFFFFF00U);pins[0]=is_absent();sample(0);sample(499);repeat(10);
  assert(injected.empty());sample(1);repeat(5);expect_event(); // Clock wrap.

  fresh();pins[0]=is_absent();sample(0);sample(400);
  runout.enabled=false;sample(10000);assert(injected.empty());
  runout.enabled=true;runout.reset();sample(0);sample(499);repeat(10);
  assert(injected.empty());sample(1);repeat(5);expect_event();

  fresh();pins[0]=is_absent();sample(0);sample(400);
  runout.reset();sample(0);sample(499);repeat(10);assert(injected.empty());
  sample(1);repeat(5);expect_event(); // Same reset used by M412 R / S.

  fresh();pins[0]=is_absent();sample(0);sample(400);
  marlin.active=false;sample(10000);assert(injected.empty());
  marlin.active=true;sample(0);sample(499);repeat(10);assert(injected.empty());
  sample(1);repeat(5);expect_event(); // Idle gaps cannot age a pending absence.

  fresh();marlin.active=false;pins[0]=is_absent();repeat(100,10);assert(injected.empty());
  fresh();paused_for_filament_change=true;pins[0]=is_absent();sample(0);sample(500);repeat(5);
  assert(injected.empty()); // Existing advanced pause never injects another M600.

  fresh();pins[0]=is_absent();sample(0);sample(500);repeat(5);expect_event();
  pins[0]=!is_absent();runout.reset();repeat(10);
  pins[0]=is_absent();sample(0);sample(500);repeat(5);
  assert(injected.size()==2); // Second genuine runout in the same print.

  #if TEST_HOST
    fresh();runout.host_handling=true;pins[0]=is_absent();sample(0);sample(500);repeat(5);
    assert(runout.filament_ran_out && injected.empty() && host_pause==1);
  #endif

  #if NUM_RUNOUT_SENSORS > 1 && TEST_SUPPORTED_BOARD && E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS > 0
    fresh();
    // Exercise independent state using the actual helper, not a parallel model.
    for(uint8_t i=0;i<NUM_RUNOUT_SENSORS;i++){
      assert(!E3V3SE::FilamentRunoutDebounce::is_out(i,true));
      clock_ms+=10;
    }
    clock_ms=499;
    for(uint8_t i=0;i<NUM_RUNOUT_SENSORS;i++)assert(!E3V3SE::FilamentRunoutDebounce::is_out(i,true));
    clock_ms=500;
    assert(E3V3SE::FilamentRunoutDebounce::is_out(0,true));
    for(uint8_t i=1;i<NUM_RUNOUT_SENSORS;i++)assert(!E3V3SE::FilamentRunoutDebounce::is_out(i,true));
    assert(!E3V3SE::FilamentRunoutDebounce::is_out(0,false));
    clock_ms=1000;
    assert(!E3V3SE::FilamentRunoutDebounce::is_out(0,true));
    for(uint8_t i=1;i<NUM_RUNOUT_SENSORS;i++)assert(E3V3SE::FilamentRunoutDebounce::is_out(i,true));
  #endif
  puts("PASS timed filter, core latch/reset/state gates, M600 and host ownership");
}
'''

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('repository',type=Path)
    args=parser.parse_args()
    root=args.repository.resolve()
    source=(root/'Marlin/src/feature/runout.h').read_text()
    gate=re.search(r'#if MB\(CREALITY_V3_GD303, CREALITY_F401RE\).*?\n#endif',source,re.S).group()
    base=block(source,'class FilamentMonitorBase {')+';\n'
    monitor=block(source,'template<class RESPONSE_T, class SENSOR_T>\nclass TFilamentMonitor : public FilamentMonitorBase {')+';\n'
    sensor_base=block(source,'class FilamentSensorBase {')+';\n'
    sensor=block(source,'class FilamentSensorSwitch :')+';\n'
    response=block(source,'class RunoutResponseDebounced {')+';\n'
    event=block((root/'Marlin/src/feature/runout.cpp').read_text(),'void event_filament_runout(')
    context=PRE+gate+'\n'+block(source,'inline bool should_monitor_runout()')+'\n'
    context+='class RunoutResponseDebounced; class FilamentSensorSwitch;\n'
    context+='template<class R,class S> class TFilamentMonitor;\n'
    context+='using FilamentMonitor=TFilamentMonitor<RunoutResponseDebounced,FilamentSensorSwitch>;\nextern FilamentMonitor runout;\n'
    context+=base+monitor+sensor_base+sensor+response
    context+='''
bool FilamentMonitorBase::enabled=true;
bool FilamentMonitorBase::filament_ran_out=false;
#if TEST_HOST
bool FilamentMonitorBase::host_handling=false;
#endif
int8_t RunoutResponseDebounced::runout_count[NUM_RUNOUT_SENSORS];
FilamentMonitor runout;
'''+event+MAIN
    configs=[(board,host,sensors,level,ms) for board,ms in [(1,500),(1,0),(0,500)]
             for host in (0,1) for sensors in (1,8) for level in (0,1)]
    with tempfile.TemporaryDirectory(prefix='issue99-native-') as temp:
        test=Path(temp)/'test.cpp';exe=Path(temp)/'test'
        test.write_text(context)
        for board,host,sensors,level,ms in configs:
            cmd=['g++','-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-unused-variable',
                 '-I',str(root),'-I',str(root/'Marlin/src/feature'),
                 f'-DTEST_SUPPORTED_BOARD={board}',f'-DTEST_HOST={host}',f'-DNUM_RUNOUT_SENSORS={sensors}',
                 f'-DTEST_OUT_LEVEL={level}',f'-DE3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS={ms}',str(test),'-o',str(exe)]
            subprocess.run(cmd,check=True)
            subprocess.run([str(exe)],check=True,capture_output=True)
        # Use the actual include guard to check excluded detector types / boards.
        for motion,distance,board in [(1,0,1),(0,1,1),(0,0,0)]:
            guard=PRE+f'\n#undef FILAMENT_MOTION_SENSOR\n#define FILAMENT_MOTION_SENSOR {motion}\n'
            guard+=f'#undef HAS_FILAMENT_RUNOUT_DISTANCE\n#define HAS_FILAMENT_RUNOUT_DISTANCE {distance}\n'
            guard+=gate+'\n#ifdef HAS_E3V3SE_RUNOUT_DEBOUNCE\n#error "Filter leaked into excluded configuration"\n#endif\n'
            test.write_text(guard)
            subprocess.run(['g++','-std=c++17','-I',str(root),'-I',str(root/'Marlin/src/feature'),
                            f'-DTEST_SUPPORTED_BOARD={board}','-DTEST_HOST=0','-DNUM_RUNOUT_SENSORS=1',
                            '-DTEST_OUT_LEVEL=1','-fsyntax-only',str(test)],check=True)
        for ms in (1,1000,60000):
            test.write_text(PRE+gate+r'''
int main() {
  using Filter=E3V3SE::FilamentRunoutDebounce;
  Filter::reset();assert(!Filter::is_out(0,true));
  clock_ms=E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS-1;assert(!Filter::is_out(0,true));
  clock_ms++;assert(Filter::is_out(0,true));
}
''')
            subprocess.run(['g++','-std=c++17','-I',str(root),'-I',str(root/'Marlin/src/feature'),
                            '-DTEST_SUPPORTED_BOARD=1','-DTEST_HOST=0','-DNUM_RUNOUT_SENSORS=1',
                            '-DTEST_OUT_LEVEL=1',f'-DE3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS={ms}',
                            str(test),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
        for ms in (-1,60001):
            result=subprocess.run(['g++','-std=c++17','-I',str(root),'-I',str(root/'Marlin/src/feature'),
                                   '-DTEST_SUPPORTED_BOARD=1','-DTEST_HOST=0','-DNUM_RUNOUT_SENSORS=1',
                                   '-DTEST_OUT_LEVEL=1',f'-DE3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS={ms}',
                                   '-fsyntax-only',str(test)],capture_output=True,text=True)
            assert result.returncode!=0 and 'must be from 0 to 60000' in result.stderr
    print(json.dumps({'production_monitor_configurations':len(configs),'excluded_guard_checks':3,
                      'custom_interval_checks':3,'invalid_interval_checks':2,
                      'status':'PASS','electrical_or_printer_validation':False}))

if __name__=='__main__':main()
