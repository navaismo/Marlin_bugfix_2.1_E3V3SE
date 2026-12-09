#!/usr/bin/env python3
"""Actual M92/settings handlers and settings fragments; persistent IO is mocked.
This is a focused axis-settings test, not a complete EEPROM/boot emulator.
"""
from pathlib import Path
import subprocess,tempfile,os,re
R=Path(__file__).resolve().parents[2]
def function(s,sig):
 a=s.index(sig);b=s.index('{',a)+1;n=1
 while n:n+=(s[b]=='{')-(s[b]=='}');b+=1
 return s[a:b]
settings=(R/'Marlin/src/module/settings.cpp').read_text()
# The complete production settings and handlers must remain unchanged.
for name in ['Marlin/src/module/settings.cpp','Marlin/src/gcode/config/M92.cpp','Marlin/src/gcode/eeprom/M500-M504.cpp']:
 assert (R/name).read_bytes()==subprocess.check_output(['git','show','cf277dc424600f3bea1914da909be924cba1d70a:'+name],cwd=R)
for name in ['Marlin/src/module/planner.cpp','Marlin/src/MarlinCore.cpp','Marlin/src/e3v3se/aura/M9002.cpp']:
 text=(R/name).read_text();assert not re.search(r'Aura::|aura/Runtime|confirm_calibration|allow_extrusion',text)
# Extract the actual settings struct and exact active axis read/default blocks.
p=(R/'Marlin/src/module/planner.h').read_text();struct=p[p.index('typedef struct PlannerSettings {'):p.index('} planner_settings_t;')+len('} planner_settings_t;')]
load_start=settings.index('      uint8_t e_factors;',settings.index('EEPROM_READ_ALWAYS(e_factors)')-150)
load_end=settings.index('        #if ENABLED(CLASSIC_JERK)',load_start)
load=settings[load_start:load_end]+'\n      }\n'
reset=function(settings[settings.index('void MarlinSettings::reset()'):],'  LOOP_DISTINCT_AXES(i)')
save='const uint8_t e_factors = DISTINCT_AXES - (NUM_AXES);\nEEPROM_WRITE(e_factors);\nEEPROM_WRITE(planner.settings);'
assert save.splitlines()[-1] in settings
m92=function((R/'Marlin/src/gcode/config/M92.cpp').read_text(),'void GcodeSuite::M92()')
e=(R/'Marlin/src/gcode/eeprom/M500-M504.cpp').read_text();commands='\n'.join(function(e,'void GcodeSuite::'+n+'()') for n in ['M500','M501','M502'])
config=(R/'Marlin/Configuration.h').read_text();default=next(l for l in config.splitlines() if l.startswith('#define DEFAULT_AXIS_STEPS_PER_UNIT '))
prefix=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <initializer_list>
#include "Marlin/src/core/macros.h"
#define HAS_EXTRUDERS 1
#define EDITABLE_STEPS_PER_UNIT 1
#define MAGIC_NUMBERS_GCODE 0
#define CLASSIC_JERK 0
#define HAS_CLASSIC_E_JERK 0
#define DISTINCT_E_FACTORS 0
#define DISTINCT_AXES 4
#define NUM_AXES 3
#define AURA_E_STEPS_PER_MM 433.57f
#define STR_AXES_LOGICAL "EXYZ"
#define LOOP_LOGICAL_AXES(I) for(int I=0;I<4;++I)
#define LOOP_DISTINCT_AXES(I) for(int I=0;I<4;++I)
#define AXIS_CHAR(I) "XYZE"[I]
#define E_AXIS_N(I) E_AXIS
#define pgm_read_dword(P) (*(P))
#define pgm_read_float(P) (*(P))
using feedRate_t=float;
enum AxisEnum {X_AXIS,Y_AXIS,Z_AXIS,E_AXIS};
'''
prefix+=default+'\n'+struct+r'''
struct PlannerMock {planner_settings_t settings{};float max_acceleration_steps_per_s2[4]{};int refreshed=0;void refresh_positioning(){++refreshed;}}planner;
struct ParserMock {float value=0;bool has=false;bool seen(const char*s){return has&&std::strchr(s,'E');}bool seenval(char c){return has&&c=='E';}float value_per_axis_units(AxisEnum){return value;}}parser;
struct GcodeSuite {static void M92();static void M92_report(bool,int){}static int8_t get_target_extruder_from_command(){return 0;}static void M500();static void M501();static void M502();};
static std::vector<uint8_t> persistent;static size_t cursor=0;
static void write_data(const void*p,size_t n){auto b=static_cast<const uint8_t*>(p);persistent.insert(persistent.end(),b,b+n);}
static void read_data(void*p,size_t n){assert(cursor+n<=persistent.size());std::memcpy(p,persistent.data()+cursor,n);cursor+=n;}
template<class T>void read(T&v){read_data(&v,sizeof(v));}
#define EEPROM_WRITE(V) write_data(&(V),sizeof(V))
#define EEPROM_READ_ALWAYS(V) read(V)
#define EEPROM_READ(...) read(__VA_ARGS__)
static void read(uint8_t*p,size_t n){read_data(p,n);}
static const float _DASU[]=DEFAULT_AXIS_STEPS_PER_UNIT;
static const uint32_t _DMA[]={3000,3000,500,3000};
static const float _DMF[]={250,250,5,40};
struct SettingsMock {
 bool save(){persistent.clear();SAVE;return true;}
 bool load(){cursor=0;const bool validating=false;LOAD;return true;}
 void reset(){RESET;}
}settings;
'''
prefix=prefix.replace('SAVE',save).replace('LOAD',load).replace('RESET',reset)
main=r'''
int main(){
 GcodeSuite::M502();assert(planner.settings.axis_steps_per_mm[3]==(AURA?433.57f:715.12f));
 for(float value:{100.f,350.f,400.f,433.57f,715.12f,742.6f,812.34f}){
  parser.value=value;parser.has=true;int before=planner.refreshed;GcodeSuite::M92();assert(planner.settings.axis_steps_per_mm[3]==value&&planner.refreshed==before+1);
  GcodeSuite::M500();planner={}; // Model volatile-state loss; persistent backend remains.
  GcodeSuite::M501();assert(planner.settings.axis_steps_per_mm[3]==value);
  GcodeSuite::M502();assert(planner.settings.axis_steps_per_mm[3]==(AURA?433.57f:715.12f));
  GcodeSuite::M501();assert(planner.settings.axis_steps_per_mm[3]==value); // M502 did not save/reset storage.
 }
 planner.settings.axis_steps_per_mm[3]=140;planner.settings.max_feedrate_mm_s[3]=10;planner.max_acceleration_steps_per_s2[3]=100;
 parser.value=14;GcodeSuite::M92();assert(planner.settings.axis_steps_per_mm[3]==14&&planner.settings.max_feedrate_mm_s[3]==100&&planner.max_acceleration_steps_per_s2[3]==1000);
}
'''
with tempfile.TemporaryDirectory(prefix='aura-ordinary-settings-') as d:
 p=Path(d)/'test.cpp';p.write_text(prefix+m92+commands+main)
 for flag in [0,1]:
  exe=Path(d)/str(flag);subprocess.run(['clang++','-std=gnu++17','-Wno-vla-cxx-extension','-fsanitize=address,undefined','-I',str(R),'-DAURA='+str(flag),str(p),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
print('PASS actual M92/M500/M501/M502 handlers, real axis settings save/load/default fragments, seven custom calibrations, modeled restart, M502 without storage overwrite and legacy M92 E14 adjustment; AURA off/on. Persistent IO and unrelated settings fields mocked; no physical reboot claim.')
