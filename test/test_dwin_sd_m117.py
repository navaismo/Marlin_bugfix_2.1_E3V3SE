#!/usr/bin/env python3
"""Replay real SD M117 and encoder handlers; panel/core boundaries are modeled."""
from pathlib import Path
import argparse
import ast
import json
import os
import re
import subprocess
from test_dwin_input_shaping import function

ROOT = Path(__file__).resolve().parents[1]
cli = argparse.ArgumentParser()
cli.add_argument('--source', type=Path, default=ROOT)
cli.add_argument('--output', type=Path, required=True)
cli.add_argument('--lcd-source', type=Path)
a = cli.parse_args()
a.output.mkdir(parents=True, exist_ok=True)
s = (a.lcd_source or a.source / 'Marlin/src/lcd/dwin/creality/dwin.cpp').read_text()
g = (a.source / 'Marlin/src/gcode/lcd/M117.cpp').read_text()
h = (a.source / 'Marlin/src/lcd/dwin/creality/dwin.h').read_text()
# Reuse the existing SD print replay mocks; never model the new guard itself.
tree = ast.parse((ROOT / 'test/test_dwin_sd_host_print.py').read_text())
prefix = next(ast.literal_eval(n.value) for n in tree.body if isinstance(n, ast.Assign)
              and any(isinstance(t, ast.Name) and t.id == 'STUBS' for t in n.targets))
prefix = prefix.replace('#define DWIN_RENDER_THUMBNAIL 1', '#define DWIN_RENDER_THUMBNAIL THUMBNAIL')
prefix = prefix.replace('Back_Main,MainMenu', 'Back_Main,MainMenu,M117Info,AdvancedPause,SafetyDialog,Prepare')
prefix = prefix.replace('bool printingIsPaused(){return card.paused;}',
    'bool alive=true,wait_for_user=false,job=false;bool isRunning(){return alive;}bool printJobOngoing(){return job;}bool printingIsPaused(){return card.paused;}')
prefix = prefix.replace('int progress=0,current=0', 'int alert_level=0;std::string status;void set_status(const char *s){if(!alert_level)status=s;}void reset_status(){alert_level=0;status="reset";}int progress=0,current=0')
prefix = prefix.replace('void Clear_Main_Window(){}', 'int full_clears=0;void Clear_Main_Window(){++full_clears;}')
prefix = prefix.replace('void Clear_Title_Bar(){}', 'void Clear_Title_Bar();')
prefix = prefix.replace('void Clear_Main_Window(){++full_clears;}', 'void Clear_Main_Window(){++full_clears;Clear_Title_Bar();}')
prefix = prefix.replace('void Draw_Tune_Menu(){}void Draw_ThumbTune_Menu(){}', 'void Draw_Tune_Menu(){Clear_Title_Bar();}void Draw_ThumbTune_Menu(){Clear_Title_Bar();}')
prefix = prefix.replace('void Show_JPN_print_title(){}void Show_JPN_pause_title(){}', 'static void Show_JPN_print_title();static void Show_JPN_pause_title();')
prefix = prefix.replace('void Goto_MainMenu(){checkkey=MainMenu;OctoRefresh=false;}', 'void Goto_MainMenu(){Clear_Title_Bar();checkkey=MainMenu;OctoRefresh=false;}')
prefix = prefix.replace('#define DWIN_ICON_Show(...)', 'int last_icon=-1,icon_calls=0;void DWIN_ICON_Show(int,int icon,int,int){last_icon=icon;++icon_calls;}')
prefix = prefix.replace('#define DWIN_Draw_String(...)', 'struct Text {int color,x,y;std::string value;};std::vector<Text> text;void DWIN_Draw_String(bool,bool,int,int color,int,int x,int y,const char *v){text.push_back({color,x,y,v});}')
prefix += r'''
#define HOST_ACTION_COMMANDS 1
#define DWIN_CREALITY_LCD 1
#define M9001_DRAW_PROTOCOL 0
#define font8x16 1
#define font6x12 0
#define DWIN_FONT_HEAD 1
#define Color_White 1
#define Color_Blue 2
#define Color_Bg_Blue 3
#define LANGUAGE_Info 1
#define LANGUAGE_Back 2
#define LANGUAGE_Main 3
#define LANGUAGE_Printing 4
#define LANGUAGE_Pausing 5
#define TITLE_X 0
#define TITLE_Y 0
#define MENU_CHR_W 8
#define MENU_CHAR_LIMIT 30
#define PENDING(N,T) (int32_t((N)-(T))<0)
constexpr int8_t M117_HEADER=-2;
int8_t shift_amt=0;millis_t shift_ms=0,now=100;
char shift_name[101]={};
millis_t millis(){return now;}
Selection select_file;
struct {char *string_arg=nullptr;}parser;
struct GcodeSuite {static void M117();};
void Draw_Back_First(){}
void send(const std::string &s){std::vector<char> b(s.begin(),s.end());b.push_back(0);parser.string_arg=b.data();GcodeSuite::M117();}
'''
prototype = re.search(r'void Goto_ThumbPrint\([^;]+;', h)[0]
code = prefix + prototype
for name in ['void Clear_Title_Bar(', 'static void Show_JPN_print_title(', 'static void Show_JPN_pause_title(',
             'void Init_SDItem_Shift(', 'static bool DWIN_PrintingIsPaused(', 'void Goto_ThumbPrint(',
             'static void DWIN_ResumePrint(', 'void HMI_Printing(',
             'void HMI_ThumbPrint(', 'void HMI_M117Info(', 'static void DWIN_UpdateM117(', 'void DWIN_Show_M117(']:
    if name == 'static void DWIN_UpdateM117(' and name not in s:
        # The old control has no expiry hook; it must fail ownership at the first M117.
        code += '\nstatic void DWIN_UpdateM117(millis_t) {}\n'
    else:
        code += '\n' + function(s, name)
