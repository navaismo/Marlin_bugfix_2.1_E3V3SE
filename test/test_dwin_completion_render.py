#!/usr/bin/env python3
"""Execute real host completion paths; pixels, clock, transport and host IO are modeled.
The buffered-panel model checks explicit refresh ordering, not measured TJC behavior.
"""
from pathlib import Path
import os,subprocess,argparse,json
from test_dwin_input_shaping import function
cli=argparse.ArgumentParser();cli.add_argument('--output',type=Path,required=True);args=cli.parse_args()
R=Path(os.environ.get('DWIN_TEST_ROOT',Path(__file__).resolve().parents[1]));O=args.output;O.mkdir(parents=True,exist_ok=True)
s=(R/'Marlin/src/lcd/dwin/creality/dwin.cpp').read_text();host=(R/'Marlin/src/e3v3se/OctoHost.cpp').read_text();io=(R/'Marlin/src/e3v3se/LcdDrawIO.cpp').read_text()
prefix=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdio>
#include <iostream>
#include "Marlin/src/core/macros.h"
#define M9001_DRAW_PROTOCOL 1
#define DWIN_RENDER_THUMBNAIL 1
#define OCTOPRINT_PLUGIN 1
#define DWIN_PRINT_DONE_SOUND SOUND_FEATURE
#define DWIN_CREALITY_320_LCD 1
#define ADVANCED_PAUSE_FEATURE 1
#define HAS_MEDIA 0
#define HAS_FILAMENT_SENSOR 1
#define HAS_ONESTEP_LEVELING 0
#define F(V) V
#define PENDING(N,T) (int32_t((N)-(T))<0)
#define ELAPSED(N,T) (int32_t((N)-(T))>=0)
#define SERIAL_ECHOLN(...)
#define SERIAL_ECHOLNPGM(...) do {++serial_lines;} while(0)
#define BEEPER_PIN 1
#define HIGH 1
#define LOW 0
#define WRITE(P,V) pins.push_back({now,bool(V)})
bool DWIN_TransmitIdle(){return true;}
using millis_t=uint32_t;static uint32_t now=100;uint32_t millis(){return now;}
int serial_lines=0;
enum {MainMenu,SelectFile,Prepare,Tune,AdvancedPause,M117Info,ThumbPrint,ThumbTune,ThumbPrintSpeed,ThumbETemp,ThumbEFlow,ThumbBedTemp,ThumbFanSpeed,ThumbHomeoffset,ThumbPrint_window,HostCanvas,SafetyDialog};
enum ENCODER_DiffState {ENCODER_DIFF_NO,ENCODER_DIFF_CW,ENCODER_DIFF_CCW,ENCODER_DIFF_ENTER};
ENCODER_DiffState event=ENCODER_DIFF_NO;ENCODER_DiffState get_encoder_state(){auto e=event;event=ENCODER_DIFF_NO;return e;}
constexpr int DWIN_WIDTH=240,DWIN_HEIGHT=320,STATUS_Y=260,Color_Bg_Black=0,Color_Bg_Blue=3,Color_White=1,Color_Yellow=4,Color_Blue=3,
 DWIN_FONT_HEAD=1,font6x12=0,font8x16=1,MENU_CHAR_LIMIT=30,MENU_CHR_W=8,PROGRESS_SCALE=100,Language_Max=1,
 LANGUAGE_LEVEL_FINISH=2,LANGUAGE_Confirm=3,LANGUAGE_Info=4,LANGUAGE_Back=5,LANGUAGE_Main=6,TITLE_X=27,TITLE_Y=4,OK_BUTTON_X=79,
 Background_ICON=10,BG_PRINTING_CIRCLE_MIN=100,ICON_PERCENT_X=75,ICON_PERCENT_Y=50,MAX_SCREEN_BRIGHTNESS=230;
int checkkey=ThumbPrint;bool hasThumbnail=true,OctoRefresh=true,isPaused=false,dwin_abort_flag=false,serial_connection_active=true;
char title[50]="cube.gcode",shift_name[101]={},visibleText[31]={};uint8_t scrollOffset=0;uint32_t lastScrollTime=0;const int scrollDelay2=250;
struct {bool pause_flag=false,pause_action=false,done_confirm_flag=false,print_finish=false,Refresh_bottom_flag=false;int language=0;}HMI_flag;
struct {bool enabled=false;}EncoderRate;
struct {bool alive=true,running=false,paused=false,wait_for_user=false;bool isRunning(){return alive;}bool printJobOngoing(){return running;}
 bool printingIsPaused(){return paused;}void end_waiting(){wait_for_user=false;}}marlin;
