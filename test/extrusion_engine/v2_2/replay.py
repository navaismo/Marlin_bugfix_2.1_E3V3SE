#!/usr/bin/env python3
"""Native replay of extracted, C13-preprocessed Marlin production functions.
Hardware/scheduling and command ingestion are explicit shims; not a full firmware simulator.
"""
from pathlib import Path
import re,subprocess,json,sys,os
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'replay';O.mkdir(exist_ok=True)
def fn(s,sig):
 a=s.index(sig)
 while s.find(';',a)<s.find('{',a):a=s.index(sig,a+len(sig))
 b=s.index('{',a)+1;n=1
 while n:n+=(s[b]=='{')-(s[b]=='}');b+=1
 return s[a:b]+'\n'
def cls(s,sig):return fn(s,sig)+';\n'
p=(O/'planner.ii').read_text();f=(O/'ft_motion.ii').read_text();arc=(O/'G2_G3.ii').read_text()
shim=(R/'test/extrusion_engine/shim.h').read_text().replace('#include "../../Marlin/src/e3v3se/aura/PulseExecutor.h"','#include "'+str(R/'Marlin/src/e3v3se/aura/PulseExecutor.h')+'"')
shim=shim.replace('T x,y,z,e;','T x,y,z,e;};struct{T a,b,c,d;};struct{T px,py,pz,pe;').replace('T data[4];','T data[4];T pos[4];')
shim=shim.replace('void reset(){*this=0;}',r'''
 void set(T a,T b,T c){x=a;y=b;z=c;}void set(T a,T b,T c,T d){x=a;y=b;z=c;e=d;}
 Values operator+(Values v)const{auto w=*this;w+=v;return w;}
 Values operator-(Values v)const{auto w=*this;for(int i=0;i<4;i++)w[i]-=v[i];return w;}
 Values operator/(float s)const{auto w=*this;for(auto &a:w.data)a/=s;return w;}
 Values&operator*=(float s){for(auto &a:data)a*=s;return *this;}
 bool operator==(Values v)const{return x==v.x&&y==v.y&&z==v.z&&e==v.e;}
 T large()const{return *std::max_element(data,data+4);}void reset(){*this=0;}
''')
shim=shim.replace('#define _MIN(A,B) ((A)<(B)?(A):(B))','template<class A,class B> constexpr auto native_min(A a,B b){return a<b?a:b;}template<class A,class B,class...C> constexpr auto native_min(A a,B b,C...c){return native_min(native_min(a,b),c...);}\n#define _MIN(...) native_min(__VA_ARGS__)\ntemplate<class A,class B> constexpr auto native_max(A a,B b){return a>b?a:b;}template<class A,class B,class...C> constexpr auto native_max(A a,B b,C...c){return native_max(native_max(a,b),c...); }\n#define _MAX(...) native_max(__VA_ARGS__)')
shim=shim.replace('#define NOMORE(A,B) (A=std::min(A,B))','#define NOMORE(A,B) (A=native_min(A,B))').replace('#define NOLESS(A,B) (A=std::max(A,B))','#define NOLESS(A,B) (A=native_max(A,B))')
shim=shim.replace('#define BABYSTEPPING 0','#define BABYSTEPPING 1\n#define BABYSTEP_TICKS 2000u')
shim+=r'''
#include <cstring>
#include <iostream>
#include <sstream>
#include <map>
#include <stdexcept>
using std::isfinite;using std::abs;
using feedRate_t=float;using millis_t=uint32_t;using FSTR_P=const char*;
using xyze_float_t=Values<float>;using xyze_pos_t=Values<float>;using abce_pos_t=Values<float>;using abce_float_t=Values<float>;using xyz_pos_t=Values<float>;
using xyze_long_t=Values<int32_t>;using abce_long_t=Values<int32_t>;using abce_ulong_t=Values<uint32_t>;
struct AB{union{struct{float a,b;};float v[2];};AB operator-()const{return {-a,-b};}float operator[](int i)const{return v[i];}};using ab_float_t=AB;
constexpr AxisEnum NO_AXIS_ENUM=AxisEnum(255);
constexpr AxisEnum A_AXIS=X_AXIS,B_AXIS=Y_AXIS,C_AXIS=Z_AXIS;
#define LIMIT(A,L,H) (A=native_min(native_max(A,L),H))
#define ABS(A) std::abs(A)
#define SERIAL_ECHO_START() NOOP()
#define SERIAL_ECHO(...) NOOP()
#define BLOCK_BUFFER_SIZE 16
#define _PENDING(A,B) (int32_t((A)-(B))<0)
static uint64_t idle_calls=0,producer_seq=0,consumer_seq=0;
static int current_line=0;static unsigned idle_stride=1000;static uint64_t next_isr=0;
static std::ofstream frame_csv,block_csv,progress_csv;
struct Motion{Values<float>position{};int extruder=0;float feed=50;
 Values<float>workspace_offset{};float logical_to_native(float v,AxisEnum a){return v-workspace_offset[a];}void sync_plan_position();void sync_plan_position_e();void report_position(){}
 float get_move_distance(Values<float>d){return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);}float mms_scaled(){return feed;}
 void apply_limits(Values<float>&){}
}motion;
struct Marlin{void idle();}marlin;
struct Thermal{bool tooColdToExtrude(int){return false;}void task(){}}thermalManager;
struct FanMock{uint8_t speed=0;}fans[1];
static struct {void update(){}}endstops;
static uint8_t marlin_debug_flags=0;constexpr uint8_t MARLIN_DEBUG_DRYRUN=1;
static millis_t millis(){return now/72000;}
struct Bed{float dx=0,dy=0;float get_z_correction(Values<float>p){return p.x*dx+p.y*dy;}}bedlevel;
'''

