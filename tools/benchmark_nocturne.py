"""Reproducible benchmark of imported animated Nocturne GLBs."""
import argparse
import json
import pathlib
import os
from benchmark_thor import scenario, nocturne_pool, seeded_roster

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=pathlib.Path)
    p.add_argument('--catalog',type=pathlib.Path,default=pathlib.Path(__file__).resolve().parents[1]/'catalog')
    p.add_argument('--count',type=int,choices=[1,2,4,8],default=8)
    p.add_argument('--seed',type=int,default=941)
    p.add_argument('--seconds',type=int,default=60)
    p.add_argument('--mode',choices=['idle','walk','battle'],default='idle')
    p.add_argument('--suite',action='store_true')
    p.add_argument('--alpha-scan',choices=['legacy','fast'],default='fast')
    p.add_argument('--output',type=pathlib.Path,required=True)
    a=p.parse_args()
    if a.seconds<10 or (not a.suite and a.mode=='battle' and a.count<2):p.error('Invalid scenario')
    try: import psutil
    except ImportError:p.error('Install psutil via your package manager')
    exe=a.exe.resolve(); output=a.output.resolve()
    if not exe.is_file():p.error('Executable not found')
    pool=nocturne_pool(a.catalog)
    # Same ordered roster for each mode and both scanner implementations.
    roster=seeded_roster(pool,8,a.seed)
    print('Seed:',a.seed,'Roster:',', '.join(roster),flush=True)
    os.environ['DSP_BENCHMARK_CONTROLLED']='1'
    os.environ.setdefault('DSP_BENCHMARK_ALLOW_OVERLAP','1')
    if a.suite:
        output.mkdir(parents=True,exist_ok=False)
        for count in (1,2,4,8):
            for mode in ('idle','walk','battle'):
                if count==1 and mode=='battle':continue
                scenario(exe,output/f'{count}-{mode}',count,mode,a.seconds,psutil,roster[:count],a.seed,a.alpha_scan)
    else:
        scenario(exe,output,a.count,a.mode,a.seconds,psutil,roster[:a.count],a.seed,a.alpha_scan)
if __name__=='__main__':main()
