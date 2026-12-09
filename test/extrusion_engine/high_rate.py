#!/usr/bin/env python3
from pathlib import Path
import subprocess,json
r=Path(__file__).resolve().parents[2];d=r/'.experimental/results/high-rate';d.mkdir(parents=True,exist_ok=True)
records=[]
for rate in (1,16,64,160,500):
 p=0;values=[]
 for n in range(1000):
  p+=rate if (n//7)%2==0 else -rate;values.append(p*65536+(n%3-1)*1000)
 values += [values[-1]]*60
 src=d/(str(rate)+'.q16.txt');src.write_text(''.join(str(v)+'\n'for v in values));c=[str(r/'.experimental/results/native/integration'),str(d),str(src)]
 result=subprocess.run(c,capture_output=True,text=True);(d/(str(rate)+'.log')).write_text(result.stdout+result.stderr)
 assert result.returncode==0,result.stderr
 records.append({'requested_events_per_second':rate*1000,'frames':len(values),'status':'PASS','hardware_throughput_claimed':False,'note':'Over-rate fixtures may be retimed. Only electrical minimums, counts and relative XYZ synchronization are asserted.'})
(d/'results.json').write_text(json.dumps(records,indent=2)+'\n');print('PASS high-frequency queue/edge fixtures at requested 1k,16k,64k,160k,500k E events/s; no measured ARM throughput claim')
