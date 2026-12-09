#!/usr/bin/env python3
"""Regenerate simulations from actual reference and compatibility C++ sources."""
import argparse
import csv
import json
from pathlib import Path
import re
import subprocess

p=argparse.ArgumentParser()
p.add_argument('artifacts',type=Path)
p.add_argument('--harness',type=Path,default=Path(__file__).resolve().parent)
a=p.parse_args();b=a.artifacts.resolve();h=a.harness.resolve();out=b/'tests/uart';out.mkdir(parents=True,exist_ok=True)

def function(text,signature):
    start=text.index(signature);i=text.index('{',start)+1;depth=1
    while depth:
        depth+=(text[i]=='{')-(text[i]=='}');i+=1
    return text[start:i]+'\n'

commands=[]
def run(cmd):
    commands.append([str(v)for v in cmd]);r=subprocess.run(cmd,capture_output=True,text=True)
    if r.returncode:raise RuntimeError(r.stderr[-6000:]+r.stdout[-1000:])
    return r.stdout

results=[]
for kind in ['reference','compat']:
    dest=out/kind;dest.mkdir(exist_ok=True)
    ref=b/'reference/SoftwareSerialM'
    compat=b/'sources/standalone/Marlin/src/e3v3se'
    library=b/'reference/TMCStepper' if kind=='reference' else b/'sources/standalone/.pio/libdeps/_marlin/STM32F103RET6_creality/TMCStepper'
    source=(library/'src/source/TMC2208Stepper.cpp').read_text()
    header='''#include "uart_sim.hpp"
#ifdef SIM_REFERENCE
#include "SoftwareSerial.h"
using SerialType=SoftwareSerial;
#else
#include "CrealityTMCSerial.h"
using SerialType=CrealityTMCSerial;
#endif
#define TMC_READ 0
#define TMC_WRITE 128
#define HAS_HALF_DUPLEX_MODE 0
#define TMC2208_SYNC 5
struct TMC2208Stepper {
SerialType serial;uint8_t slave_address=0;bool CRCerror=false;uint16_t bytesWritten=0;
static constexpr uint8_t replyDelay=2,abort_window=5,max_retries=2;
explicit TMC2208Stepper(uint16_t pin):serial(pin,pin){serial.begin(19200);serial.end();}
void preReadCommunication(){serial.listen();}void postReadCommunication(){serial.end();}
void preWriteCommunication(){}void postWriteCommunication(){}
int available(){return serial.available();}int16_t serial_read(){return serial.read();}
uint8_t serial_write(uint8_t v){return serial.write(v);}
uint8_t calcCRC(uint8_t[],uint8_t);uint64_t _sendDatagram(uint8_t[],uint8_t,uint16_t);
uint32_t read(uint8_t);void write(uint8_t,uint32_t);
};
'''
    for sig in ['uint8_t TMC2208Stepper::calcCRC(', 'uint64_t TMC2208Stepper::_sendDatagram(', 'uint32_t TMC2208Stepper::read(', 'void TMC2208Stepper::write(']:header+=function(source,sig)
    (dest/'generated-transaction.hpp').write_text(header)
    if kind=='reference':
        text=(ref/'SoftwareSerial.cpp').read_text()
        text,count=re.subn(r'while\s*\(active_out\)\s*;', 'while(active_out) sim_spin();',text)
        assert count==3,count
        (dest/'reference-SoftwareSerial.cpp').write_text(text)
        sources=[dest/'reference-SoftwareSerial.cpp',ref/'HAL_softserial_STM32F1.cpp']
        defines=['-DSIM_REFERENCE','-DTARGET_STM32F1','-DSoftwareSerial=ReferenceSerial']
    else:sources=[compat/'CrealityTMCSerial.cpp'];defines=['-DCREALITY_TMC_UART_COMPAT=1','-DHAL_STM32','-DSTM32F103xE']
    cmd=['g++','-std=c++17','-O2','-Wall','-Wextra',*['-I'+str(v)for v in [h,dest,ref,compat]],*defines,
         str(h/'uart_sim.cpp'),str(h/'uart_main.cpp'),*[str(v)for v in sources],'-o',str(dest/'uart-test')]
    run(cmd)
    cases=['valid','repeated','axes','init','missing','bad_crc','retry','wrong_header','truncated','bad_stop']
    if kind=='compat':cases+=['stalled','masked']
    for case in cases:
        text=run([str(dest/'uart-test'),case,str(b/'traces'/('uart-'+kind+'-'+case+'.csv'))]);result=json.loads(text)
        if kind=='compat':assert result['overlap_events']==0,result
        result['implementation']=kind;results.append(result);print(kind,case,'PASS',flush=True)

comparisons=[]
for case in cases:
    if case in ['stalled','masked']:continue
    data={}
    for kind in ['reference','compat']:
        rows=list(csv.DictReader((b/'traces'/('uart-'+kind+'-'+case+'.csv')).open()))
        data[kind]=[(int(r['cycles']),r['event'],int(r['pin']),int(r['value']))for r in rows]
    for pin in [28,29,30,31]:
        tx={k:[r for r in rows if r[1]=='tx' and r[2]==pin]for k,rows in data.items()}
        assert len(tx['reference'])==len(tx['compat']),(case,pin)
        for start in range(0,len(tx['compat']),40):
            ref=tx['reference'][start:start+40];cur=tx['compat'][start:start+40]
            assert [(r[0]-ref[0][0],r[3])for r in ref]==[(r[0]-cur[0][0],r[3])for r in cur],(case,pin,start)
    # Compare receive phase and output-to-input turnaround for a single request.
    if case=='valid':
        metrics={}
        for kind,rows in data.items():
            tx=[r for r in rows if r[1]=='tx' and r[2]==28]
            release=next(r[0]for r in rows if r[1]=='mode' and r[2]==28 and r[3]==0 and r[0]>tx[0][0])
            samples=[(r[0]-tx[0][0],r[3])for r in rows if r[1]=='sample' and r[2]==28]
            metrics[kind]={'tick_cycles':1225,'byte_start_interval_cycles':tx[10][0]-tx[0][0],
                           'turnaround_from_stop_start_cycles':release-tx[-1][0], 'samples':samples}
        assert metrics['reference']['samples']==metrics['compat']['samples'][:len(metrics['reference']['samples'])]
        for name in ['byte_start_interval_cycles','turnaround_from_stop_start_cycles']:
            assert metrics['reference'][name]==metrics['compat'][name]
        (b/'tests/uart-timing.json').write_text(json.dumps(metrics,indent=2)+'\n')
    comparisons.append({'case':case,'tx_bits_and_byte_spacing_match':True})
(b/'tests/uart-results.json').write_text(json.dumps(results,indent=2)+'\n')
(b/'tests/uart-comparison.json').write_text(json.dumps(comparisons,indent=2)+'\n')
(b/'tests/uart-commands.json').write_text(json.dumps(commands,indent=2)+'\n')
print('PASS:',len(results),'regenerated native executions; wire TX comparison passed.')
