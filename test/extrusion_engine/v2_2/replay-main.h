// GPL-3.0-or-later. Explicit hardware/host scheduler mocks for production-code replay.
static uint64_t rises=0,reversals=0,previous_rise=0,min_rise=UINT64_MAX,min_reverse_pair=UINT64_MAX;
static uint64_t rapid_pairs=0;static bool event_direction=false;static std::ofstream edge_csv;
static bool last_direction=false,direction_known=false;static uint64_t last_progress=0;
static int last_planner=-1,last_ft=-1;static Values<int>last_count{};
void Marlin::idle(){
 ++idle_calls;
 const uint64_t until=now+uint64_t(idle_stride)*72;
 while(next_isr<=until){
  now=std::max(now,next_isr);timer_epoch=now;stepper.isr();++consumer_seq;++wrappers;
  // Zero whole ticks are valid for fixed-point sub-tick events; the outer ISR services them immediately.
  next_isr=timer_epoch+uint64_t(arr+1)*36;
 }
 now=std::max(now,until);
 for(auto&e:events){
  if(e.pin==4)event_direction=e.level;
  if(e.pin!=3||!e.level)continue;
  ++rises;
  if(previous_rise){
   min_rise=std::min(min_rise,e.cycle-previous_rise);
   if(direction_known&&last_direction!=event_direction){
    ++reversals;auto delta=e.cycle-previous_rise;min_reverse_pair=std::min(min_reverse_pair,delta);if(delta<54000)++rapid_pairs;
    if(reversals<2000)edge_csv<<e.cycle<<','<<delta<<','<<event_direction<<','<<current_line<<'\n';
   }
  }
  previous_rise=e.cycle;last_direction=event_direction;direction_known=true;
 }
 events.clear();
 ftMotion.loop();
 const int pq=planner.movesplanned(),fq=(ftMotion.stepping.stepper_plan_head-ftMotion.stepping.stepper_plan_tail)&127;
 if(pq!=last_planner||fq!=last_ft||!(stepper.count_position==last_count))last_progress=now;
 last_planner=pq;last_ft=fq;last_count=stepper.count_position;
 if((planner.busy()||stepper.current_block)&&now-last_progress>uint64_t(72)*10000000){
  std::cerr<<"STALL line="<<current_line<<" pq="<<pq<<" fq="<<fq<<" tau="<<FTMotion::tau<<" duration="<<FTMotion::currentGenerator->getTotalDuration()<<" bits="<<int(ftMotion.stepping.step_bits.bits)<<" ticks="<<ftMotion.stepping.ticks_left_in_frame_fp<<" e_busy="<<stepper.experimental_e_busy()<<"\n";
  throw std::runtime_error("pipeline_no_progress");
 }
 if(idle_calls%10==0)progress_csv<<double(now)/72000000<<','<<current_line<<','<<pq<<','<<fq<<','<<producer_seq<<','<<consumer_seq<<','<<planner.get_advance_k()<<','<<stepper.count_position.e<<'\n';
}
static std::map<char,float> params(const std::string&s){
 std::map<char,float>p;const char*c=s.c_str();while(*c){if(*c>='A'&&*c<='Z'){char a=*c++;char*end;float v=strtof(c,&end);if(end!=c){p[a]=v;c=end;}}else ++c;}return p;
}
static void sync(){planner.synchronize();}
int main(int argc,char**argv){
 if(argc<4)return 2;std::string file=argv[1],out=argv[2],scenario=argv[3];
 edge_csv.open(out+"-reversals.csv");edge_csv<<"cycle,delta,direction,line\n";
 frame_csv.open(out+"-frames.csv");frame_csv<<"sample,line,tau,nominal,compensated,posthold,K,planner,ft,consumer\n";
 block_csv.open(out+"-blocks.csv");block_csv<<"line,duration,length,entry,exit,nominal,acceleration\n";
 progress_csv.open(out+"-progress.csv");progress_csv<<"time,line,planner,ft,producer,consumer,K,e_steps\n";
 planner.settings={ {5000,5000,5000,5000},20000,{80,80,400,433.57f},{250,250,5,40},500,500,500,0,0};
 planner.e_factor[0]=1;planner.junction_deviation_mm=.1f;
 for(int i=0;i<4;i++)planner.mm_per_step[i]=1/planner.settings.axis_steps_per_mm[i];
 if(getenv("R89_SHAPING_NONE"))ftMotion.cfg.shaper={ftMotionShaper_NONE,ftMotionShaper_NONE};
 if(getenv("R89_SYNC0"))ftMotion.cfg.axis_sync_enabled=false;
 planner.set_z_fade_height(10);planner.refresh_acceleration_rates();FTMotion::update_shaping_params();ftMotion.reset();
 experimental_mode=scenario.find("modeA")!=std::string::npos?0:1;
 if(scenario.find("20ms")!=std::string::npos)experimental_pa.half=10;
 if(scenario.find("60ms")!=std::string::npos)experimental_pa.half=30;
 if(const char*s=getenv("R89_IDLE_US"))idle_stride=atoi(s);
 bool relative=false,relative_e=false,dynamic=false;float feed=50;int commands=0,g92=0;int limit=argc>4?atoi(argv[4]):0;
 std::ifstream input(file);std::string text;int file_line=0;
 try{
 while(std::getline(input,text)){
  ++file_line;auto end=text.find(';');text=text.substr(0,end);if(text.find_first_not_of(" \r\t")==std::string::npos)continue;
  auto v=params(text);if(!v.count('G')&&!v.count('M'))continue; ++commands;current_line=commands;
  if(limit&&commands>limit)break;
  if(v.count('G')){int g=v['G'];
   if(g==90)relative=false;
   if(g==91)relative=true;
   if(g==28){sync();planner.leveling_active=bool(getenv("R89_MESH"));motion.position={0,0,0,0};planner.set_position_mm(motion.position);ftMotion.reset();}
   if(g==92){++g92;parser.p=v;GcodeSuite::G92();}
   if(g==0||g==1||g==2||g==3){
    if(v.count('F'))feed=v['F']/60;motion.feed=feed;
    auto target=motion.position;bool moved=false;
    for(int a=0;a<4;a++){char key="XYZE"[a];if(v.count(key)){target[a]=v[key]+((a==3?relative_e:relative)?motion.position[a]:0);moved=true;}}
    if(!dynamic&&scenario.find("dynamic")!=std::string::npos&&(scenario.find("flame")!=std::string::npos?commands>2000:(target.x==127.913f&&target.y==108.101f))){parser.p={{'K',.04f}};GcodeSuite::M900();dynamic=true;}
    if(moved){if(g==2||g==3)plan_arc(target,{v['I'],v['J']},g==2,v.count('P')?v['P']:0);else{planner.buffer_line(target,feed,0);motion.position=target;}}
   }
  }else{int m=v['M'];
   if(m==82)relative_e=false;if(m==83)relative_e=true;
   if(m==201){for(int a=0;a<4;a++)if(v.count("XYZE"[a]))planner.settings.max_acceleration_mm_per_s2[a]=v["XYZE"[a]];planner.refresh_acceleration_rates();}
   if(m==203){for(int a=0;a<4;a++)if(v.count("XYZE"[a]))planner.settings.max_feedrate_mm_s[a]=v["XYZE"[a]];}
   if(m==204){if(v.count('P'))planner.settings.acceleration=v['P'];if(v.count('R'))planner.settings.retract_acceleration=v['R'];if(v.count('T'))planner.settings.travel_acceleration=v['T'];if(v.count('S'))planner.settings.acceleration=planner.settings.travel_acceleration=v['S'];}
   if(m==400||m==109||m==190)sync();
   if(m==420){planner.leveling_active=v['S']!=0;if(v.count('Z'))planner.set_z_fade_height(v['Z']);}
   if(m==900&&v.count('K')){float k=v['K'];if(scenario.find("early02")!=std::string::npos)k=.02f;else if(scenario.find("K0")!=std::string::npos||scenario.find("dynamic")!=std::string::npos)k=0; parser.p={{'K',k}};GcodeSuite::M900();}
   if(m==9002){sync();if(v.count('S'))experimental_mode=v['S'];if(v.count('T'))experimental_pa.half=lround(v['T']*500);ft_config_t::prep_for_shaper_change();}
  }
  // Model host command availability; feed another block only after servicing the real producer and ISR.
  if(getenv("R89_FEED_AHEAD")){if(commands%8==0)marlin.idle();}else marlin.idle();
 }
 sync();
 }catch(std::exception&e){std::cerr<<e.what()<<" commands="<<commands<<"\n";return 3;}
 const auto&d=e3v3se::extrusion_diagnostics;
 std::cout<<"{\"status\":\"PASS\",\"commands\":"<<commands<<",\"file_line\":"<<file_line<<",\"samples\":"<<producer_seq<<",\"isr\":"<<consumer_seq<<",\"rises\":"<<rises<<",\"net\":"<<stepper.count_position.e<<",\"max_v\":"<<d.max_velocity<<",\"max_a\":"<<d.max_acceleration<<",\"min_rise_cycles\":"<<min_rise<<",\"min_reversal_pair_cycles\":"<<min_reverse_pair<<",\"rapid_pairs_lt_750us\":"<<rapid_pairs<<",\"g92\":"<<g92<<",\"dynamic_activated\":"<<(dynamic?"true":"false")<<",\"time_s\":"<<double(now)/72000000<<"}\n";
}
