#!/usr/bin/env python3
from pathlib import Path
import subprocess,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';p=D/'tests/shaper-settings.cpp'
s=(D/'replay/real_marlin.cpp').read_text();s=s[:s.index('int main(int argc')]+r'''
int main(){FTMotion::update_shaping_params();std::cout<<"largest_delay_frames="<<FTMotion::shaping.largest_delay_samples<<"\n";for(int axis=0;axis<2;axis++){auto &v=axis?FTMotion::shaping.Y:FTMotion::shaping.X;std::cout<<"axis="<<axis<<" max_i="<<int(v.max_i)<<" Ni:";for(int i=0;i<=v.max_i;i++)std::cout<<' '<<v.Ni[i];std::cout<<"\n";}}
''';p.write_text(s);cmd=['g++','-std=gnu++17','-O2','-fsingle-precision-constant',str(p),'-o',str(p.with_suffix(''))];q=subprocess.run(cmd,capture_output=True,text=True);(D/'logs/shaper-settings-compile.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr;q=subprocess.run([str(p.with_suffix(''))],capture_output=True,text=True);assert q.returncode==0;(D/'data/shaper-delay.txt').write_text(q.stdout);(D/'data/shaper-settings-command.json').write_text(json.dumps(cmd,indent=2)+'\n');print(q.stdout)
