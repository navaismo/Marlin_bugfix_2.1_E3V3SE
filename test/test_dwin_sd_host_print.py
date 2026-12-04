#!/usr/bin/env python3
"""Replay the production SD/host print controls and LCD update branches (#101)."""
from pathlib import Path
import re
import subprocess
import tempfile
from test_dwin_input_shaping import function

ROOT = Path(__file__).resolve().parents[1]
STUBS = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <initializer_list>
#include "Marlin/src/core/macros.h"
#define DWIN_RENDER_THUMBNAIL 1
#define DWIN_CREALITY_320_LCD 1
#define POWER_LOSS_RECOVERY 0
#define DWIN_PRINT_DONE_SOUND 0
#define ACTION_ON_CANCEL "cancel"
#define F(V) V
#define PSTR(V) V
#define DWIN_Draw_String(...)
#define DWIN_ICON_Show(...)
#define DWIN_ICON_Not_Filter_Show(...)
#define DWIN_Draw_Rectangle(...)
#define PROGRESS_SCALE 1
#define ELAPSED(M,S) (int32_t((M)-(S))>=0)
#define Language_Max 10
#define DWIN_REMAIN_TIME_UPDATE_INTERVAL 20000
#define FEEDING_DEF_DISTANCE 40
#define FEEDING_DEF_SPEED 3
#define MROWS 5
#define ThumbMROWS 4
#define Color_Yellow 0
#define Color_Bg_Black 0
#define CLEAR_50_X 0
#define CLEAR_50_Y 0
#define DWIN_WIDTH 240
#define STATUS_Y 320
#define BG_NOZZLE_MIN 0
#define BG_BED_MIN 0
using millis_t=uint32_t;
enum { PrintProcess,ThumbPrint,Tune,ThumbTune,Print_window,ThumbPrint_window,Back_Main,MainMenu };
enum ENCODER_DiffState { ENCODER_DIFF_NO,ENCODER_DIFF_CW,ENCODER_DIFF_CCW,ENCODER_DIFF_ENTER };
ENCODER_DiffState encoder=ENCODER_DIFF_ENTER;
ENCODER_DiffState get_encoder_state(){return encoder;}
int checkkey=ThumbPrint,index_tune=0,thumb_index_tune=0;
bool OctoRefresh=false,isPaused=false,hasThumbnail=true,dwin_abort_flag=false,serial_connection_active=false;
struct {
 bool pause_action=false,Level_check_start_flag=false,done_confirm_flag=false;
 bool Refresh_bottom_flag=false,select_flag=false,pause_flag=false;
 bool cloud_printing_flag=false,filement_resume_flag=false,home_flag=false;
 bool disallow_recovery_flag=false,print_finish=false;int language=0;
 int Auto_PID_Value[2]={};
} HMI_flag;
struct { int show_mode=0,Auto_PID_Value[2]={}; } HMI_ValueStruct;
struct Selection {
 int now=0;
 bool inc(int n){if(now<n-1){++now;return true;}return false;}
 bool dec(){if(now){--now;return true;}return false;}
 void reset(){now=0;}void set(int n){now=n;}
} select_print,select_tune,select_page;
struct {
 bool printing=true,paused=false,aborted=false;
 bool isPrinting(){return printing;}void abortFilePrintSoon(){aborted=true;}
} card;
struct {
 bool printingIsPaused(){return card.paused;}
 void end_waiting(){}
} marlin;
int purges=0,progress_draws=0,layer_draws=0,last_layer=-1,host_updates=0;
int elapsed_draws=0,host_time_draws=0,layer_total=-1;
std::vector<std::string> messages,commands;
void serial(const char *s){messages.emplace_back(s);}
#define SERIAL_ECHOLNPGM(V) serial(V)
#define SERIAL_ECHOLN(V) serial(V)
struct {
 int progress=0,current=0,total=500,remaining=600,resets=0;
 void progress_reset(){progress=0;++resets;}
 int get_current_layer(){return current;}int get_total_layer_count(){return total;}
 int get_progress_permyriad(){return progress*100;}
 void set_current_layer(int n){current=n;}
 void set_progress_done(){progress=100;}
 void reset_remaining_time(){remaining=0;}void total_time_reset(){}
} ui;
void Draw_Print_ProgressBar(){++progress_draws;}
void Draw_Layer_Number(bool=false){++layer_draws;last_layer=ui.current;layer_total=ui.total;}
void Draw_Print_ProgressElapsed(){++elapsed_draws;}
void Draw_Print_Time(){++host_time_draws;}
void Draw_Print_ProgressRemain(){}
void Draw_Mid_Status_Area(bool){}
void Clear_Title_Bar(){}
void Clear_Below_Area(){}
void Draw_OctoTitle(const char*){}
char title[]="Host";
namespace HostPrint {void draw_title(){}}
void ICON_Tune(){}void ICON_Continue(){}void ICON_Pause(){}void ICON_Stop(){}
void Show_JPN_print_title(){}void Show_JPN_pause_title(){}
void Draw_Tune_Menu(){}void Draw_ThumbTune_Menu(){}
void Popup_window_PauseOrStop(){}void ThumbPopup_PauseOrStop(){}
void Draw_Select_Highlight(bool v){HMI_flag.select_flag=v;}
void Popup_Window_Home(bool){}void HMI_ResetLanguage(){}void Save_Auto_PID_Value(){}
void Clear_Main_Window(){}void delay(int){}void DWIN_UpdateLCD(){}
void DWIN_OctoUpdate(){++host_updates;}
void Goto_PrintProcess(){checkkey=PrintProcess;}
void Goto_MainMenu(){checkkey=MainMenu;OctoRefresh=false;}
struct {void cancel(){}} hostui;
struct {void reset(){}void save(){}} settings;
struct {void reboot(){}} hal;
struct {bool disabled=false;void finish_and_disable(){disabled=true;}void synchronize(){}} planner;
struct {bool off=false;void disable_all_heaters(){off=true;}void setTargetHotend(int,int){}void setTargetBed(int){}void zero_fan_speeds(){}} thermalManager;
struct {uint32_t value=60;} elapsed;
using duration_t=decltype(elapsed);
struct {void stop(){}void reset(){}duration_t duration(){return elapsed;}} print_job_timer;
void pause_resume_feedstock(int,int){++purges;}
void run(const char *s){commands.emplace_back(s);if(!strcmp(s,"M25")){card.paused=true;card.printing=false;}}
#define RUN_AND_WAIT_GCODE_CMD(V,...) run(V)
struct {void inject(const char *s){commands.emplace_back(s);}} queue;
'''
MAIN = r'''
void reset(bool thumbnail) {
 HMI_flag={};HMI_ValueStruct={};hasThumbnail=thumbnail;
 OctoRefresh=false;isPaused=false;card={};card.printing=true;
 commands.clear();messages.clear();purges=0;ui.progress=37;ui.current=14;ui.total=500;
 ui.remaining=600;ui.resets=0;progress_draws=layer_draws=0;planner.disabled=false;
 thermalManager.off=false;checkkey=thumbnail?ThumbPrint:PrintProcess;
}
void click_print(){if(hasThumbnail) HMI_ThumbPrint();else HMI_Printing();}
int main() {
 for(bool connected : {false,true}) for(bool thumbnail : {false,true}) {
  reset(thumbnail);serial_connection_active=connected;
  if(thumbnail){OctoRefresh=OCTOPRINT_PLUGIN;Goto_ThumbPrint(true);assert(!OctoRefresh);ui.progress=37;}
  const int progress=37+int(connected)*10+int(thumbnail);ui.progress=progress;
  tick();assert(progress_draws>0 && last_layer==14 && layer_total==500);
  ui.current=15;tick();assert(last_layer==15); // Unchanged percentage must not hide layer changes.
  select_print.now=0;click_print();assert(!OctoRefresh);
  if(thumbnail)Goto_ThumbPrint(false);else Goto_PrintProcess();
  assert(ui.progress==progress && ui.current==15 && ui.total==500);
  select_print.now=1;HMI_flag.select_flag=false;click_print();assert(HMI_flag.select_flag);
  HMI_PauseOrStop();assert(commands==std::vector<std::string>{"M25"});
  assert(messages.empty());
  HMI_flag.pause_action=false; // The unchanged parking/purge flow owns this latch.
  click_print();assert(commands.back()=="M24" && purges==1 && messages.empty());
  card.paused=false;card.printing=true;
  select_print.now=2;click_print();HMI_PauseOrStop();assert(card.aborted && thermalManager.off);
  reset(thumbnail);card.printing=false;HMI_flag.print_finish=true;tick();
  assert(HMI_flag.done_confirm_flag && !HMI_flag.print_finish && planner.disabled);
  assert(ui.progress==100 && ui.current==500 && ui.remaining==0);
 }
 #if OCTOPRINT_PLUGIN
 reset(true);card.printing=false;Goto_ThumbPrint(true,true);assert(OctoRefresh);
 select_print.now=0;click_print();assert(OctoRefresh && checkkey==ThumbTune);
 host_tick();assert(host_updates==0); // Never paint over Tune or a dialog.
 Goto_ThumbPrint(false);assert(OctoRefresh);
 messages.clear();commands.clear();select_print.now=1;click_print();HMI_PauseOrStop();
 assert(isPaused && commands.empty());
 assert(messages[0]=="M9000 pause-job");
 messages.clear();click_print();assert(!isPaused && commands.empty() && purges==0);
 assert(messages[0]=="M9000 resume-job");
 select_print.now=2;click_print();HMI_PauseOrStop();
 assert(!card.aborted && !thermalManager.off);
 bool cancel=false;for(auto &s:messages)cancel|=s=="M9000 cancel-job";assert(cancel);
 #endif
}
'''


def main():
    source = (ROOT/'Marlin/src/lcd/dwin/creality/dwin.cpp').read_text()
    header = (ROOT/'Marlin/src/lcd/dwin/creality/dwin.h').read_text()
    prototype = re.search(r'void Goto_ThumbPrint\([^;]+;', header)[0]
    functions = '\n'.join(function(source, name) for name in (
        'static bool DWIN_PrintingIsPaused(', 'void Goto_ThumbPrint(',
        'static void DWIN_ResumePrint(', 'void HMI_Printing(',
        'void HMI_ThumbPrint(', 'void HMI_PauseOrStop('))
    with tempfile.TemporaryDirectory() as folder:
        src, exe = Path(folder)/'print.cpp',Path(folder)/'print'
        for host in (0, 1):
            prefix = STUBS+f'\n#define OCTOPRINT_PLUGIN {host}\n'
            # Only extract the real SD update blocks; mock LCD, card, timer and motion boundaries.
            pre = subprocess.run(['g++','-E','-P','-x','c++','-I',str(ROOT),'-'],
                input=prefix+function(source,'void EachMomentUpdate('),text=True,capture_output=True,check=True).stdout
            completion = function(pre,'if (checkkey == PrintProcess || checkkey == ThumbPrint)')
            progress = function(pre,'if (card.isPrinting() && (checkkey == PrintProcess || checkkey == ThumbPrint))')
            host_tick = (re.search(r'if \(serial_connection_active[^;]+DWIN_OctoUpdate\(\);', pre)[0] if host else '')
            src.write_text(prefix+prototype+'\n'+functions+'\nvoid tick(){const millis_t ms=30000;'+completion+progress+'}\nvoid host_tick(){'+host_tick+'}\n'+MAIN)
            subprocess.run(['g++','-std=c++17','-fsanitize=undefined','-I',str(ROOT),str(src),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    print('PASS SD/host print entry, Tune, unchanged-percent layers, Pause/Resume/Stop and EOF; SD/host builds')


if __name__ == '__main__':
    main()
