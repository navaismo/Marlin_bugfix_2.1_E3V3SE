#!/usr/bin/env python3
"""Real production LCD function replay; panel transport and host clock are mocked."""
from pathlib import Path
import ast,os,subprocess,tempfile
from test_dwin_input_shaping import function
ROOT=Path(os.environ.get('DWIN_TEST_ROOT',Path(__file__).resolve().parents[1]))
s=(ROOT/'Marlin/src/lcd/dwin/creality/dwin.cpp').read_text()
base=ast.parse((ROOT/'test/test_dwin_host_status.py').read_text())
prefix=next(ast.literal_eval(n.value) for n in base.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='prefix' for t in n.targets))
prefix=prefix.replace('void ICON_Tune(){}','int control_draws=0;void ICON_Tune(){++control_draws;}')
prefix=prefix.replace('void Draw_Print_ProgressBar(){}','int progress_draws=0;void Draw_Print_ProgressBar(){++progress_draws;}')
prefix=prefix.replace('void Clear_Below_Area(){}','int below_clears=0;void Clear_Below_Area(){++below_clears;}')
prefix=prefix.replace('void refresh(bool){}','void refresh(bool){}void finish_fields(){}')
prefix=prefix.replace('void progress_reset(){','void set_progress(int v){progress=v;}void set_current_layer(int v){layer=v;}int get_total_layer_count(){return total;}void set_remaining_time(int v){remaining=v;}void progress_reset(){')
prefix=prefix.replace('bool printJobOngoing(){', 'bool isRunning(){return true;}bool wait_for_user=false;bool printJobOngoing(){')
prefix+=r'''
constexpr int LANGUAGE_LEVEL_FINISH=2,LANGUAGE_Confirm=3,OK_BUTTON_X=10,Language_Max=1;
struct {bool enabled=false;}EncoderRate;
void Clear_Thumb_UpperArea(){}
void DWIN_ICON_Not_Filter_Show(int,int,int,int){}
void DWIN_Draw_Rectangle(int,int,int,int,int,int){}
Selection select_page_for_test;
'''
code=prefix
for name in ('octo_make_name_without_ext','Draw_OctoTitle','octoUpdateScroll'):
 code+='\n'+function(s,'void '+name+'(')
a=s.index('  namespace HostPrint {',s.index('void Goto_ThumbPrint('));b=s.index('\n#endif',a)
code+='\n'+s[a:b]
for name in ('Goto_ThumbPrint','Goto_ThumbFinish','DWIN_Show_M117'):
 code+='\n'+function(s,'void '+name+'(')
code+=r'''
int main(){
 // Completion owns its layout even when Marlin's timer already stopped.
 marlin.running=marlin.paused=false;isPaused=false;checkkey=ThumbPrint;
 drawing=true;Goto_ThumbFinish();assert(!drawing);assert(checkkey==M117Info&&HMI_flag.done_confirm_flag&&!OctoRefresh);
 int before=full_clears,bc=below_clears,pd=progress_draws;
 char late[]="Print finished";DWIN_Show_M117(late);
 assert(full_clears==before&&checkkey==M117Info&&HMI_flag.done_confirm_flag);
 // Duplicate host F events cannot clear the layout/restart pending row drawing.
 Goto_ThumbFinish();assert(below_clears==bc&&progress_draws==pd);
 // Explicit dismissal restores the original idle message behavior.
 HMI_flag.done_confirm_flag=false;hasThumbnail=false;Goto_MainMenu();
 DWIN_Show_M117(late);assert(full_clears==before+2&&checkkey==M117Info);
 // New print entry resets completion ownership and resumes title-only messages.
 hasThumbnail=true;HMI_flag.done_confirm_flag=false;marlin.running=true;
 Goto_ThumbPrint(false);bc=full_clears;
 char heat[]="Heating nozzle";DWIN_Show_M117(heat);
 assert(checkkey==ThumbPrint&&full_clears==bc&&OctoRefresh);
 // A completed screen remains protected even if a stale paused notification exists.
 Goto_ThumbFinish();HostPrint::set_paused(false);bc=full_clears;
 DWIN_Show_M117(heat);assert(full_clears==bc&&checkkey==M117Info);
 // Cancel retains priority over completion ownership.
 char cancel[]="Print cancelled";DWIN_Show_M117(cancel);
 assert(checkkey==MainMenu&&!HMI_flag.done_confirm_flag&&!OctoRefresh);
}
'''
with tempfile.TemporaryDirectory(prefix='aura-lcd-lifecycle-') as folder:
 p=Path(folder)/'lcd.cpp';p.write_text(code);binary=p.with_suffix('')
 subprocess.run(['clang++','-std=c++17','-g','-fsanitize=address,undefined','-I',str(ROOT),str(p),'-o',str(binary)],check=True)
 subprocess.run([str(binary)],check=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
print('PASS completion/M117 ownership, duplicate F, dismissal, new job, stale resume and cancel; actual LCD bodies, simulated IO')
