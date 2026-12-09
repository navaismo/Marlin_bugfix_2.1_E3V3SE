#!/usr/bin/env python3
"""Differential replay of actual RC4/optimized LCD menus; peripheral IO is modeled.

The native matrix is compile-time parameterized. Both implementations receive
identical events and keep separate, persistent UI state throughout each run.
"""
from pathlib import Path
import argparse, hashlib, itertools, json, os, re, subprocess
from test_dwin_input_shaping import function

ROOT = Path(__file__).resolve().parents[1]
BASE = '49732e6b9f95a0e6265501f5d50b4ada01ef62d2'
FLAGS = ['DWIN_CUSTOM_EXTRUDE','DWIN_DIMM_MENU','DWIN_ZHOME_MENU','EXTRA_PREHEAT_LABELS',
         'DWIN_PRINT_DONE_SOUND','DWIN_SKEW_MENU','BED_LEVEL_VISUALIZER','PREHEAT_ALERT']
NAMES = ['HMI_MainMenu','Draw_Prepare_Menu','HMI_Prepare','Draw_Control_Menu','HMI_Control',
         'Draw_Temperature_Menu','HMI_Temperature','HMI_ETemp','HMI_BedTemp','HMI_FanSpeed',
         'Draw_Display_Menu','HMI_Display_Menu','HMI_LCDBright','HMI_LCDDimm','HMI_DimmTime',
         'HMI_ZHeight','Draw_CExtrude_Menu','HMI_CExtrude_Menu','HMI_CustomExtrudeTemp',
         'HMI_CustomExtrudeLength','Draw_Motion_Menu','HMI_Motion','Draw_SkewItems_Menu',
         'HMI_SkewItems_Menu','HMI_SkewXY_DAC','HMI_SkewXY_DBD','HMI_SkewXY_SAD',
         'Draw_Level_Menu','HMI_Level_Menu','HMI_BedLevelVisualizer',
         'HMI_PLAPreheatSetting','HMI_TPUPreheatSetting','HMI_PETGPreheatSetting','HMI_ABSPreheatSetting']
GUARDS = {'DWIN_DIMM_MENU':['HMI_LCDBright','HMI_LCDDimm','HMI_DimmTime'],
          'DWIN_ZHOME_MENU':['HMI_ZHeight'],
          'DWIN_CUSTOM_EXTRUDE':['Draw_CExtrude_Menu','HMI_CExtrude_Menu','HMI_CustomExtrudeTemp','HMI_CustomExtrudeLength'],
          'DWIN_SKEW_MENU':['Draw_SkewItems_Menu','HMI_SkewItems_Menu','HMI_SkewXY_DAC','HMI_SkewXY_DBD','HMI_SkewXY_SAD'],
          'BED_LEVEL_VISUALIZER':['HMI_BedLevelVisualizer'],
          'EXTRA_PREHEAT_LABELS':['HMI_PETGPreheatSetting','HMI_ABSPreheatSetting']}
GUARD = {n:g for g,names in GUARDS.items() for n in names}
SELECTORS = ['ABS','PETG','PLA','TPU','acc','axis','cextr','control','display','hm_set_pid',
             'input_shaping','jerk','language','motion','page','prepare','print','set_pid','skew','speed','step','temp']
