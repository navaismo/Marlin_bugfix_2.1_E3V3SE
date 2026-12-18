#!/usr/bin/env python3
"""Actual M9002 handler and smoothing setter; planner/serial/STEP IO modeled."""
from pathlib import Path
import argparse,subprocess,json,os,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]));from test_dwin_input_shaping import function
R=Path(__file__).resolve().parents[2];p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);O=p.parse_args().output;O.mkdir(parents=True,exist_ok=True)
s=(R/'Marlin/src/e3v3se/aura/M9002.cpp').read_text();state=(R/'Marlin/src/e3v3se/aura/FTMotionState.inc').read_text()
code=r'''
#include <cassert>
#include <cmath>
#include <string>
#include <sstream>
#include <iostream>
#include <limits>
#include <iomanip>
#include "Marlin/src/core/macros.h"
#include "Marlin/src/e3v3se/aura/TriangularAdvance.h"
#include "Marlin/src/e3v3se/aura/Diagnostics.h"
#define EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS DIAG
#define FTM_FS 1000
#define FTM_TS .001f
using std::isfinite;
uint32_t millis(){return 10;}
std::ostringstream output;template<class...T>void line(T...x){(output<<...<<x);output<<'\n';}
#define SERIAL_ECHOLNPGM(...) line(__VA_ARGS__)
struct {float k=0;int syncs=0;void synchronize(){++syncs;}float get_advance_k(){return k;}}planner;
static e3v3se::TriangularAdvance<> experimental_pa;
static uint8_t experimental_mode=1;int preps=0;
struct FTMotion{struct{bool active=true;}cfg;
 static void prep_for_shaper_change(){++preps;}
 bool experimental_pa_active();uint8_t experimental_pa_mode();float experimental_smooth_time();bool set_experimental_pa(uint8_t,float);
 struct{struct{bool e=false;}step_bits;}stepping;
}ftMotion;
struct {int stops=0,wakes=0;bool suspend(){++stops;return true;}void wake_up(){++wakes;}bool experimental_e_busy(){return false;}}stepper;
struct {bool hasS=false,hasT=false,hasR=false;int mode=1;float smooth=.04f;
 int intval(char,int value){return hasS?mode:value;}float floatval(char,float value){return hasT?smooth:value;}
 bool seen(char c){return c=='S'?hasS:c=='T'?hasT:c=='R'?hasR:false;}}parser;
namespace e3v3se {
 #if DIAG
 ExtrusionDiagnostics extrusion_diagnostics;
 struct PipelineDiagnostics{uint32_t last_progress_ms=0;void anchor(float){}}pipeline_diagnostics;
 int reports=0;void pipeline_report(){++reports;}
 #endif
}
struct GcodeSuite{static void M9002();};
'''
for sig in ['bool FTMotion::experimental_pa_active(','uint8_t FTMotion::experimental_pa_mode(','float FTMotion::experimental_smooth_time(','bool FTMotion::set_experimental_pa(']:code+=function(state,sig)
types=(R/'Marlin/src/core/types.h').read_text();start=types.index('typedef struct PFloat');end=types.index('} p_float_t;',start)+len('} p_float_t;')
serial_type=types[start:end]+r'''
std::ostream &operator<<(std::ostream &out,const p_float_t value){auto flags=out.flags();auto prec=out.precision();out<<std::fixed<<std::setprecision(value.prec)<<value.value;out.flags(flags);out.precision(prec);return out;}
'''
code=code.replace('std::ostringstream output;',serial_type+'\nstd::ostringstream output;')
code+=function(s,'void GcodeSuite::M9002(')
code+=r'''
int main(){
 GcodeSuite::M9002();assert(planner.syncs==0);assert(output.str().find("AURA enabled=1 FT=1 PA=0 K=0")!=std::string::npos);
 #if !DIAG
 assert(stepper.stops==0);assert(output.str().find("scheduled=")==std::string::npos);
 #endif
 planner.k=.04f;ftMotion.cfg.active=false;output.str("");GcodeSuite::M9002();assert(output.str().find("FT=0 PA=0")!=std::string::npos);
 ftMotion.cfg.active=true;
 parser.hasT=true;
 for(float t:{.002f,.004f,.040f,.080f}){parser.smooth=t;int n=planner.syncs;GcodeSuite::M9002();assert(planner.syncs==n+1);assert(std::abs(ftMotion.experimental_smooth_time()-t)<1e-6f);}
 parser.smooth=.003f;GcodeSuite::M9002();assert(std::abs(ftMotion.experimental_smooth_time()-.004f)<1e-6f);
 for(float t:{0.f,.001f,.081f,-.04f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
  parser.smooth=t;float old=ftMotion.experimental_smooth_time();int n=planner.syncs;GcodeSuite::M9002();assert(n==planner.syncs&&old==ftMotion.experimental_smooth_time());
 }
 parser.hasT=false;parser.hasS=true;parser.mode=0;int n=planner.syncs;GcodeSuite::M9002();
 #if DIAG
 assert(experimental_mode==0&&planner.syncs==n+1);
 #else
 assert(experimental_mode==1&&planner.syncs==n);
 #endif
 parser.mode=1;GcodeSuite::M9002();assert(experimental_mode==1);parser.hasS=false;
 parser.hasR=true;n=planner.syncs;GcodeSuite::M9002();
 #if DIAG
 assert(planner.syncs==n+1&&stepper.stops==stepper.wakes);
 #else
 assert(planner.syncs==n&&stepper.stops==0);
 #endif
 assert(output.str().find("R89")==std::string::npos);
}
'''
p=O/'commands.cpp';p.write_text(code);rows=[]
for diag in [0,1]:
 exe=O/('commands-'+str(diag));subprocess.run(['clang++','-std=c++17','-g','-fsanitize=address,undefined','-I',str(R),'-DDIAG='+str(diag),str(p),'-o',str(exe)],check=True)
 q=subprocess.run([str(exe)],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'));(O/f'{diag}.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr;rows.append({'diagnostics':diag,'exit':q.returncode})
(O/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print('PASS actual M9002 production/diagnostic status, active FT/PA distinction, limits/NaN, 2ms rounding, query overhead and S0/R compatibility.')
