static uint64_t calls=0,logical_e=0;
static void tick(){auto n=Stepper::isr_events();now+=36*std::max(n,1u);calls++;assert(calls<100000000);}
static void drain(){while(ftMotion.stepping.is_busy()||e_executor.next_edge())tick();for(int i=0;i<4;i++)tick();}
static void validate(size_t start,uint64_t count,int expected_net,bool initial_dir){
 bool high=false,dir=initial_dir,dir_valid=false,have_fall=false;int physical_net=0;
 uint64_t rise=0,fall=0,dir_at=0;uint64_t ups=0,downs=0;
 for(size_t i=start;i<events.size();i++){
  auto a=events[i];
  if(a.pin==4){assert(!high);if(have_fall)assert(a.cycle-fall>=3600);dir=a.level;dir_at=a.cycle;dir_valid=true;}
  if(a.pin!=3)continue;
  if(a.level){assert(!high);if(have_fall)assert(a.cycle-fall>=144);if(dir_valid)assert(a.cycle-dir_at>=3600);rise=a.cycle;high=true;ups++;physical_net+=dir?1:-1;}
  else{assert(high&&a.cycle-rise>=144);fall=a.cycle;have_fall=true;high=false;downs++;}
 }
 assert(ups==count&&downs==count&&!high&&physical_net==expected_net);
}
static void frames(unsigned count,unsigned seed){
 std::mt19937 rng(seed);XYZEval<int64_t> pos=ftMotion.stepping.curr_steps_q48_16;
 auto start=events.size();uint64_t expected[4]{};int net[4]{};auto before=Stepper::count_position;bool initial_dir=levels[4];
 // Signed integral targets deliberately cross queue boundaries at adversarial rates.
 for(unsigned i=0;i<count;i++){
  while(ftMotion.stepping.is_full())tick();
  for(unsigned a=0;a<4;a++){
   int steps=int(rng()%17)-8;
   if(i%31==0)steps=0; // idle frames
   if(i%73==0&&a<3)steps=0; // extrusion-only
   expected[a]+=std::abs(steps);net[a]+=steps;pos[a]+=int64_t(steps)*65536;
  }
  ftMotion.stepping.enqueue(pos);
  if(i%37==0)drain(); // pause, queue drain and restart
  if(i%5==0)tick();
 }
 drain();
 validate(start,expected[3],net[3],initial_dir);
 for(unsigned a=0;a<4;a++){
  if(Stepper::count_position[a]-before[a]!=net[a])fprintf(stderr,"axis %u count %d expected %d\n",a,Stepper::count_position[a],net[a]);
  assert(Stepper::count_position[a]-before[a]==net[a]);
  uint64_t transitions=0;
  for(size_t i=start;i<events.size();i++)if(events[i].pin==int(a))transitions++;
  assert(transitions==expected[a]*(a==3?2:1));
 }
 logical_e+=expected[3];
}
static void standard(unsigned count,bool forward){
 static Block b;b={};auto start=events.size();int old=Stepper::count_position.e;bool initial_dir=levels[4];
 b.steps.e=count;Stepper::current_block=&b;
 Stepper::last_direction_bits.e=forward;Stepper::count_direction.e=forward?1:-1;
 Stepper::delta_error.e=-int(count);Stepper::advance_dividend.e=count*2;
 Stepper::advance_divisor=count*2;Stepper::step_events_completed=0;Stepper::step_event_count=count;
 Stepper::delta_error.x=Stepper::delta_error.y=Stepper::delta_error.z=-int(count);
 Stepper::advance_dividend.x=Stepper::advance_dividend.y=Stepper::advance_dividend.z=0;
 while(Stepper::current_block||e_executor.next_edge())tick();
 validate(start,count,(forward?1:-1)*int(count),initial_dir);assert(Stepper::count_position.e==old+(forward?1:-1)*int(count));logical_e+=count;
}
static void trajectory(const char*file){
 std::ifstream in(file);assert(in);int64_t q;XYZEval<int64_t>pos{};
 uint64_t count=0;int previous=0;unsigned n=0;auto start=events.size();bool initial_dir=levels[4];
 while(in>>q){
  while(ftMotion.stepping.is_full())tick();
  const int rounded=int((q+32768)>>16);count+=std::abs(rounded-previous);previous=rounded;
  pos.e=q;pos.x=int64_t(++n)*65536; // coordinated XYZ, including compensated E reversals
  ftMotion.stepping.enqueue(pos);
  if(n%127==0)drain();
 }
 drain();validate(start,count,previous,initial_dir);
 assert(Stepper::count_position.e==previous);
 assert(Stepper::count_position.x==int(n));
 printf("PASS trajectory %s frames=%u logical_events=%llu net=%d\n",file,n,(unsigned long long)count,previous);
}
int main(int argc,char**argv){
 assert(argc==2||argc==3);
 Stepper::count_direction=-1; // Stepper::init applies the initial direction bits before enabling its ISR.
 if(argc==3){trajectory(argv[2]);return 0;}

 // Minimal drain-race counterexample: a dequeued last event at frame end.
 ftMotion.stepping.ticks_left_in_frame_fp=0;
 ftMotion.stepping.step_bits.e=true;
 assert(ftMotion.stepping.is_busy()); // V1 returned false here.
 ftMotion.stepping.step_bits.reset();
 enabled=false;for(unsigned i=0;i<3;i++)tick();enabled=true;
 // Repeated full drains / FT-Standard changes and long 100mm extrusion.
 for(unsigned i=0;i<100;i++) {
  assert(ftMotion.cfg.setActive(false));
  standard(43357,true); standard(43357,false);
  assert(ftMotion.cfg.setActive(true));
  ftMotion.stepping.reset(); // modeled quick-stop, then a subsequent job
  frames(5,0xA000+i);
 }

 for(unsigned seed=0;seed<50;seed++){frames(10000,seed+0xC13);events.clear();}
 frames(20000,0xC13); // actual FT queue and ISR with repeated wraps/pauses/reversals
 // A drained FT -> Standard -> FT transition; same ISR-local counters persist.
 if(ftMotion.cfg.active)assert(!ftMotion.toggle());
 standard(1000,true);standard(1000,false);
 if(!ftMotion.cfg.active)assert(ftMotion.toggle());
 ftMotion.stepping.reset();Stepper::count_position={};
 frames(1000,0xBEEF);
 // Long idle crosses multiple DWT wraps, serviced at the normal idle cadence.
 for(unsigned i=0;i<200000;i++)tick();
 if(ftMotion.cfg.active)assert(!ftMotion.toggle());
 standard(1000,true);standard(1000,false);
 FILE*out=fopen((std::string(argv[1])+"/trace.csv").c_str(),"w");fprintf(out,"cycles,pin,value\n");
 for(size_t i=0;i<std::min(events.size(),size_t(500));i++)
  fprintf(out,"%llu,%d,%d\n",(unsigned long long)events[i].cycle,events[i].pin,events[i].level);
 fclose(out);
 printf("PASS maximum within-event XYZ/E skew=%llu cycles (synthetic 72MHz clock)\n",(unsigned long long)max_sync_skew);
 printf("PASS actual FT/Standard ISR: logical_E=%llu calls=%llu queue_bytes=%zu executor_bytes=%zu simulated_seconds=%.3f\n",(unsigned long long)logical_e,(unsigned long long)calls,sizeof(Stepping),sizeof(e_executor),now/72000000.0);
}