PREFIX = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include "Marlin/src/core/macros.h"
#define F(V) V
#define PSTR(V) V
#define GET_TEXT_F(V) #V
#define GET_TEXT(V) #V
#define MBASE(N) (34+36*(N))
#define THUMB_MBASE(N) (154+36*(N))
#define RUN_AND_WAIT_GCODE_CMD(S,B) gcode.process_subcommands_now(S)
#define _SKEW_FACTOR(A,B,C) ((A)-(B))/(C)
using celsius_t=int16_t;
enum AxisEnum {X_AXIS,Y_AXIS,Z_AXIS,E_AXIS};
enum ENCODER_DiffState {ENCODER_DIFF_NO,ENCODER_DIFF_CW,ENCODER_DIFF_CCW,ENCODER_DIFF_ENTER};
'''
GLOBALS = r'''
std::vector<std::string> log;
template<class T>void append(std::ostringstream &s,const T &v){s<<+v<<',';}
void append(std::ostringstream &s,const char *v){s<<v<<',';}
template<class...T>void trace(const char *name,T...v){std::ostringstream s;s<<name<<':';(append(s,v),...);log.push_back(s.str());}
ENCODER_DiffState event=ENCODER_DIFF_NO;
ENCODER_DiffState get_encoder_state(){return event;}
ENCODER_DiffState Encoder_ReceiveAnalyze(){return event;}
int MAX_SCREEN_BRIGHTNESS=230,DIMM_SCREEN_BRIGHTNESS=175,TURN_OFF_TIME=5,CZ_AFTER_HOMING=10;
int index_control=5,index_prepare=5,index_temp=5,index_tune=5,thumb_index_tune=2,index_language=7;
int checkkey=MainMenu;
struct {int speed=0;}fans[1]; int font_offset=19;
bool hasThumbnail=false;uint8_t toggle_LCDBeep=0;
float xyskew_d_ac=141.42f,xyskew_d_bd=141.42f,xyskew_s_ad=100.f,skew_factor=0;
struct {bool enabled=false;int encoderMoveValue=1;}EncoderRate;
struct Preset{int hotend_temp,bed_temp,fan_speed;bool operator==(const Preset&b)const{return hotend_temp==b.hotend_temp&&bed_temp==b.bed_temp&&fan_speed==b.fan_speed;}};
struct {Preset material_preset[4]={{185,45,21},{210,65,73},{235,80,128},{260,100,230}};}ui;
Preset persisted[4];int saves=0;
struct {bool save(){++saves;std::copy(std::begin(ui.material_preset),std::end(ui.material_preset),persisted);trace("save");return true;}
 bool load(){std::copy(std::begin(persisted),std::end(persisted),ui.material_preset);trace("load");return true;}void reset(){trace("reset");}}settings;
struct {int hot=0,bed=0,fan_speed[1]={0},writes=0;
 int hotend_max_target(int){return 275;}int degTargetHotend(int){return hot;}int degTargetBed(){return bed;}
 void setTargetHotend(int v,int){hot=v;++writes;trace("heater",v);}void setTargetBed(int v){bed=v;++writes;trace("bed",v);}
 void set_fan_speed(int,int v){fan_speed[0]=v;++writes;trace("fan",v);}void zero_fan_speeds(){fan_speed[0]=0;}
 void disable_all_heaters(){hot=bed=0;} }thermalManager;