struct {bool queued=false;bool has_blocks_queued(){return queued;}}planner;
struct {bool isActive(){return false;}}rtg;
struct {uint32_t duration(){return 720;}}print_job_timer;
struct UI {int progress=6734,layer=17,total=40,remaining=600,aborts=0;
 void set_progress(int v){progress=v;}int get_progress_percent(){return progress/100;}int get_progress_permyriad(){return progress;}
 void set_current_layer(int v){layer=v;}int get_current_layer(){return layer;}int get_total_layer_count(){return total;}
 void set_remaining_time(int v){remaining=v;}void set_total_layers(int v){total=v;}void set_print_time(uint32_t){}
 void progress_reset(){progress=0;}void abort_print(){++aborts;marlin.running=marlin.paused=false;}}ui;
struct Selection{int now=0;void reset(){now=0;}void set(int v){now=v;}}select_page;
struct Pin{uint32_t at;bool on;};std::vector<Pin>pins;
std::array<int,240*320> pixels{},visible{};std::vector<std::string>commands;int flushes=0;
void rect(int color,int x0,int y0,int x1,int y1){for(int y=std::max(0,y0);y<=std::min(319,y1);++y)for(int x=std::max(0,x0);x<=std::min(239,x1);++x)pixels[y*240+x]=color;}
void DWIN_Draw_Rectangle(int,int color,int x0,int y0,int x1,int y1){commands.push_back("rectangle");rect(color,x0,y0,x1,y1);}
void DWIN_Draw_String(bool,bool,int,int,int,int x,int y,const char*){commands.push_back("text");rect(50,x,y,x+7,y+7);}
void DWIN_ICON_Show(int,int icon,int x,int y){commands.push_back("icon");rect(10+icon,x,y,x+7,y+7);}
void DWIN_ICON_Not_Filter_Show(int lib,int icon,int x,int y){commands.push_back("icon");rect(lib==Background_ICON?100:10+icon,x,y,x+7,y+7);}
void DWIN_UpdateLCD(){++flushes;commands.push_back("refresh");visible=pixels;}
void Clear_Title_Bar(){rect(0,0,0,239,24);}
namespace LcdDraw {bool busy=false;bool active(){return busy;}void cancel(){busy=false;}}
namespace HostPrint {uint32_t total_minutes;void clear_status();void finish_fields();bool finish_pending();void draw_title();void refresh(bool=false);}
void Clear_Main_Window(){LcdDraw::cancel();Clear_Title_Bar();rect(0,0,25,239,259);}
void Draw_Mid_Status_Area(bool update){HMI_flag.Refresh_bottom_flag=false;rect(60,0,260,239,319);if(update)DWIN_UpdateLCD();}
void Draw_Back_First(){rect(20,0,26,10,50);}void Draw_Print_Time(){}void Draw_Print_ProgressRemain(){}void Draw_Layer_Number(bool){}
void ICON_Tune(){}void ICON_Pause(){}void ICON_Continue(){}void ICON_Stop(){}
void Goto_MainMenu(){ui.set_progress(0);ui.set_current_layer(0);ui.set_total_layers(0);HostPrint::total_minutes=0;HostPrint::clear_status();hasThumbnail=OctoRefresh=isPaused=false;checkkey=MainMenu;Clear_Main_Window();}
void DWIN_HostCanvas(){HostPrint::clear_status();OctoRefresh=false;HMI_flag.Refresh_bottom_flag=true;checkkey=HostCanvas;rect(0,0,0,239,319);DWIN_UpdateLCD();}
namespace LcdDrawIO {bool begin_fullscreen();}
struct Parser {char key=0;uint32_t value=1;const char*string_arg="new.gcode";
 bool seen(char c){return key==c;}bool seenval(char c){return seen(c);}bool boolval(char c){return seen(c)&&value;}
 bool value_bool(){return value;}int value_int(){return value;}uint32_t value_ulong(){return value;}uint16_t value_ushort(){return value;}
 uint8_t value_byte(){return value;}float value_float(){return value;}}parser;
