#!/usr/bin/env python3
from pathlib import Path
import subprocess,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'tests/cancel';O.mkdir(parents=True,exist_ok=True)
s=(D/'replay/real_marlin.cpp').read_text();start=s.index('int main(int argc');s=s[:start]+r'''
int main(){
 frame_csv.open("/dev/null");block_csv.open("/dev/null");progress_csv.open("/dev/null");
 planner.settings={{3000,3000,500,3000},20000,{80,80,400,433.57f},{250,250,5,40},500,500,3000,0,0};
 planner.e_factor[0]=1;planner.junction_deviation_mm=.1f;
 for(int i=0;i<4;i++)planner.mm_per_step[i]=1/planner.settings.axis_steps_per_mm[i];
 planner.refresh_acceleration_rates();FTMotion::update_shaping_params();
 for(int mode=0;mode<2;mode++){
  experimental_mode=mode;
  for(int run=0;run<100;run++){
   ftMotion.reset();planner.block_buffer_head=planner.block_buffer_tail=planner.block_buffer_nonbusy=0;
   planner.position.reset();planner.position_float.reset();stepper.current_block=nullptr;
   planner.set_advance_k(.04f);
   for(int i=0;i<8;i++)planner.buffer_line({float(i+1),100,1,float(i)*.05f},90,0);
   marlin.idle();assert(ftMotion.stepping.is_busy());
   // Planner::quick_stop's queue clearing and Stepper::quick_stop signal; the abort/reset path below is the extracted real FTMotion::loop.
   planner.block_buffer_head=planner.block_buffer_tail;planner.block_buffer_nonbusy=planner.block_buffer_tail;
   stepper.abort_current_block=true;ftMotion.loop();
   for(int i=0;i<5;i++)marlin.idle();
   assert(!stepper.abort_current_block&&!stepper.current_block&&!planner.has_blocks_queued()&&!ftMotion.stepping.is_busy()&&!stepper.experimental_e_busy());
  }
 }
 std::cout<<"PASS 200 FTM abort/reset cycles with pending frames and conventional E falling-edge drain; host cancel frontend and thermal policy mocked\n";
}
'''
(O/'cancel.cpp').write_text(s);cmd=['g++','-std=gnu++17','-O2','-fsingle-precision-constant',str(O/'cancel.cpp'),'-o',str(O/'cancel')];r=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr;r=subprocess.run([str(O/'cancel')],capture_output=True,text=True);(O/'test.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr;print(r.stdout)