struct {struct {float x=0,y=0,z=0,e=0;}position;}motion;
struct {struct {float xy=0;}skew_factor;}planner;
struct {void process_subcommands_now(const char*s){trace("gcode",s);}}gcode;
struct {void inject_P(const char*s){trace("queue",s);}}queue;
struct {bool enabled=false;}recovery;
namespace PrintDoneSound{bool enabled=false;void cancel(){trace("sound.cancel");}}
namespace BedLevelVisualizer{void start(){trace("mesh.start");}void cancel(){trace("mesh.cancel");}void update(){trace("mesh.update");}}
void Goto_MainMenu(){checkkey=MainMenu;trace("main");}
void Move_Highlight(int delta,int row){assert(row>=0&&row<=MROWS);trace("highlight",delta,row);}
void Draw_Menu_Cursor(int row){assert(row>=0&&row<=MROWS);trace("cursor",row);}
void Draw_Menu_Line(int row,int icon=0,const char*label=nullptr,bool more=false){assert(row>=0&&row<=MROWS);trace("line",row,icon,label?label:"",more);}
void HMI_AudioFeedback(bool success=true){trace("audio",success);}
'''

# Actual handlers, selectors, value types and menu arithmetic; only peripheral
# endpoints and unrelated submenus are stubs. Every emitted argument is compared.
def fixture(src, header, label):
    bodies={n:function(src,('static void ' if n=='HMI_BedLevelVisualizer' else 'void ')+n+'(') for n in NAMES}
    if 'void NO_INLINE Draw_Menu_IntValue(' in src:
        bodies['Draw_Menu_IntValue']=function(src,'void NO_INLINE Draw_Menu_IntValue(')
    if 'void NO_INLINE HMI_PreheatSetting(' in src:
        bodies['HMI_PreheatSetting']=function(src,'void NO_INLINE HMI_PreheatSetting(')
    calls=set(re.findall(r'(?<![.\w:])\b([A-Za-z_]\w*)\s*\(', ''.join(bodies.values())))
    excluded=set(bodies)|{'if','while','switch','for','ENABLED','DISABLED','ANY','ALL','TERN','TERN_','TERN0','LIMIT','WITHIN','F','PSTR','GET_TEXT','GET_TEXT_F','MBASE','THUMB_MBASE','CLINE','CSCROL','CVISI','PVISI','PSCROL','_TEMP_ICON','_TEMP_SET_ICON','_MOTION_ICON','_SKEW_FACTOR','RUN_AND_WAIT_GCODE_CMD','Apply_Encoder','get_encoder_state','Encoder_ReceiveAnalyze','strlen','lroundf','ABS','_MAX'}
    excluded|={'Move_Highlight','Draw_Menu_Cursor','Draw_Menu_Line','HMI_AudioFeedback','Goto_MainMenu'}
    calls.update(['ICON_Leveling','ICON_StartInfo'])
    stubs='\n'.join('template<class...T>void '+n+'(T...a){trace("'+n+'",a...);}' for n in sorted(calls-excluded))
    sel=re.search(r'typedef struct\s*\{\s*uint8_t now, last;.*?\} select_t;',src,re.S)[0]
    vals=re.search(r'typedef struct\s*\{\s*#if ENABLED\(HAS_HOTEND\).*?\} HMI_value_t;',header,re.S)[0]
    flags=re.search(r'typedef struct \{\s*uint8_t boot_step;.*?\} HMI_Flag_t;',header,re.S)[0]
    macros=src[src.index('#define MOTION_CASE_RATE'):src.index('//\n// Draw Menus',src.index('#define MOTION_CASE_RATE'))]
    declarations='\n'.join(('#if '+GUARD[n]+'\n' if n in GUARD else '')+('static void ' if n=='HMI_BedLevelVisualizer' else 'void ')+n+'();\n'+('#endif\n' if n in GUARD else '') for n in NAMES)
    code=''
    if 'Draw_Menu_IntValue' in bodies:
        declarations+='static void Draw_Menu_IntValue(uint16_t,uint16_t,uint16_t);\n'
    if 'HMI_PreheatSetting' in bodies:
        declarations+='static void HMI_PreheatSetting(select_t&,uint8_t,uint8_t);\n'
    for n,b in bodies.items():
        g=GUARD.get(n)
        code+= ('#if '+g+'\n' if g else '')+b+ ('#endif\n' if g else '')
    return 'namespace '+label+' {\n'+GLOBALS+sel+'\nselect_t '+','.join('select_'+n for n in SELECTORS)+';\n'+vals+'\n'+flags+'\nHMI_value_t HMI_ValueStruct;HMI_Flag_t HMI_flag{};\n'+macros+'\n'+stubs+'\n'+declarations+'\n'+function(src,'inline bool Apply_Encoder(').join(['template<class T>\n',''])+'\n'+code+STATE+'\n}\n'

STATE=r'''
std::string state(){std::ostringstream s;
'''+''.join('s<<int(select_'+n+'.now)<<","<<int(select_'+n+'.last)<<";";\n' for n in SELECTORS)+r'''
 s<<int(HMI_flag.language)<<','<<HMI_flag.Refresh_bottom_flag<<','<<HMI_flag.Edit_Only_flag<<','<<HMI_flag.G29_finish_flag<<','<<HMI_flag.Pressure_Height_end<<','<<HMI_flag.leveling_edit_home_flag<<','<<HMI_flag.leveling_offset_flag<<','<<HMI_flag.power_back_to_zero_flag<<';';
 s<<checkkey<<','<<index_control<<','<<index_temp<<','<<index_prepare<<','<<EncoderRate.enabled<<','<<saves<<','<<thermalManager.writes<<','<<thermalManager.hot<<','<<thermalManager.bed<<','<<thermalManager.fan_speed[0]<<','<<int(toggle_LCDBeep)<<','<<PrintDoneSound::enabled<<','<<MAX_SCREEN_BRIGHTNESS<<','<<DIMM_SCREEN_BRIGHTNESS<<','<<TURN_OFF_TIME<<','<<CZ_AFTER_HOMING<<','<<xyskew_d_ac<<','<<xyskew_d_bd<<','<<xyskew_s_ad<<','<<planner.skew_factor.xy<<';';
 s<<HMI_ValueStruct.E_Temp<<','<<HMI_ValueStruct.Bed_Temp<<','<<HMI_ValueStruct.Fan_speed<<','<<int(HMI_ValueStruct.show_mode)<<','<<HMI_ValueStruct.LCD_MaxBright<<','<<HMI_ValueStruct.LCD_DimmBright<<','<<int(HMI_ValueStruct.Dimm_Time)<<','<<int(HMI_ValueStruct.Z_height)<<','<<HMI_ValueStruct.Extrusion_Length<<';';
 for(auto p:ui.material_preset)s<<p.hotend_temp<<','<<p.bed_temp<<','<<p.fan_speed<<';';
 for(auto p:persisted)s<<p.hotend_temp<<','<<p.bed_temp<<','<<p.fan_speed<<';';
 for(auto &v:log)s<<v<<'\n';return s.str();}