shim+=r"""
#define OLD_ADAPTIVE_MULTISTEPPING 0
#define MULTISTEPPING_LIMIT 1
#define STEPPER_TIMER_TICKS_PER_US 2u
#define MF_TIMER_STEP 0
static uint64_t timer_epoch=0;static uint32_t arr=65535,requested=0,overflows=0;static uint64_t wrappers=0;
static uint32_t HAL_timer_get_count(uint8_t){now+=72;return uint16_t((now-timer_epoch)/36);}
static void HAL_timer_set_compare(uint8_t,uint32_t value){requested=value;arr=uint16_t(value);if(value>65535){++overflows;throw std::runtime_error("ARR_width_violation");}if(value<uint16_t((now-timer_epoch)/36))timer_epoch=now;}
"""


# Actual bilinear interpolation, with captured mesh values and explicit geometry assumption.
log=(D/'evidence/serial_bg3.log').read_text();mesh=[[0]*6 for _ in range(6)]
for x,y,z in re.findall(r'G29 W I(\d) J(\d) Z([-\d.]+)',log):mesh[int(x)][int(y)]=float(z)
mesh_text='{'+','.join('{'+','.join(str(z)+'f' if '.'in str(z) else str(z)+'.0f' for z in row)+'}'for row in mesh)+'}'
old='struct Bed{float dx=0,dy=0;float get_z_correction(Values<float>p){return p.x*dx+p.y*dy;}}bedlevel;'
bed=r"""
using xy_pos_t=Values<float>;using xy_int8_t=Values<int8_t>;
#define EXTRAPOLATE_BEYOND_GRID 1
#define ABL_BG_FACTOR(A) grid_factor.A
#define ABL_BG_POINTS_X 6
#define ABL_BG_POINTS_Y 6
#define ABL_BG_GRID(X,Y) z_values[X][Y]
#define FLOOR(A) std::floor(A)
#define constrain(A,L,H) native_min(native_max(A,L),H)
struct Bed{Values<float>grid_start{3,3,0,0},grid_factor{1.f/43.8f,1.f/43.4f,0,0},cached_rel{NAN,NAN,NAN,NAN};Values<int8_t>cached_g{-1,-1,-1,-1};
 float z_values[6][6]=MESH;float get_z_correction(const xy_pos_t&raw);};static Bed bedlevel;
""".replace('MESH',mesh_text)
bbl=fn((R/'Marlin/src/feature/bedlevel/abl/bbl.cpp').read_text(),'float LevelingBilinear::get_z_correction(').replace('LevelingBilinear::','Bed::').replace('grid_start.asFloat()','grid_start').replace('if (cached_g != thisg)','if (!(cached_g == thisg))')
bbl=bbl.replace('static float z1,','if (!getenv("R89_MESH")) return 0;\n  static float z1,')
shim=shim.replace(old,bed+bbl)

