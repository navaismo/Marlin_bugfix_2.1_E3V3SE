#!/usr/bin/env python3
"""Render regenerated simulation CSV as GTKWave VCD and standalone SVG."""
import argparse
import csv
from html import escape
from pathlib import Path

p=argparse.ArgumentParser();p.add_argument('artifacts',type=Path);a=p.parse_args();b=a.artifacts

def read(name):
    return list(csv.DictReader((b/'traces'/name).open()))

def write_vcd(path,signals):
    symbols={name:chr(33+i)for i,name in enumerate(signals)}
    lines=['$timescale 1ns $end','$scope module simulation $end']
    lines += ['$var wire 1 '+symbols[n]+' '+n+' $end'for n in signals]
    lines += ['$upscope $end','$enddefinitions $end']
    events=[]
    for name,values in signals.items():
        for time,value in values:events.append((max(0,int(time)),symbols[name],int(bool(value))))
    last=None
    for time,symbol,value in sorted(events,key=lambda item:item[0]):
        if time!=last:lines.append('#'+str(time));last=time
        lines.append(str(value)+symbol)
    path.write_text('\n'.join(lines)+'\n')

def svg(path,title,subtitle,signals,start,end):
    width=1080;left=180;right=1020;top=90;row=60;height=top+len(signals)*row+55
    out=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
         '<rect width="100%" height="100%" fill="white"/>',
         f'<text x="24" y="30" font-family="sans-serif" font-size="20">{escape(title)}</text>',
         f'<text x="24" y="55" font-family="sans-serif" font-size="12">{escape(subtitle)}</text>']
    def x(t):return left+(t-start)/(end-start)*(right-left)
    for i in range(9):
        pos=left+i*(right-left)/8;time=(end-start)*i/8/1000
        out += [f'<path d="M {pos} 76 V {height-30}" stroke="#ddd"/>',f'<text x="{pos}" y="{height-12}" font-size="11">{time:.1f} us</text>']
    for i,(name,values) in enumerate(signals.items()):
        y=top+i*row;level=values[0][1] if values else 0;points=[(left,y+25-20*level)]
        for time,value in values:
            if time<start:level=value;points=[(left,y+25-20*level)];continue
            if time>end:break
            points.extend([(x(time),y+25-20*level),(x(time),y+25-20*value)]);level=value
        points.append((right,y+25-20*level))
        color='#1864ab'if 'reference' in name or 'baseline' in name else '#b04a00'
        out += [f'<text x="15" y="{y+15}" font-family="sans-serif" font-size="12">{escape(name)}</text>',
                '<polyline fill="none" stroke="'+color+'" stroke-width="1.4" points="'+' '.join(f'{a:.2f},{z:.2f}'for a,z in points)+'"/>']
    out.append('</svg>');path.write_text('\n'.join(out)+'\n')

for case in ['valid','repeated','axes','init','missing','bad_crc','retry','wrong_header','truncated','bad_stop']:
    signals={}
    for kind in ['reference','compat']:
        rows=read('uart-'+kind+'-'+case+'.csv');tx=[r for r in rows if r['event']=='tx']
        origin=int(tx[0]['cycles']);time=lambda r:round((int(r['cycles'])-origin)*1000/72)
        for pin,axis in [(28,'x'),(29,'y'),(30,'z'),(31,'e')]:
            for event,label,initial in [('tx','tx',1),('mode','output',1),('sample','rx_sample',1)]:
                values=[(0,initial)]+[(time(r),int(r['value']))for r in rows if r['event']==event and int(r['pin'])==pin and time(r)>=0]
                signals[kind+'_'+axis+'_'+label]=values
        tick=[(0,0)]
        for r in rows:
            if r['event']=='tick'and time(r)>=0:tick.extend([(time(r),1),(time(r)+100,0)])
        signals[kind+'_timer_tick']=tick
    write_vcd(b/'traces'/('uart-comparison-'+case+'.vcd'),signals)
    if case=='valid':
        chosen={k:signals[k]for k in ['reference_x_tx','compat_x_tx','reference_x_output','compat_x_output','reference_x_rx_sample','compat_x_rx_sample']}
        svg(b/'traces/uart-comparison.svg','UART reference / compatibility — regenerated simulation',
            '1225 cycles/tick at 72 MHz; origins aligned to first TX start. RX reclaim deliberately waits longer in compatibility.',chosen,0,7500000)

for engine in ['standard','ft']:
    signals={};origins=[]
    for variant in ['baseline','candidate']:
        rows=read('step-'+variant+'-'+engine+'.csv')
        for axis,name in [(0,'x'),(1,'y'),(2,'z'),(3,'e')]:
            values=[(0,0)]+[(int(r['ns']),int(r['value']))for r in rows if int(r['axis'])==axis]
            signals[variant+'_'+name]=values
        origins.append([int(r['ns'])for r in rows if r['axis']=='0'][132])
    # Align the high-rate segment so the conventional E pulses are visible.
    aligned={}
    for name,values in signals.items():
        origin=origins[0 if name.startswith('baseline')else 1]
        initial=0
        for t,v in values:
            if t<origin:initial=v
        aligned[name]=[(0,initial)]+[(t-origin,v)for t,v in values if t>=origin]
    write_vcd(b/'traces'/('step-comparison-'+engine+'.vcd'),aligned)
    svg(b/'traces'/('step-comparison-'+engine+'.svg'),engine+' STEP comparison — regenerated simulation',
        'Source-extracted pulse paths; synthetic GPIO cost 500 ns/store. Width and sustainable rate are NOT hardware measurements.',
        {k:aligned[k]for k in ['baseline_x','candidate_x','baseline_e','candidate_e']},0,125000)
print('Generated 12 comparative VCD traces and 3 SVG diagrams; all are simulated.')