void seed(){HMI_flag.language=4;HMI_flag.power_back_to_zero_flag=true;
 select_PLA={4,3};select_TPU={3,2};select_PETG={2,1};select_ABS={1,4};
 std::copy(std::begin(ui.material_preset),std::end(ui.material_preset),persisted);}
'''
TEST=r'''
int events=0,cycles=0,direction=1;bool limits_test=false;
void equal(){if(old::state()!=current::state()){std::cerr<<"event="<<events<<"\nOLD "<<old::state()<<"\nNEW "<<current::state();std::abort();}++events;old::log.clear();current::log.clear();}
#define BOTH(S) do{old::S;current::S;equal();}while(0)
#define EVENT(F,E) do{old::event=current::event=E;BOTH(F());}while(0)
#define NAV(F,S,TARGET) do{int n=0;while(current::S.now<(TARGET)){EVENT(F,ENCODER_DIFF_CW);assert(++n<30);}while(current::S.now>(TARGET)){EVENT(F,ENCODER_DIFF_CCW);assert(++n<60);}}while(0)
#define ENTER(F) EVENT(F,ENCODER_DIFF_ENTER)
void preset(int p,int row,int screen){
 current::select_t others[4]={current::select_PLA,current::select_TPU,current::select_PETG,current::select_ABS};
 NAV(HMI_Temperature,select_temp,row);ENTER(HMI_Temperature);
 current::select_t selectors[4]={current::select_PLA,current::select_TPU,current::select_PETG,current::select_ABS};
 for(int q=0;q<4;++q)if(q!=p)assert(selectors[q].now==others[q].now&&selectors[q].last==others[q].last);
 assert(current::checkkey==screen);
 auto *selected=p==0?&current::select_PLA:p==1?&current::select_TPU:p==2?&current::select_PETG:&current::select_ABS;
 assert(selected->now==0&&selected->last==0);
 assert(current::HMI_ValueStruct.show_mode==(p==0?-2:p==1?-3:p==2?-7:-8));
 auto handler=p==0?&current::HMI_PLAPreheatSetting:&current::HMI_TPUPreheatSetting;
 auto original=p==0?&old::HMI_PLAPreheatSetting:&old::HMI_TPUPreheatSetting;
 #if EXTRA_PREHEAT_LABELS
 if(p==2){handler=&current::HMI_PETGPreheatSetting;original=&old::HMI_PETGPreheatSetting;}
 if(p==3){handler=&current::HMI_ABSPreheatSetting;original=&old::HMI_ABSPreheatSetting;}
 #endif
 auto tick=[&](ENCODER_DiffState e){current::event=old::event=e;original();handler();equal();};
 auto nav=[&](int target){while(selected->now<target)tick(ENCODER_DIFF_CW);while(selected->now>target)tick(ENCODER_DIFF_CCW);};
 for(int field=0;field<3;++field){

  auto before=current::ui;int writes=current::thermalManager.writes;
  nav(field+1);tick(ENCODER_DIFF_ENTER);
  assert(current::EncoderRate.enabled);
  int start=field==0?before.material_preset[p].hotend_temp:field==1?before.material_preset[p].bed_temp:before.material_preset[p].fan_speed;
  int value=field==0?current::HMI_ValueStruct.E_Temp:field==1?current::HMI_ValueStruct.Bed_Temp:current::HMI_ValueStruct.Fan_speed;
  assert(value==start);
  old::EncoderRate.encoderMoveValue=current::EncoderRate.encoderMoveValue=1;
  if(field==0){EVENT(HMI_ETemp,direction>0?ENCODER_DIFF_CW:ENCODER_DIFF_CCW);ENTER(HMI_ETemp);}
  if(field==1){EVENT(HMI_BedTemp,direction>0?ENCODER_DIFF_CW:ENCODER_DIFF_CCW);ENTER(HMI_BedTemp);}
  if(field==2){EVENT(HMI_FanSpeed,direction>0?ENCODER_DIFF_CW:ENCODER_DIFF_CCW);ENTER(HMI_FanSpeed);}
  assert(current::checkkey==screen&&!current::EncoderRate.enabled&&current::thermalManager.writes==writes);
  for(int q=0;q<4;++q)if(q!=p)assert(current::ui.material_preset[q]==before.material_preset[q]);
  auto got=current::ui.material_preset[p];assert((field==0?got.hotend_temp:field==1?got.bed_temp:got.fan_speed)==start+direction);
  if(limits_test)for(int sign:{1,-1}){
   tick(ENCODER_DIFF_ENTER);
   old::EncoderRate.encoderMoveValue=current::EncoderRate.encoderMoveValue=1000;
   auto e=sign>0?ENCODER_DIFF_CW:ENCODER_DIFF_CCW;
   if(field==0){EVENT(HMI_ETemp,e);ENTER(HMI_ETemp);}
   if(field==1){EVENT(HMI_BedTemp,e);ENTER(HMI_BedTemp);}
   if(field==2){EVENT(HMI_FanSpeed,e);ENTER(HMI_FanSpeed);}
   got=current::ui.material_preset[p];
   int limit=sign>0?(field==0?275:field==1?110:255):(field==2?0:5);
   assert((field==0?got.hotend_temp:field==1?got.bed_temp:got.fan_speed)==limit);
   for(int q=0;q<4;++q)if(q!=p)assert(current::ui.material_preset[q]==before.material_preset[q]);
   assert(current::thermalManager.writes==writes);
  }
 }
 nav(current::PREHEAT_CASE_SAVE);tick(ENCODER_DIFF_ENTER);
 for(int q=0;q<4;++q)assert(current::persisted[q]==current::ui.material_preset[q]);
 nav(0);tick(ENCODER_DIFF_ENTER);
 assert(current::checkkey==TemperatureID&&current::select_temp.now==row&&current::index_temp==std::max(5,row));
 assert(current::HMI_ValueStruct.show_mode==-1);
}
int main(){old::seed();current::seed();equal();
 for(int cycle=0;cycle<20;++cycle){direction=cycle%2?-1:1;
 BOTH(HMI_flag.language=cycle%2?26:4);
  // No UI reset: reach parent menus through their real Back/entry handlers.
  NAV(HMI_MainMenu,select_page,2);ENTER(HMI_MainMenu);assert(current::checkkey==Control);
  NAV(HMI_Control,select_control,current::CONTROL_CASE_TEMP);ENTER(HMI_Control);
  assert(current::checkkey==TemperatureID);
  // Full list traversal tests scrolling and endpoint saturation before edits.
  NAV(HMI_Temperature,select_temp,current::TEMP_CASE_TOTAL);EVENT(HMI_Temperature,ENCODER_DIFF_CW);
  assert(current::select_temp.now==current::TEMP_CASE_TOTAL);
  NAV(HMI_Temperature,select_temp,0);
  preset(1,current::TEMP_CASE_TPU,TPUPreheat);preset(0,current::TEMP_CASE_PLA,PLAPreheat);
  #if EXTRA_PREHEAT_LABELS
   preset(3,current::TEMP_CASE_ABS,ABSPreheat);preset(2,current::TEMP_CASE_PETG,PETGPreheat);
  #endif
  NAV(HMI_Temperature,select_temp,0);ENTER(HMI_Temperature);assert(current::checkkey==Control);
  NAV(HMI_Control,select_control,current::CONTROL_CASE_MOVE);ENTER(HMI_Control);
  assert(current::checkkey==MotionMenu);
  NAV(HMI_Motion,select_motion,current::MOTION_CASE_TOTAL);EVENT(HMI_Motion,ENCODER_DIFF_CW);
  #if DWIN_SKEW_MENU
   ENTER(HMI_Motion);assert(current::checkkey==SkewCorrection&&current::select_skew.now==0);
   for(int field=1;field<=3;++field){NAV(HMI_SkewItems_Menu,select_skew,field);ENTER(HMI_SkewItems_Menu);
    float before=field==1?current::xyskew_d_ac:field==2?current::xyskew_d_bd:current::xyskew_s_ad;
    if(field==1){EVENT(HMI_SkewXY_DAC,ENCODER_DIFF_CW);ENTER(HMI_SkewXY_DAC);}
    if(field==2){EVENT(HMI_SkewXY_DBD,ENCODER_DIFF_CW);ENTER(HMI_SkewXY_DBD);}
    if(field==3){EVENT(HMI_SkewXY_SAD,ENCODER_DIFF_CW);ENTER(HMI_SkewXY_SAD);}
    float after=field==1?current::xyskew_d_ac:field==2?current::xyskew_d_bd:current::xyskew_s_ad;
    assert(fabsf(after-before-.01f)<.00005f&&current::checkkey==SkewCorrection);
   }
   NAV(HMI_SkewItems_Menu,select_skew,0);ENTER(HMI_SkewItems_Menu);assert(current::checkkey==MotionMenu);
  #endif
  NAV(HMI_Motion,select_motion,0);ENTER(HMI_Motion);assert(current::checkkey==Control);
  NAV(HMI_Control,select_control,0);ENTER(HMI_Control);assert(current::checkkey==MainMenu);
  // Parent boundary selects Prepare, as MAIN does; state is deliberately retained.
  NAV(HMI_MainMenu,select_page,1);ENTER(HMI_MainMenu);assert(current::checkkey==Prepare);
  NAV(HMI_Prepare,select_prepare,current::PREPARE_CASE_TOTAL);EVENT(HMI_Prepare,ENCODER_DIFF_CW);
  NAV(HMI_Prepare,select_prepare,current::PREPARE_CASE_DISPLAY);ENTER(HMI_Prepare);assert(current::checkkey==Display_Menu);
  int store=DWIN_DIMM_MENU?5+DWIN_PRINT_DONE_SOUND:2+DWIN_PRINT_DONE_SOUND;
  NAV(HMI_Display_Menu,select_display,store);EVENT(HMI_Display_Menu,ENCODER_DIFF_CW);ENTER(HMI_Display_Menu);
  #if DWIN_DIMM_MENU
   NAV(HMI_Display_Menu,select_display,2);ENTER(HMI_Display_Menu);
   BOTH(HMI_ValueStruct.LCD_MaxBright=50);EVENT(HMI_LCDBright,ENCODER_DIFF_CW);ENTER(HMI_LCDBright);
   assert(current::MAX_SCREEN_BRIGHTNESS==197&&current::checkkey==Display_Menu);
   NAV(HMI_Display_Menu,select_display,3);ENTER(HMI_Display_Menu);
   BOTH(HMI_ValueStruct.LCD_DimmBright=20);EVENT(HMI_LCDDimm,ENCODER_DIFF_CW);ENTER(HMI_LCDDimm);
   assert(current::DIMM_SCREEN_BRIGHTNESS==177);
   NAV(HMI_Display_Menu,select_display,4);ENTER(HMI_Display_Menu);
   BOTH(HMI_ValueStruct.Dimm_Time=9);EVENT(HMI_DimmTime,ENCODER_DIFF_CW);ENTER(HMI_DimmTime);assert(current::TURN_OFF_TIME==10);
  #endif
  #if DWIN_PRINT_DONE_SOUND
   NAV(HMI_Display_Menu,select_display,DWIN_DIMM_MENU?5:2);ENTER(HMI_Display_Menu);
  #endif
  NAV(HMI_Display_Menu,select_display,0);ENTER(HMI_Display_Menu);assert(current::checkkey==Prepare&&current::select_prepare.now==current::PREPARE_CASE_DISPLAY);
  #if DWIN_ZHOME_MENU
   NAV(HMI_Prepare,select_prepare,current::PREPARE_CASE_ZHEIGHT);ENTER(HMI_Prepare);
   BOTH(HMI_ValueStruct.Z_height=24);EVENT(HMI_ZHeight,ENCODER_DIFF_CW);ENTER(HMI_ZHeight);
   assert(current::CZ_AFTER_HOMING==25&&current::checkkey==Prepare);
  #endif
  #if DWIN_CUSTOM_EXTRUDE
   NAV(HMI_Prepare,select_prepare,current::PREPARE_CASE_CUSTOM_EXTRUDE);ENTER(HMI_Prepare);
   assert(current::checkkey==CExtrude_Menu&&current::select_cextr.now==0);
   NAV(HMI_CExtrude_Menu,select_cextr,1);ENTER(HMI_CExtrude_Menu);
   BOTH(HMI_ValueStruct.E_Temp=210);EVENT(HMI_CustomExtrudeTemp,ENCODER_DIFF_CW);ENTER(HMI_CustomExtrudeTemp);
   assert(current::thermalManager.hot==211&&current::checkkey==CExtrude_Menu);
   NAV(HMI_CExtrude_Menu,select_cextr,2);ENTER(HMI_CExtrude_Menu);
   BOTH(HMI_ValueStruct.Extrusion_Length=49);EVENT(HMI_CustomExtrudeLength,ENCODER_DIFF_CW);ENTER(HMI_CustomExtrudeLength);
   assert(current::HMI_ValueStruct.Extrusion_Length==50);
   NAV(HMI_CExtrude_Menu,select_cextr,0);ENTER(HMI_CExtrude_Menu);assert(current::checkkey==Prepare);
  #endif
  NAV(HMI_Prepare,select_prepare,0);ENTER(HMI_Prepare);assert(current::checkkey==MainMenu);
  NAV(HMI_MainMenu,select_page,3);ENTER(HMI_MainMenu);assert(current::checkkey==Level);
  NAV(HMI_Level_Menu,select_cextr,current::LEVEL_CASE_TOTAL);EVENT(HMI_Level_Menu,ENCODER_DIFF_CW);
  #if BED_LEVEL_VISUALIZER
   ENTER(HMI_Level_Menu);assert(current::checkkey==BedLevelView);
   ENTER(HMI_BedLevelVisualizer);assert(current::checkkey==Level&&current::select_cextr.now==current::LEVEL_CASE_BEDVIS);
  #endif
  NAV(HMI_Level_Menu,select_cextr,0);ENTER(HMI_Level_Menu);assert(current::checkkey==MainMenu);
  ++cycles;
 }
 // Finish with explicit clamping and modeled Store/Load callback round-trip.
 limits_test=true;direction=1;
 NAV(HMI_MainMenu,select_page,2);ENTER(HMI_MainMenu);
 NAV(HMI_Control,select_control,CONTROL_CASE_TEMP);ENTER(HMI_Control);
 preset(0,TEMP_CASE_PLA,PLAPreheat);preset(1,TEMP_CASE_TPU,TPUPreheat);
 #if EXTRA_PREHEAT_LABELS
 preset(2,TEMP_CASE_PETG,PETGPreheat);preset(3,TEMP_CASE_ABS,ABSPreheat);
 #endif
 NAV(HMI_Temperature,select_temp,0);ENTER(HMI_Temperature);
 auto saved=current::ui;
 BOTH(ui.material_preset[0].hotend_temp=99);
 NAV(HMI_Control,select_control,CONTROL_CASE_LOAD);ENTER(HMI_Control);
 for(int p=0;p<4;++p)assert(current::ui.material_preset[p]==saved.material_preset[p]);
 std::cout<<events<<" event/state comparisons; "<<cycles<<" continuous multi-menu cycles\n";
}
'''

def matrix():
    cases=[('off',[])]+[(f'only-{n.lower()}',[n]) for n in FLAGS]
    # Every pair, including features under different parent menus.
    cases += [('pair-'+str(i)+'-'+str(j),[FLAGS[i],FLAGS[j]]) for i,j in itertools.combinations(range(len(FLAGS)),2)]
    cases += [('all-compatible',FLAGS),('production',['DWIN_PRINT_DONE_SOUND']),
              ('calibration',['DWIN_SKEW_MENU','BED_LEVEL_VISUALIZER','DWIN_DIMM_MENU','EXTRA_PREHEAT_LABELS'])]
    for name,on in cases:
        yield {'name':name,'flags':{n:int(n in on) for n in FLAGS},'AURA':0,'EVA01':0}
    # Native menu bodies have no AURA conditionals. Cross-check these nuisance
    # settings; full-TU ARM controls exercise their real includes and variants.
    for name,on in [('production',['DWIN_PRINT_DONE_SOUND']),('all-compatible',FLAGS)]:
        for aura,eva in [(1,0),(1,1)]:
            yield {'name':f'{name}-aura{aura}-eva{eva}','flags':{n:int(n in on) for n in FLAGS},'AURA':aura,'EVA01':eva}

    yield {'name':'legacy-all','flags':{n:1 for n in FLAGS}|{'DWIN_INPUT_SHAPING_MENU':1},'AURA':0,'EVA01':0}

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--output',type=Path,required=True);ap.add_argument('--case');ap.add_argument('--baseline',default=BASE);args=ap.parse_args();baseline=args.baseline
    args.output.mkdir(parents=True,exist_ok=True)
    rel='Marlin/src/lcd/dwin/creality/'
    old=subprocess.check_output(['git','show',baseline+':'+rel+'dwin.cpp'],cwd=ROOT,text=True)
    new=(ROOT/rel/'dwin.cpp').read_text();header=(ROOT/rel/'dwin.h').read_text()
    old_header=subprocess.check_output(['git','show',baseline+':'+rel+'dwin.h'],cwd=ROOT,text=True)
    assert old_header==header, 'Header/type changes require a separate fixture review'
    enum=header[header.index('enum processID'):header.index('};',header.index('enum processID'))+2]
    resources='\n'.join(l for l in header.splitlines() if re.match(r'\s*#define\s+(?:ICON(?:_|\s)|LANGUAGE_|font|Color_|Select_Color|All_Black|Line_Color|Rectangle_Color)',l))
    defaults={'HAS_HOTEND':1,'HAS_HEATED_BED':1,'HAS_FAN':1,'EEPROM_SETTINGS':1,'HAS_PREHEAT':1,'HAS_LEVELING':1,
              'HAS_ZOFFSET_ITEM':1,'HAS_BED_PROBE':0,'BABYSTEPPING':0,'HAS_WORKSPACE_OFFSET':0,'HAS_CLASSIC_JERK':0,
              'DWIN_INPUT_SHAPING_MENU':0,'DWIN_RENDER_THUMBNAIL':0,'DWIN_LCD_BEEP':1,'DWIN_PLR_MENU':0,
              'DWIN_CREALITY_320_LCD':1,'DWIN_CREALITY_480_LCD':0,'HEATER_0_MINTEMP':5,'BED_MINTEMP':5,'BED_MAX_TARGET':110,
              'EXTRUDE_MAXLENGTH_e':1000,'MINUNITMULT':10,'UNITFDIGITS':1,'MROWS':5,'VALUERANGE_X':172,
              'DWIN_FONT_HEAD':2,'HAS_ONESTEP_LEVELING':1,'ThumbMROWS':3,'TEMP_SET_OFFSET':2,'PRINT_SET_OFFSET':4,'JPN_OFFSET':-5,'TITLE_X':29,'TITLE_Y':1,'DWIN_WIDTH':240,
              'MENU_CHR_W':8,'DWIN_SCROLL_UP':1,'DWIN_SCROLL_DOWN':0,'USE_STRING_HEADINGS':1,'Language_Max':26,'SKEW_FACTOR_MIN':-1,'SKEW_FACTOR_MAX':1,
              'DEFAULT_KP':20,'DEFAULT_KI':1,'DEFAULT_KD':50,'DEFAULT_BED_KP':20,'DEFAULT_BED_KI':1,'DEFAULT_BED_KD':50}
    defaults['G28_STR']='"G28"'
    code=PREFIX+resources+'\n'+enum+'\n'+fixture(old,header,'old')+fixture(new,header,'current')+re.sub(r'current::((?:PREHEAT|TEMP|CONTROL|MOTION|PREPARE|LEVEL)_CASE_\w+)',r'\1',TEST)
    cpp=args.output/'replay.cpp';cpp.write_text(code)
    rows=[]
    for case in matrix():
        if args.case and args.case not in case['name']:continue
        flags=defaults|case['flags']|{'AURA':case['AURA'],'EVA01':case['EVA01']}
        exe=args.output/case['name'];cmd=['clang++','-std=c++17','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-ferror-limit=50','-I',str(ROOT),*[f'-D{k}={v}' for k,v in flags.items()],str(cpp),'-o',str(exe)]
        q=subprocess.run(cmd,capture_output=True,text=True);(args.output/(case['name']+'.compile.log')).write_text(q.stdout+q.stderr)
        if q.returncode:raise RuntimeError(q.stderr[:12000])
        q=subprocess.run([str(exe)],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
        (args.output/(case['name']+'.log')).write_text(q.stdout+q.stderr)
        if q.returncode:raise RuntimeError(case['name']+'\n'+q.stderr[:14000])
        rows.append(case|{'command':cmd,'result':q.stdout.strip(),'exit':q.returncode})
        print('PASS',case['name'],q.stdout.strip(),flush=True)
    old_rows=json.loads((args.output/'results.json').read_text())['cases'] if (args.output/'results.json').exists() else []
    byname={r['name']:r for r in old_rows};byname.update({r['name']:r for r in rows})
    (args.output/'results.json').write_text(json.dumps({'baseline':baseline,'source_sha256':hashlib.sha256(new.encode()).hexdigest(),'cases':list(byname.values())},indent=2)+'\n')
if __name__=='__main__':main()