if 'static void DWIN_UpdateM117(' in s:
    assert 'DWIN_UpdateM117(ms);' in function(s, 'void EachMomentUpdate(')
code += '\n' + function(g, 'void GcodeSuite::M117(')
code += r'''
void click(){if(checkkey==M117Info)HMI_M117Info();else if(checkkey==ThumbPrint)HMI_ThumbPrint();else if(checkkey==PrintProcess)HMI_Printing();}
void send_series(int owner){
 int before=full_clears,old_progress=ui.progress,old_layer=ui.current,old_total=ui.total;
 bool old_refresh=OctoRefresh,old_bottom=HMI_flag.Refresh_bottom_flag;
 for(int cycle=0;cycle<10;++cycle)for(const auto &msg:{std::string("Heating nozzle"),std::string(""),std::string(95,'x'),std::string("Layer 25"),std::string("Print cancelled")}){
  send(msg);assert(checkkey==owner&&full_clears==before);
  assert(OctoRefresh==old_refresh&&HMI_flag.Refresh_bottom_flag==old_bottom);
  assert(ui.progress==old_progress&&ui.current==old_layer&&ui.total==old_total);
 }
 parser.string_arg=nullptr;GcodeSuite::M117();assert(checkkey==owner&&full_clears==before);
}
void tick(){DWIN_UpdateM117(now);}
int main(){
 hasThumbnail=THUMBNAIL;OctoRefresh=false;card.printing=true;marlin.job=true;
 ui.progress=42;ui.current=14;ui.total=50;
 for(int cycle=0;cycle<20;++cycle){
  checkkey=THUMBNAIL?ThumbPrint:PrintProcess;int printing=checkkey;send_series(printing);
  assert(shift_amt==M117_HEADER&&text.back().y==4&&text.back().color==Color_Blue);
  auto before=text.size();int icons=icon_calls;now+=9999;tick();assert(text.size()==before&&icon_calls==icons);
  ++now;tick();assert(shift_amt==0&&last_icon==LANGUAGE_Printing&&icon_calls==icons+1);
  send("Next status");select_print.now=0;encoder=ENCODER_DIFF_ENTER;click();assert(checkkey==(THUMBNAIL?ThumbTune:Tune));
  assert(shift_amt==0);before=text.size();icons=icon_calls;send_series(checkkey);now+=20000;tick();assert(text.size()==before&&icon_calls==icons);
  if(THUMBNAIL)Goto_ThumbPrint(false);else Goto_PrintProcess();
  send_series(printing);select_print.now=1;encoder=ENCODER_DIFF_ENTER;click();assert(checkkey==(THUMBNAIL?ThumbPrint_window:Print_window));
  before=text.size();icons=icon_calls;send_series(checkkey);now+=20000;tick();assert(text.size()==before&&icon_calls==icons);
  card.paused=true;card.printing=false;marlin.job=false;checkkey=AdvancedPause;marlin.wait_for_user=true;Clear_Title_Bar();
  before=text.size();send_series(checkkey);now+=10000;tick();assert(text.size()==before);
  marlin.wait_for_user=false;checkkey=printing;send("Paused status");now+=10000;tick();assert(last_icon==LANGUAGE_Pausing);
  select_print.now=1;encoder=ENCODER_DIFF_ENTER;click();assert(checkkey==printing&&commands.back()=="M24");
  card.paused=false;card.printing=true;marlin.job=true;send_series(printing);
 }
 // Replacements restart the full ten-second deadline; long text never crosses the header.
 now=100;send("First");now+=9000;send(std::string(95,'x'));assert(text.back().value.size()==29&&text.back().x==4&&text.back().y==4);
 int icons=icon_calls;now+=9999;tick();assert(icon_calls==icons);++now;tick();assert(icon_calls==icons+1);
 // Deadline zero is valid at unsigned clock wrap (marker, not timestamp, owns state).
 now=uint32_t(0)-10000;send("Wrap");assert(shift_ms==0);now=uint32_t(0)-1;icons=icon_calls;tick();assert(icon_calls==icons);now=0;tick();assert(icon_calls==icons+1);
 // Empty/null strings keep core reset semantics and cannot replace the screen.
 auto before=text.size();send("");parser.string_arg=nullptr;GcodeSuite::M117();assert(text.size()==before);
 // Completion and other owners reject status and late deadline repainting.
 marlin.job=false;card.printing=card.paused=false;
 for(int state:{M117Info,ThumbPrint,PrintProcess}){checkkey=state;HMI_flag.done_confirm_flag=true;before=text.size();icons=icon_calls;send_series(state);now+=20000;tick();assert(text.size()==before&&icon_calls==icons);}
 HMI_flag.done_confirm_flag=false;
 for(int state:{Tune,ThumbTune,AdvancedPause,SafetyDialog,Prepare}){checkkey=state;Clear_Title_Bar();before=text.size();icons=icon_calls;send_series(state);now+=20000;tick();assert(text.size()==before&&icon_calls==icons);}
 checkkey=MainMenu;send("Ready");assert(checkkey==MainMenu&&shift_amt==M117_HEADER);now+=10000;tick();assert(last_icon==LANGUAGE_Main);
 for(int block=0;block<3;++block){
  send("Pending");before=text.size();icons=icon_calls;
  if(block==0)marlin.wait_for_user=true;else if(block==1)marlin.alive=false;else ui.alert_level=1;
  send("Do not replace");now+=10000;tick();assert(text.size()==before&&icon_calls==icons&&shift_amt==0);
  marlin.wait_for_user=false;marlin.alive=true;ui.alert_level=0;
 }
 // File-browser re-entry reclaims the shared buffer, offset, and deadline.
 send("Idle status");Clear_Title_Bar();assert(shift_amt==0);select_file.now=1;
 strcpy(shift_name,"a_filename_longer_than_thirty_characters.gcode");Init_SDItem_Shift();
 assert(shift_amt==0&&shift_ms==now+750);auto deadline=shift_ms;icons=icon_calls;now+=20000;tick();assert(shift_ms==deadline&&icon_calls==icons);
 shift_amt=-1;Clear_Title_Bar();tick();assert(shift_amt==-1); // Existing file-scroll sentinel is never an M117.
 marlin.job=true;checkkey=THUMBNAIL?ThumbPrint:PrintProcess;send_series(checkkey);
 select_print.now=2;encoder=ENCODER_DIFF_ENTER;click();assert(checkkey==(THUMBNAIL?ThumbPrint_window:Print_window));
}
'''
rows = []
for aura in (0, 1):
    for thumbnail in (0, 1):
        stem = a.output / f'aura{aura}-thumbnail{thumbnail}'
        source = stem.with_suffix('.cpp')
        source.write_text('#define OCTOPRINT_PLUGIN 0\n' + code)
        command = ['clang++', '-std=c++17', '-g', '-fsanitize=address,undefined',
                   '-DAURA=' + str(aura), '-DTHUMBNAIL=' + str(thumbnail),
                   '-I', str(a.source), str(source), '-o', str(stem)]
        compiled = subprocess.run(command, capture_output=True, text=True)
        stem.with_suffix('.compile.log').write_text(compiled.stdout + compiled.stderr)
        if compiled.returncode:
            raise RuntimeError(compiled.stderr)
        result = subprocess.run([str(stem)], capture_output=True, text=True,
                                env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
        stem.with_suffix('.log').write_text(result.stdout + result.stderr)
        rows.append({'aura': aura, 'thumbnail': thumbnail, 'exit': result.returncode,
                     'compile': command, 'source': str(a.source)})
(a.output / 'results.json').write_text(json.dumps(rows, indent=2) + '\n')
assert all(row['exit'] == 0 for row in rows), rows
print('PASS 4 SD header configurations: blue/10s/replacement/wrap/owners/file-browser reuse; 20 continuous navigation cycles; actual bodies, modeled IO')