struct GcodeSuite {static void M9000();};
void Goto_ThumbPrint(bool=true);
'''
# Namespace helpers from production source; forward declarations only in the model.
prefix=prefix.replace('namespace HostPrint {uint32_t total_minutes;', 'namespace HostPrint {extern uint32_t total_minutes;')
prefix=prefix.replace('void clear_status();void finish_fields();bool finish_pending();','void clear_status();void finish_fields();bool finish_pending();uint16_t title_color();')
code=prefix
start=s.index('  namespace PrintDoneSound {');code+='\n#if ENABLED(DWIN_PRINT_DONE_SOUND)\n'+s[start:s.index('\n#endif',start)]+'\n#endif\n'
for name in ['octo_make_name_without_ext','Draw_OctoTitle','octoUpdateScroll','Clear_Below_Area','Clear_Thumb_UpperArea','Draw_Print_ProgressBar']:
 code+='\n'+function(s,'void '+name+'(')
start=s.index('  namespace HostPrint {',s.index('void Goto_ThumbPrint('));code+='\n'+s[start:s.index('\n#endif',start)]
start=host.index('namespace HostPrint {');code+='\n'+host[start:host.index('\n#endif',start)]
for name in ['Goto_ThumbPrint','Goto_ThumbFinish','HMI_M117Info','DWIN_Show_M117']:
 code+='\n'+function(s,'void '+name+'(')
code+='\nnamespace LcdDrawIO {\n'+function(io,'bool begin_fullscreen(')+'\n}\n'
code+='\n'+function(host,'static void copy_title(')+'\n'+function(host,'void GcodeSuite::M9000(')
code+=r'''
void tick(){HostPrint::update_title();HostPrint::update_finish();if(OctoRefresh&&checkkey==ThumbPrint)HostPrint::refresh();
 #if ENABLED(DWIN_PRINT_DONE_SOUND)
 PrintDoneSound::tick();
 #endif
}
void command(char key,int value=1){parser.key=key;parser.value=value;GcodeSuite::M9000();}
void start(bool sound){
 #if ENABLED(DWIN_PRINT_DONE_SOUND)
 PrintDoneSound::cancel();PrintDoneSound::enabled=sound;
 #endif
 HMI_flag.done_confirm_flag=false;checkkey=ThumbPrint;hasThumbnail=OctoRefresh=true;rect(0,0,0,239,319);rect(70,12,25,107,120);pins.clear();commands.clear();
}
void done(){command('F');}
void settle(){for(int n=0;n<1100;++n){++now;tick();}}
void complete(){assert(checkkey==M117Info&&HMI_flag.done_confirm_flag);assert(pixels[225*240+79]==13);assert(pixels[27*240+125]==100);}
int main(int argc,char**argv){assert(argc==2);std::string test=argv[1];start(true);
 if(test=="final-refresh") {done();assert(!commands.empty()&&commands.back()=="refresh");assert(visible[225*240+79]==13&&visible[27*240+125]==100);}
 else if(test=="finish-fields-refresh"){done();settle();assert(commands.back()=="refresh");complete();}
 else if(test=="full-menu-clear"){checkkey=Tune;rect(77,0,25,119,122);done();assert(pixels[34*240+5]==0&&pixels[55*240+42]==0);complete();}
 else if(test=="thumbnail-preserved"){done();settle();assert(pixels[50*240+30]==70);complete();}
 else if(test=="thumb-tune"){checkkey=ThumbTune;EncoderRate.enabled=true;rect(77,0,123,239,259);done();settle();complete();assert(pixels[205*240+5]==0&&!EncoderRate.enabled);}
 else if(test=="pause-resume"){HostPrint::set_paused(true);HostPrint::set_paused(false);done();settle();complete();}
 else if(test=="after-m600"){checkkey=AdvancedPause;HostPrint::set_paused(true);checkkey=ThumbPrint;HostPrint::set_paused(false);done();settle();complete();}
 else if(test=="paused-safety"){checkkey=AdvancedPause;marlin.wait_for_user=true;auto before=pixels;done();assert(checkkey==AdvancedPause&&pixels==before);}
 else if(test=="killed-safety"){marlin.alive=false;checkkey=SafetyDialog;auto before=pixels;done();assert(checkkey==SafetyDialog&&pixels==before);}
 else if(test=="safety-after-finish"){done();checkkey=SafetyDialog;rect(88,0,0,239,319);auto before=pixels;settle();assert(checkkey==SafetyDialog&&pixels==before);}
 else if(test=="kill-after-finish-same-state"){done();marlin.alive=false;rect(88,0,0,239,319);auto before=pixels;settle();assert(pixels==before);}
 else if(test=="diagnostic-query"){done();auto before=pixels;int count=serial_lines;command('Q');assert(pixels==before);
 assert(serial_lines==count); // Temporary Q1 is removed, including diagnostic builds.
 }
 else if(test=="pending-draw"){LcdDraw::busy=true;done();assert(!LcdDraw::active());settle();complete();}
 else if(test=="late-progress"){done();command('P',20);command('L',81);command('H',240);command('E',91);command('D');HostPrint::set_paused(true);settle();complete();assert(!OctoRefresh);}
 else if(test=="late-m117"){done();char msg[]="Print finished";DWIN_Show_M117(msg);settle();complete();}
 else if(test=="duplicate-finish"){done();auto before=commands.size();done();assert(commands.size()==before);settle();complete();}
 else if(test=="reconnect"){done();command('A');assert(checkkey==M117Info);settle();complete();}
 else if(test=="canvas-admission"){done();auto before=pixels;assert(!LcdDrawIO::begin_fullscreen());assert(checkkey==M117Info&&pixels==before);}
 else if(test=="encoder-rotation"){done();event=ENCODER_DIFF_CW;HMI_M117Info();complete();event=ENCODER_DIFF_CCW;HMI_M117Info();complete();}
 else if(test=="confirm"){done();event=ENCODER_DIFF_ENTER;HMI_M117Info();assert(checkkey==MainMenu&&!HMI_flag.done_confirm_flag);settle();assert(checkkey==MainMenu);}
 else if(test=="cancel-new-job"){done();char msg[]="Print cancelled";DWIN_Show_M117(msg);assert(checkkey==MainMenu&&!HMI_flag.done_confirm_flag);command('S');assert(checkkey==ThumbPrint&&!HMI_flag.done_confirm_flag&&OctoRefresh);done();settle();complete();}
 else if(test=="new-job"){done();command('S');assert(checkkey==ThumbPrint&&!HMI_flag.done_confirm_flag&&OctoRefresh);}
 else if(test=="bottom-bar"){done();settle();for(int y=260;y<320;++y)for(int x=0;x<240;++x)assert(pixels[y*240+x]==60);rect(61,20,280,30,290);settle();assert(pixels[285*240+25]==61);}
 else if(test=="buzzer-on"||test=="buzzer-off"){start(test=="buzzer-on");done();settle();complete();
 #if ENABLED(DWIN_PRINT_DONE_SOUND)
 assert(pins.size()==(test=="buzzer-on"?6:0));if(!pins.empty())assert(!pins.back().on);
 #else
 assert(pins.empty());
 #endif
 }
 else assert(false);
 std::cout<<"PASS "<<test<<"\n";
}
'''
cpp=O/'completion.cpp';cpp.write_text(code)
cases=['final-refresh','finish-fields-refresh','full-menu-clear','thumbnail-preserved','thumb-tune','pause-resume','after-m600','paused-safety','killed-safety','safety-after-finish','kill-after-finish-same-state','diagnostic-query','pending-draw','late-progress','late-m117','duplicate-finish','reconnect','canvas-admission','encoder-rotation','confirm','cancel-new-job','new-job','bottom-bar','buzzer-on','buzzer-off']
rows=[]
for variant in range(4):
 flag=variant%2;diag=variant//2
 exe=O/f'completion-{variant}';cmd=['clang++','-std=c++17','-O1','-g','-fsanitize=address,undefined','-I',str(R),f'-DSOUND_FEATURE={flag}',f'-DAURA_DIAGNOSTICS={diag}',str(cpp),'-o',str(exe)]
 p=subprocess.run(cmd,capture_output=True,text=True);(O/f'compile-{variant}.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 for case in cases:
  p=subprocess.run([str(exe),case],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1'))
  (O/f'{variant}-{case}.log').write_text(p.stdout+p.stderr);rows.append({'feature_sound':flag,'diagnostics':diag,'case':case,'exit':p.returncode,'pass':p.returncode==0});print(('PASS' if p.returncode==0 else 'FAIL'),flag,case,flush=True)
(O/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
print('Native actual-function replay; LCD pixels/refresh contract and external IO modeled. No physical rendering claim.')
raise SystemExit(0 if all(r['pass'] for r in rows) else 1)