# Real active C13 structs, class declarations and inline planner code.
a=p.index('enum BlockFlagBit');b=p.index('extern Planner planner;',a)+len('extern Planner planner;')
planner=p[a:b].replace('private:','public:')
# Include only declarations/body up to end class, not trailing macro redefinitions.
planner=planner[:planner.index('#define PLANNER_XY_FEEDRATE')]+ 'extern Planner planner;\n'
stepper=r'''
struct Stepper{
 static inline block_t*current_block=nullptr;static inline bool abort_current_block=false;
 static inline AxisBits last_direction_bits,last_set_direction;
 static inline Values<int>count_position{},count_direction{},delta_error{},advance_dividend{};
 static inline uint32_t step_events_completed=0,step_event_count=0,advance_divisor=0;
 static inline uint8_t steps_per_isr=1;static constexpr uint32_t minimal_step_rate=120;
 static inline int stepper_extruder=0;
 static inline hal_timer_t nextBabystepISR=HAL_TIMER_TYPE_MAX;static constexpr hal_timer_t BABYSTEP_NEVER=HAL_TIMER_TYPE_MAX;static hal_timer_t babystepping_isr(){return BABYSTEP_NEVER;}
 static bool is_block_busy(block_t*p){return p==current_block;}
 static bool suspend(){return false;}static void wake_up(){}static void enable_axis(AxisEnum){}static void enable_extruder(){}
 static bool experimental_e_busy(){return bool(e_executor.next_edge());}
 static void _set_position(Values<int32_t>p){count_position=p;}static void set_position(Values<int32_t>p){_set_position(p);}
 static void set_e_position(int32_t p){count_position.e=p;}
 static void ftMotion_syncPosition(){}static bool axis_is_moving(AxisEnum){return false;}
 static void pulse_phase_isr();static void ftMotion_stepper();static hal_timer_t isr_events(const hal_timer_t max_interval=HAL_TIMER_TYPE_MAX);static void isr();
 static inline uint32_t time_spent_in_isr=0,time_spent_out_isr=0,ticks_nominal=0;
 static void discard_current_block(){current_block=nullptr;}
 static hal_timer_t block_phase_isr(){return 200;}
};static Stepper stepper;
struct RTG{bool isActive(){return false;}bool isDone(){return true;}void abort(){}void fill_stepper_plan_buffer(){}}rtg;
'''
# Exact trajectory/shaping declarations. Remove only compile-time macros already expanded in bodies.
traj=f[f.index('class TrajectoryGenerator {'):f.index('typedef FTShapedAxes<float>')]
a=traj.find('class ResonanceGenerator');b=traj.find('enum ftMotionShaper_t');traj=traj[:a]+traj[b:] if a>=0 else traj
traj+='\n'+f[f.index('constexpr float ftm_max_dampening'):f.index('__attribute__((always_inline)) inline constexpr uint32_t a_times_b_shift_16')]
traj='\n'.join(x for x in traj.splitlines()if not x.startswith('#define'))+'\n'
# Real ring source, controlled feature expansion via the common shim.
ring=(R/'Marlin/src/module/ft_motion/stepping.h').read_text().replace('#include "../../inc/MarlinConfig.h"','').replace('#pragma once','')
config=r'''
struct ft_config_t {bool active=true,axis_sync_enabled=true;int dynFreqMode=0;float poly6_acceleration_overshoot=1.875f;TrajectoryType trajectory_type=TrajectoryType::TRAPEZOIDAL;
 FTShapedAxes<ftMotionShaper_t>shaper{ftMotionShaper_2HEI,ftMotionShaper_2HEI};FTShapedAxes<float>zeta{.1f,.1f},vtol{.05f,.05f},baseFreq{67,44};
 static void prep_for_shaper_change();static void update_shaping_params();bool setActive(bool a){active=a;return a;}void set_defaults(){}
};
'''
ftclass=cls(f,'class FTMotion {').replace('private:','public:')+'\nFTMotion ftMotion;\n'
ftclass=ftclass.replace('NOLESS(d.max_velocity, ABS(velocity));', '''if(ABS(velocity)>d.max_velocity)std::cerr<<"MAXV line="<<current_line<<" v="<<velocity<<" a="<<acceleration<<" previous="<<d.last_position<<" post="<<traj_coords.e<<" nominal="<<d.nominal<<" compensated="<<d.compensated<<" tau="<<tau<<" ratioE="<<ratio.e<<" duration="<<currentGenerator->getTotalDuration()<<" K="<<planner.get_advance_k()<<'\\n';NOLESS(d.max_velocity, ABS(velocity));''')
# Drop only unused language lookup function, requiring external translation arrays.
ftbody=f[f.index('\nvoid ft_config_t::prep_for_shaper_change()'):]
a=ftbody.index('FSTR_P FTMotion::getTrajectoryName()');ftbody=ftbody[:a]+ftbody[a+len(fn(ftbody,'FSTR_P FTMotion::getTrajectoryName()')):]
ftbody=ftbody.replace('((DWT_Type *) (0xE0001000UL) )->CYCCNT','uint32_t(now)')
# Includes refer to the persistent repo implementations, not a rewritten filter.
for name in ['PositionDelay.h','TriangularAdvance.h','Diagnostics.h']:
 ftbody=ftbody.replace('#include "../e3v3se/aura/'+name+'"','#include "'+str(R/'Marlin/src/e3v3se/aura'/name)+'"')
