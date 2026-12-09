#include "uart_sim.hpp"
#include <algorithm>
GPIO_TypeDef banks[2]; GPIODev devices[2]={{&banks[0]},{&banks[1]}}; PinMap PIN_MAP[32];
HardwareTimer Timer1(1),Timer2(2),Timer3(3),Timer4(4),Timer5(5),Timer8(8);
Simulation& sim(){static Simulation s;return s;}
Simulation::Simulation(){levels.fill(1);for(int p=0;p<32;p++)PIN_MAP[p]={&devices[p/16],uint8_t(p%16)};}
void Simulation::record(const char* kind,int pin,uint32_t value){events.push_back({now,kind,pin,value});}
void Simulation::sync_modes(){
  for(int p=0;p<32;p++){
    auto& bank=banks[p/16];uint32_t conf=p%16<8?bank.CRL:bank.CRH;
    int mode=((conf>>((p%8)*4))&3)?1:0;
    if(mode!=modes[p]){modes[p]=mode;record("mode",p,mode);if(mode)line(p);}
  }
}
bool Simulation::line(int p){
  const auto& d=drivers[p];bool active=false,v=true;
  if(d.start && now>=d.start){uint64_t bit=(now-d.start)/3750;size_t byte=bit/10;int n=bit%10;
    if(byte<d.bytes.size()){active=true;v=n==0?false:n==9?!d.bad_stop:bool(d.bytes[byte]>>(n-1)&1);}}
  if(active && modes[p]){overlaps++;record("overlap",p,v);}
  if(p==force_low && !modes[p])return false;return modes[p]?levels[p]:v;
}
void Simulation::service(){
  if(nvic_pending && nvic_enabled && !frozen && !primask && !in_isr){
    nvic_pending=false;
    if(uie && uif && callback){uif=false;record("tick",-1,1);in_isr=true;callback();in_isr=false;sync_modes();}
  }
}
void Simulation::advance(uint64_t to){
  sync_modes();
  while(running && next_tick<=to){
    now=next_tick;next_tick+=period;uif=true;if(uie&&nvic_enabled)nvic_pending=true;service();
  }
  now=to;service();sync_modes();
}
uint8_t crc8(const std::vector<uint8_t>& bytes){
  uint8_t crc=0;for(auto current:bytes)for(int i=0;i<8;i++){if((crc>>7)^(current&1))crc=(crc<<1)^7;else crc<<=1;current>>=1;}return crc;
}
void Simulation::request(int p){
  auto& v=bits[p];if(v.size()%10)return;
  size_t start=v.size()-10;uint8_t byte=0;assert(v[start]==0 && v[start+9]==1);
  for(int i=0;i<8;i++)byte|=v[start+1+i]<<i;
  record("byte",p,byte);
  auto& packet=datagrams[p];packet.push_back(byte);
  if(packet.size()<3 || packet.size()<((packet[2]&128)?8u:4u))return;
  auto request=packet;packet.clear();auto crc=request.back();request.pop_back();assert(crc8(request)==crc);
  assert(request[0]==5);
  if(p==31)return;
  if(request[2]&128){registers[p][request[2]&127]=uint32_t(request[3])<<24|uint32_t(request[4])<<16|uint32_t(request[5])<<8|request[6];registers[p][2]++;return;}
  ++requests;
  if(scenario=="missing" || (scenario=="axes" && p==31))return;
  uint32_t result=request[2]==6?0x2000034D:registers[p][request[2]];
  std::vector<uint8_t> reply={5,255,request[2],uint8_t(result>>24),uint8_t(result>>16),uint8_t(result>>8),uint8_t(result)};reply.push_back(crc8(reply));
  if(scenario=="bad_crc" || (scenario=="retry" && requests==1))reply.back()^=1;
  if(scenario=="wrong_header")reply[2]=8;
  if(scenario=="truncated")reply.resize(4);
  drivers[p]={now+3675+8*3750,reply,scenario=="bad_stop"};
}
void Simulation::written(int bank,uint32_t value){
  sync_modes();
  for(int i=0;i<16;i++)if((value&(1u<<i))||(value&(1u<<(i+16)))){
    int p=bank*16+i;levels[p]=bool(value&(1u<<i));
    if(in_isr && modes[p]){record("tx",p,levels[p]);bits[p].push_back(levels[p]);request(p);}
  }
}
Register::operator uint32_t()const volatile{
  uint32_t value=0;for(int i=0;i<16;i++){
    int p=bank*16+i;bool bit=sim().line(p);value|=uint32_t(bit)<<i;
    if(sim().in_isr && !sim().modes[p] && p>=28)sim().record("sample",p,bit);
  }return value;
}
void Register::operator=(uint32_t v)volatile{value=v;sim().written(bank,v);}
void sim_spin(){sim().advance(sim().now+72);}
void pinMode(uint16_t p,int mode){
  auto& b=banks[p/16];uint32_t& c=p%16<8?b.CRL:b.CRH;int shift=(p%8)*4;
  c=(c&~(15u<<shift))|uint32_t(mode==OUTPUT?3:8)<<shift;
  sim().sync_modes();
}
