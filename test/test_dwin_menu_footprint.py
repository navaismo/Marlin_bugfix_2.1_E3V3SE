#!/usr/bin/env python3
"""Compare actual RC4/optimized menu handlers and primitive arguments with modeled IO."""
from pathlib import Path
import argparse, json, os, re, subprocess, sys
from test_dwin_input_shaping import function

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--baseline', default='49732e6b9f95a0e6265501f5d50b4ada01ef62d2')
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
path = 'Marlin/src/lcd/dwin/creality/dwin.cpp'
before = subprocess.check_output(['git', 'show', args.baseline+':'+path], cwd=ROOT, text=True)
after = (ROOT/path).read_text()
helper = function(after, 'void NO_INLINE Draw_Menu_IntValue(')

# Prove that every changed draw expression has exactly its former primitive arguments.
pat = r'Draw_Menu_IntValue\((Color_Bg_Black|Select_Color), (.+)\);'
expanded = re.sub(pat, r'DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, \1, 3, VALUERANGE_X, \2);', after)
old_calls = re.findall(r'^\s*DWIN_Draw_IntValue\(true, true, 0, font8x16, Color_White, (?:Color_Bg_Black|Select_Color), 3, VALUERANGE_X, .+\);', before, re.M)
expanded_calls = re.findall(r'^\s*DWIN_Draw_IntValue\(true, true, 0, font8x16, Color_White, (?:Color_Bg_Black|Select_Color), 3, VALUERANGE_X, .+\);', expanded, re.M)
# Shared preheat handlers intentionally remove the duplicate preset-index expressions.
def outside_preheat(text):
    return text[:text.index('/* PLA Preheat */')] + text[text.index('/* Max Speed */'):]
if 'HMI_PreheatSetting(' not in after:
    assert [s.strip() for s in old_calls] == [s.strip() for s in expanded_calls]
else:
    old = outside_preheat(before)
    new = expanded[:expanded.index('// Selection, value precision')] + expanded[expanded.index('/* Max Speed */'):]
    calls = lambda s: [v.strip() for v in re.findall(r'^\s*DWIN_Draw_IntValue\(true, true, 0, font8x16, Color_White, (?:Color_Bg_Black|Select_Color), 3, VALUERANGE_X, .+\);', s, re.M)]
    assert calls(old) == calls(new)

common = r'''
#include <cassert>
#include <cstdint>
#include <vector>
#include <iostream>
#define ENABLED(V) V
#define NO_INLINE __attribute__((noinline))
#define _MAX(A,B) ((A)>(B)?(A):(B))
#define MBASE(N) (34 + 36 * (N))
constexpr int MROWS=5, font8x16=1, Color_White=65535, Select_Color=7, Color_Bg_Black=0, VALUERANGE_X=172, TEMP_SET_OFFSET=2;
enum ENCODER_DiffState { ENCODER_DIFF_NO, ENCODER_DIFF_CW, ENCODER_DIFF_CCW, ENCODER_DIFF_ENTER };
enum { TemperatureID=12, ETemp, BedTemp, FanSpeed };
'''
globals_code = r'''
std::vector<int64_t> log;
ENCODER_DiffState event;
int checkkey, index_temp;
struct { int E_Temp, Bed_Temp, Fan_speed, show_mode; } HMI_ValueStruct;
struct { bool enabled; } EncoderRate;
struct Preset { int hotend_temp, bed_temp, fan_speed; };
struct { Preset material_preset[4]={{185,45,0},{210,65,73},{235,80,128},{260,100,255}}; } ui;
struct { bool success; bool save(){log.push_back(20);return success;} } settings;
ENCODER_DiffState get_encoder_state() { log.push_back(1);return event; }
void Move_Highlight(int delta,int row){log.insert(log.end(),{2,delta,row});}
void Draw_Temperature_Menu(){log.push_back(3);}
void HMI_AudioFeedback(bool ok){log.insert(log.end(),{4,ok});}
void DWIN_UpdateLCD(){log.push_back(5);}
void DWIN_Draw_IntValue(uint8_t a,bool b,uint8_t c,uint8_t d,uint16_t e,uint16_t f,uint8_t g,uint16_t h,uint16_t i,uint16_t j){log.insert(log.end(),{6,a,b,c,d,e,f,g,h,i,j});}
'''
selection = re.search(r'typedef struct\s*\{\s*uint8_t now, last;.*?\} select_t;', before, re.S)[0]
macros = before[before.index('#define TEMP_CASE_TEMP'):before.index('// Manual pid related')]
macros += before[before.index('#define PREHEAT_CASE_TEMP'):before.index('#define ADVSET_CASE_HOMEOFF')]
names = ['PLA', 'TPU', 'PETG', 'ABS']
def handlers(source):
    h = helper if source is after else ''
    if source is after and 'HMI_PreheatSetting(' in source:
        h += function(source, 'void NO_INLINE HMI_PreheatSetting(')
    for n in names:
        f = function(source, 'void HMI_'+n+'PreheatSetting(')
        h += ('#if EXTRA_PREHEAT_LABELS\n'+f+'#endif\n') if n in ['PETG', 'ABS'] else f
    return h

