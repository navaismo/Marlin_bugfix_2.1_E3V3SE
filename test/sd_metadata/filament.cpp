#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
extern "C" char *dtostrf(double,signed char,unsigned char,char*);

// The runner inserts the actual production converter here.

unsigned cases=0, rejected=0;
void compare(const char *input) {
 char field[16]={};strncpy(field,input,15);
 const double parsed=atof(field);const float now=filament_metadata_mm(field);
 if(!std::isfinite(parsed)||fabs(parsed)>3e12||fabs(double(float(parsed)*.001f))>=2147483648.0){assert(now==0);++rejected;return;}
 const float old=float(parsed);char a[32],b[32];
 dtostrf(old*.001f,0,2,a);dtostrf(now*.001f,0,2,b);
 if(strcmp(a,b)){std::cerr<<"DIFFERENCE ["<<field<<"] "<<a<<" "<<b<<"\n";abort();}++cases;
}
int main(int argc,char**argv){
 uint32_t seed=0x12345678;char p[96];
 for(unsigned n=0;n<200000;++n){seed=seed*1664525U+1013904223U;snprintf(p,sizeof p,"%u.%02u",seed%1000000U,(seed>>16)%100U);compare(p);}
 for(const char*s:{"0","0.00","  +433.62","\t433.62","-433.62","123456789.01234","1e3","1E-3","0x1.8p2","nan","inf","garbage",".5","433.62mm"})compare(s);
 std::ifstream file(argv[1]);std::string line;while(std::getline(file,line))compare(line.c_str());
 // Decimal, scientific and hexadecimal encodings near the display boundary,
 // power-of-two transitions, formatter domain limit and subnormal zero cutoff.
 for(unsigned n=0;n<300000;++n){
  seed=seed*1664525U+1013904223U;const uint32_t cent=seed%100000000U;
  for(double delta:{-0.02,-0.0000001,0.,0.0000001,0.02}){
   double mm=double(cent)*10.+5.+delta;
   for(const char*format:{"%.9f","%.12g","%.6a"}){snprintf(p,sizeof p,format,mm);compare(p);}
  }
 }
 for(unsigned n=0;n<200000;++n){seed=seed*1664525U+1013904223U;double mm=1e12+double(seed%1200000000U)*1000.;snprintf(p,sizeof p,"%.0f",mm);compare(p);snprintf(p,sizeof p,"-%.0f",mm);compare(p);}
 for(int exp=-60;exp<=40;++exp){
  for(int n=1;n<=1000;++n){snprintf(p,sizeof p,"%de%d",n,exp);compare(p);snprintf(p,sizeof p,"-%de%d",n,exp);compare(p);}
 }
 for(const char*s:{"800184.97","728104.97","735644.98","848674.98","726304.98","764834.97","870744.97","991664.97","756265.00","642044.98","528984.97","519564.95",
   "+", "-", ".", "1e", "1e+", "1e-", "1.2.3", "  \v\f\r+5.0", "1e999999999999", "-1e9999999999", "1e-9999999999", "NaN(1)", "INFINITY", "0x1p999999999", "0x1p-99999999", "0x.p2", "0x1p", "1000000000000", "1000000000001", "-1000000000000", "-1000000000001", "6.999485e-43", "6.999486e-43"})compare(s);
 for(const char *s:{"-6999485828e-52","-6999485829e-52","-6999485830e-52","-6999485831e-52","-699948581e-51","-699948582e-51","-699948583e-51","-699948584e-51","-69994857e-50","-69994858e-50","-69994859e-50","-69994860e-50","-6999484e-49","-6999485e-49","-6999486e-49","-6999487e-49","-699947e-48","-699948e-48","-699949e-48","-699950e-48","-69993e-47","-69994e-47","-69995e-47","-69996e-47","-6998e-46","-6999e-46","-7000e-46","-7001e-46","-698e-45","-699e-45","-700e-45","-701e-45","-68e-44","-69e-44","-70e-44","-71e-44","-5e-43","-6e-43","-7e-43","-8e-43"})compare(s);
 // Adjacent float boundaries and signed values, including every subnormal
 // around the mm-to-m zero boundary.
 for(int n=1;n<=1000;++n){float x=std::ldexp(float(n),-149);for(float sign:{-1.f,1.f}){snprintf(p,sizeof p,"%.8e",double(x*sign));compare(p);}}
 std::cout<<"PASS metadata display equivalence "<<cases<<" safe-domain cases; "<<rejected<<" safe fallbacks\n";
}