# .ii contains header contents already; remove duplicated class definitions before global FT variables.
a=ftbody.index('namespace e3v3se {'); b=ftbody.index('static e3v3se::PositionDelay',a)
ftbody=ftbody[:a]+ftbody[b:]
# Instrument generated extraction at entry/exit; mathematical/queue function bodies otherwise unchanged.
ftbody=ftbody.replace('currentGenerator->plan(current_block->entry_speed', 'currentGenerator->plan(current_block->entry_speed')
needle='endPos_prevBlock += moveDist;'
ftbody=ftbody.replace(needle,needle+r'''
 block_csv<<current_line<<','<<currentGenerator->getTotalDuration()<<','<<totalLength<<','<<current_block->entry_speed<<','<<current_block->exit_speed<<','<<current_block->nominal_speed<<','<<current_block->acceleration<<'\n';
 if(!isfinite(currentGenerator->getTotalDuration())||currentGenerator->getTotalDuration()<0)throw std::runtime_error("invalid_duration");
''')
# Record exact prehold/filtered/sample state and target. Never modify it for the baseline replay.
ftbody=ftbody.replace('stepping_enqueue(traj_coords);',r'''
 ++producer_seq;
 if(producer_seq%10==0||(current_line>3200&&current_line<3400))frame_csv<<producer_seq<<','<<current_line<<','<<tau<<','<<e3v3se::extrusion_diagnostics.nominal<<','<<e3v3se::extrusion_diagnostics.compensated<<','<<traj_coords.e<<','<<planner.get_advance_k()<<','<<int(planner.movesplanned())<<','<<((stepping.stepper_plan_head-stepping.stepper_plan_tail)&127)<<','<<consumer_seq<<'\n';
 stepping_enqueue(traj_coords);
''')
# Include fork headers before FT class references their diagnostics.
headers=''.join('#include "'+str(R/'Marlin/src/e3v3se/aura'/n)+'"\n'for n in ['PositionDelay.h','TriangularAdvance.h','Diagnostics.h'])
functions=['block_t* Planner::get_current_block()', 'void Planner::calculate_trapezoid_for_block(', 'bool Planner::reverse_pass_kernel(', 'void Planner::reverse_pass(', 'void Planner::forward_pass_kernel(', 'void Planner::recalculate_trapezoids(', 'void Planner::recalculate(', 'bool Planner::busy()', 'void Planner::synchronize()', 'bool Planner::_buffer_steps(', 'bool Planner::_populate_block(', 'void Planner::buffer_sync_block(', 'bool Planner::buffer_segment(', 'bool Planner::buffer_line(', 'void Planner::set_e_position_mm(', 'void Planner::set_position_mm(', 'void Planner::set_machine_position_mm(', 'void Planner::apply_leveling(', 'void Planner::refresh_acceleration_rates(']
plannerbody='\n'.join(fn(p,s)for s in functions)
# Static storage definitions from real declarations, deterministic test initializers below.
plcls=cls(p,'class Planner {')
fields=p[p.index('    static block_t block_buffer[16];'):p.index('    Planner();')]
fields=re.sub(r'static void set_advance_k.*?\n      }','',fields,flags=re.S);fields=re.sub(r'static float get_advance_k.*?\n      }','',fields,flags=re.S)
defs=[]
for decl in fields.split(';'):
 decl=decl.strip()
 if 'static 'not in decl:continue
 decl=decl.split('static ',1)[1].strip()
 decl=re.sub(r'\b(public|private):','',decl).strip()
 m=re.match(r'((?:volatile )?\w+)\s+([\w\[\],\s]+)$',decl,re.S)
 if not m:raise ValueError(decl)
 typ,names=m.groups()
 for name in names.split(','):defs.append(typ+' Planner::'+name.strip()+'{};')