namespace = lambda label, source: 'namespace '+label+' {\n'+globals_code+selection+'\nselect_t select_PLA,select_TPU,select_PETG,select_ABS,select_temp;\n'+handlers(source)+r'''
void seed(int row,int last,int ev,bool rate,bool saved){
 log.clear();select_PLA={uint8_t(row),uint8_t(last)};select_TPU=select_PETG=select_ABS=select_PLA;
 select_temp={19,18};index_temp=9;checkkey=71;HMI_ValueStruct={-1,-2,-3,9};EncoderRate.enabled=rate;settings.success=saved;event=ENCODER_DiffState(ev);
}
std::vector<int64_t> state(){auto v=log;for(auto *s:{&select_PLA,&select_TPU,&select_PETG,&select_ABS,&select_temp})v.insert(v.end(),{s->now,s->last});v.insert(v.end(),{checkkey,index_temp,HMI_ValueStruct.E_Temp,HMI_ValueStruct.Bed_Temp,HMI_ValueStruct.Fan_speed,HMI_ValueStruct.show_mode,EncoderRate.enabled});return v;}
}
'''
test = r'''
int main(){
 int cases=0;
 for(int p=0;p<(EXTRA_PREHEAT_LABELS?4:2);++p)
 for(int row=0;row<=PREHEAT_CASE_TOTAL+1;++row)
 for(int last=0;last<=PREHEAT_CASE_TOTAL+1;++last)
 for(int ev=0;ev<4;++ev) for(int rate=0;rate<2;++rate) for(int saved=0;saved<2;++saved){
  old::seed(row,last,ev,rate,saved);current::seed(row,last,ev,rate,saved);
  switch(p){
   case 0:old::HMI_PLAPreheatSetting();current::HMI_PLAPreheatSetting();break;
   case 1:old::HMI_TPUPreheatSetting();current::HMI_TPUPreheatSetting();break;
   #if EXTRA_PREHEAT_LABELS
    case 2:old::HMI_PETGPreheatSetting();current::HMI_PETGPreheatSetting();break;
    case 3:old::HMI_ABSPreheatSetting();current::HMI_ABSPreheatSetting();break;
   #endif
  }
  assert(old::state()==current::state());++cases;
 }
 for(uint32_t value=0;value<65536;++value)for(int color:{Color_Bg_Black,Select_Color}){
  old::log.clear();current::log.clear();uint16_t y=uint16_t(value*37);
  old::DWIN_Draw_IntValue(true,true,0,font8x16,Color_White,color,3,VALUERANGE_X,y,value);
  current::Draw_Menu_IntValue(color,y,value);assert(old::log==current::log);
 }
 std::cout<<cases<<" preheat states; 131072 integer primitive cases\n";
}
'''
results=[]
for extra in [0,1]:
    for fan in [0,1]:
        for bed in [0,1]:
            for settings in [0,1]:
                key=f'extra{extra}-fan{fan}-bed{bed}-settings{settings}'
                config=f'#define HAS_HOTEND 1\n#define HAS_HEATED_BED {bed}\n#define HAS_FAN {fan}\n#define EEPROM_SETTINGS {settings}\n#define EXTRA_PREHEAT_LABELS {extra}\n'
                cpp=args.output/(key+'.cpp');binary=args.output/key
                cpp.write_text(common+config+macros+namespace('old',before)+namespace('current',after)+test)
                cmd=['clang++','-std=c++17','-O1','-g','-fsanitize=address,undefined',str(cpp),'-o',str(binary)]
                q=subprocess.run(cmd,capture_output=True,text=True)
                assert q.returncode==0,q.stderr
                q=subprocess.run([str(binary)],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
                (args.output/(key+'.log')).write_text(q.stdout+q.stderr)
                assert q.returncode==0,q.stderr
                results.append({'case':key,'command':cmd,'exit':q.returncode,'result':q.stdout.strip()})
(args.output/'results.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS',len(results),'feature combinations: actual preheat state/draw equivalence and integer primitive equality; modeled IO.')
