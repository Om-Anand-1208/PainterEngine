"""Emit deterministic interleaved case plan. Adapt canonical benchmark_m8b.py to execute it."""
import json, random, argparse
from pathlib import Path
PRESETS={'low':(65,512,'off'),'medium':(80,512,'all'),'high':(100,1024,'all'),'ultra':(100,2048,'all')}
def plan(repeats=3):
    if not 1<=repeats<=3:raise ValueError('repeats 1..3')
    cases=[]
    for rep in range(1,repeats+1):
        block=[]
        for scene in ('pool','valley'):
            for q,(s,h,e) in PRESETS.items():
                block.append(dict(scene=scene,quality=q,scale=s,shadow=h,effects=e if scene=='pool' else ('clouds' if e=='all' else 'off'),cap=60,repeat=rep,kind='preset'))
            for s in (65,80,100):
                block.append(dict(scene=scene,quality='custom',scale=s,shadow=512,effects='all' if scene=='pool' else 'clouds',cap=60,repeat=rep,kind='scale-only'))
        random.Random(1729+rep).shuffle(block);cases.extend(block)
    return cases
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--repeats',type=int,default=3);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.write_text(json.dumps(plan(a.repeats),indent=2)+'\n')
