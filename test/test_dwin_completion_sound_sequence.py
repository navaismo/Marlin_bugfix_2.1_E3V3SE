#!/usr/bin/env python3
"""Actual production B3 sound/renderer and UART-idle expression, modeled IO.
No panel/electrical measurements. Preserve old framebuffer contracts too.
"""
from pathlib import Path
import argparse,subprocess,os,json,sys
from test_dwin_input_shaping import function
R=Path(__file__).resolve().parents[1];a=argparse.ArgumentParser();a.add_argument('--output',type=Path,required=True);O=a.parse_args().output;O.mkdir(parents=True,exist_ok=True)
subprocess.run([sys.executable,str(R/'test/test_dwin_completion_render.py'),'--output',str(O/'contracts')],check=True,stdout=subprocess.DEVNULL)
code=(O/'contracts/completion.cpp').read_text();code=code[:code.index('int main(')].replace('bool DWIN_TransmitIdle(){return true;}','bool DWIN_TransmitIdle();').replace('enum {MainMenu,','enum {PrintProcess,MainMenu,');code='#define SDSUPPORT 1\n'+code
s=(R/'Marlin/src/lcd/dwin/creality/dwin_lcd.cpp').read_text()
code+=r'''
bool ring_empty=true, tc=true;
struct SerialModel{int availableForWrite(){return ring_empty?63:62;}bool *getHandle(){return &tc;}}serial_model;
#define LCD_SERIAL serial_model
#define SERIAL_TX_BUFFER_SIZE 64
#define UART_FLAG_TC 1
#define __HAL_UART_GET_FLAG(P,F) (*(P))
'''+function(s,'bool DWIN_TransmitIdle(')
code+=r'''
void advance(int ms){while(ms--){++now;tick();}}
int highs(){int n=0;for(auto&p:pins)n+=p.on;return n;}
int main(int argc,char**argv){assert(argc==2);std::string test=argv[1];start(true);
 if(test=="disabled")PrintDoneSound::enabled=false;
 if(test=="wrap")now=0xFFFFFF00U;
 ring_empty=false;tc=false;
 if(test=="sd-owner"){
  checkkey=Tune;HMI_flag.print_finish=true;PrintDoneSound::start();advance(500);assert(highs()==0);
  checkkey=PrintProcess;HMI_flag.print_finish=false;HMI_flag.done_confirm_flag=true;ring_empty=tc=true;advance(1000);assert(highs()==3);return 0;
 }
 done();advance(400);complete();assert(highs()==0); // All deferred rows have finished; ring still occupied.
 if(test=="cancel"||test=="new-job"||test=="confirm"||test=="safety"||test=="kill"){
  if(test=="cancel"){char msg[]="Print cancelled";DWIN_Show_M117(msg);}
  if(test=="new-job")command('S');
  if(test=="confirm"){event=ENCODER_DIFF_ENTER;HMI_M117Info();}
  if(test=="safety")marlin.wait_for_user=true;
  if(test=="kill")marlin.alive=false;
  ring_empty=tc=true;advance(1000);assert(highs()==0&&PrintDoneSound::phase==0);return 0;
 }
 if(test=="removed-commands"){
  const auto before=pixels;int lines=serial_lines;
  command('B',3);command('U',1);command('Q',1);command('Q',3);
  assert(before==pixels&&serial_lines==lines); // No hidden LCD diagnostic API survives.
 }
 ring_empty=true;advance(40);assert(highs()==0); // Empty ring with TC still low is insufficient.
 tc=true;advance(1);assert(highs()==0);advance(1);
 if(test=="disabled"){assert(pins.empty());return 0;}
 assert(highs()==1);auto first=pins.front().at;done();advance(1000);assert(pins.size()==6&&highs()==3);
 uint32_t expected[]={0,80,160,240,320,560};for(int i=0;i<6;++i)assert(uint32_t(pins[i].at-first)==expected[i]);
 complete();assert(pixels[50*240+30]==70); // Retained thumbnail and native Confirm/progress.
}
'''
p=O/'sequence.cpp';p.write_text(code);binary=O/'sequence';subprocess.run(['clang++','-std=c++17','-g','-fsanitize=address,undefined','-DSOUND_FEATURE=1','-DAURA_DIAGNOSTICS=1','-I',str(R),str(p),'-o',str(binary)],check=True)
rows=[]
for name in ['normal','disabled','wrap','cancel','new-job','confirm','safety','kill','removed-commands','sd-owner']:
 r=subprocess.run([str(binary),name],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'));(O/(name+'.log')).write_text(r.stdout+r.stderr);rows.append({'case':name,'exit':r.returncode});assert r.returncode==0,(name,r.stderr)
(O/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print('PASS 10 actual B3 lifecycle/drain scenarios plus 100 framebuffer contracts; modeled IO, no physical signal claim.')
