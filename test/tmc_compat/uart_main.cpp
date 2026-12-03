#include "generated-transaction.hpp"
int main(int argc,char** argv){
  assert(argc==3);auto& s=sim();s.scenario=argv[1];
  banks[0].IDR.bank=banks[0].BSRR.bank=0;banks[1].IDR.bank=banks[1].BSRR.bank=1;
  TMC2208Stepper x(28),y(29),z(30),e(31);
  int reads=0;
  if(s.scenario=="axes")for(auto* p:{&x,&y,&z,&e}){auto v=p->read(7);assert(v==(p==&e?0:0x2000034D));reads++;}
  else if(s.scenario=="repeated")for(int i=0;i<32;i++){assert(x.read(7)==0x2000034D);reads++;}
  else if(s.scenario=="init"){
    x.write(0,0xC0);x.write(0x10,0xA0804);
    assert(x.read(0)==0xC0);assert(x.read(0x10)==0xA0804);assert(x.read(2)==2);reads=3;
  }
  else if(s.scenario=="stalled"){
    #ifndef SIM_REFERENCE
      assert(x.serial.write(5)==1);s.frozen=true;assert(x.serial.write(0)==0);assert(s.modes[28]==0);
    #endif
  }
  else if(s.scenario=="masked"){
    #ifndef SIM_REFERENCE
      __disable_irq();assert(x.serial.write(5)==0);assert(__get_PRIMASK()==1);__set_PRIMASK(0);
    #endif
  }
  else {bool valid=s.scenario=="valid"||s.scenario=="retry";assert(x.read(7)==(valid?0x2000034D:0));reads++;}
  FILE* file=std::fopen(argv[2],"w");assert(file);std::fprintf(file,"cycles,event,pin,value\n");
  for(auto& v:s.events)std::fprintf(file,"%llu,%s,%d,%u\n",(unsigned long long)v.time,v.kind.c_str(),v.pin,v.value);
  std::fclose(file);
  std::printf("{\"case\":\"%s\",\"reads\":%d,\"requests\":%u,\"cycles\":%llu,\"overlap_events\":%u,\"status\":\"PASS\"}\n",argv[1],reads,s.requests,(unsigned long long)s.now,s.overlaps);
}