staticdefs='\n'.join(defs)+'\nPlanner::Planner(){}\nPlanner planner;\n'
steppersrc=(R/'Marlin/src/module/stepper.cpp').read_text()
if os.getenv('R89_BASELINE'):
 steppersrc=Path((str(Path.home()) + '/Projects/Marlin/Artifacts/TMC_Research/Experimental_Extrusion/V2_1/source/changed-files/Marlin/src/module/stepper.cpp')).read_text().replace('hal_timer_t Stepper::isr_events()', 'hal_timer_t Stepper::isr_events(const hal_timer_t max_interval)')
irq='\n'.join(fn(steppersrc,s)for s in ['hal_timer_t Stepper::isr_events(', '  void Stepper::pulse_phase_isr()', '  void Stepper::ftMotion_stepper()'])
# Real arc expansion, with actual C13 1mm arc segments and helical motion.
arcbody=fn(arc,'void plan_arc(')
arcbody='struct{void G0_G1(){}}gcode;\n'+arcbody
# Shaping source is separately preprocessed in prepare.py.
s=(O/'shaping.ii').read_text();shapingbody=fn(s,'void AxisShaping::set_axis_shaping_A(')+fn(s,'void AxisShaping::set_axis_shaping_N(')
poly6=(O/'trajectory_poly6.ii').read_text();poly6body=''.join(fn(poly6,sig) for sig in ['Poly6TrajectoryGenerator::Poly6TrajectoryGenerator()','void Poly6TrajectoryGenerator::plan(','float Poly6TrajectoryGenerator::getDistanceAtTime(','void Poly6TrajectoryGenerator::reset()'])

command_header=r"""
struct ParserMock{std::map<char,float>p;char selected=0;bool seenval(char c){selected=c;return p.count(c);}bool seen_any(){return !p.empty();}float value_float(){return p[selected];}float value_axis_units(AxisEnum){return value_float();}}parser;
struct GcodeSuite{static void M900();static void G92();};static const char axis_codes[]="XYZE";
#define SERIAL_CHAR(...) NOOP()
#define SERIAL_EOL() NOOP()
void Motion::sync_plan_position(){planner.set_position_mm(position);}void Motion::sync_plan_position_e(){planner.set_e_position_mm(position.e);}
"""
command_body=fn((O/'M900.ii').read_text(),'void GcodeSuite::M900()')+fn((O/'G92.ii').read_text(),'void GcodeSuite::G92()')

irq+=fn(steppersrc,'void Stepper::isr()').replace('TERN(__AVR__, 8, 1)','1')
main=(R/'test/extrusion_engine/v2_2/replay-main.h').read_text()
# RC1 preprocessing includes the enabled diagnostic hooks. Execute their real
# producer-side bodies too; peripheral observation/reporting stays separately tested.
pipeline_headers = pipeline_body = ''
if 'pipeline_diagnostics' in p + f:
 pipeline_headers = '#include "' + str(R/'Marlin/src/e3v3se/aura/PipelineDiagnostics.h') + '"\n'
 ms = (R/'Marlin/src/e3v3se/aura/M9002.cpp').read_text()
 pipeline_body = 'namespace e3v3se { PipelineDiagnostics pipeline_diagnostics; SchedulerDiagnostics scheduler_diagnostics;\n'
 pipeline_body += fn(ms, '  void PipelineDiagnostics::event(') + fn(ms, '  void PipelineDiagnostics::target_sample(') + '}\n'
body=shim+pipeline_headers+planner+stepper+traj+ring+headers+config+ftclass+staticdefs+pipeline_body+plannerbody+shapingbody+poly6body+ftbody+irq+arcbody+command_header+command_body+main
exe='baseline_marlin' if os.getenv('R89_BASELINE') else 'real_marlin'
(O/(exe+'.cpp')).write_text(body)
cmd=['g++','-std=gnu++17','-O2','-g','-fno-strict-aliasing','-Wall','-Wno-unused-variable','-Wno-unused-function','-Wno-volatile','-ffp-contract=off','-fsingle-precision-constant',str(O/(exe+'.cpp')),'-o',str(O/exe)]
r=subprocess.run(cmd,capture_output=True,text=True);(D/'logs/replay-compile.log').write_text(r.stdout+r.stderr)
if r.returncode:print(r.stderr[-16000:]);sys.exit(r.returncode)
(O/'native-build-command.json').write_text(json.dumps(cmd,indent=2)+'\n');print(O/'real_marlin')
