#!/usr/bin/env python3
"""Evaluate low-resolution binary masks against matching supersampled masks.
Inputs are depth-winning leaf masks, not beauty-image thresholds. Supersampled
reference must be generated using the same geometry/view/alpha cutoff and an
explicit documented sampling policy. This is an approximation, not ground truth.
"""
import argparse,csv,json
from pathlib import Path
import numpy as np
from PIL import Image

def read_mask(path):
    with Image.open(path) as im:
        a=np.asarray(im.convert('L'))
    if not np.isin(a,[0,255]).all():raise ValueError(f'nonbinary mask: {path}')
    return a.astype(np.float32)/255

def reduce_reference(high,shape):
    h,w=shape;H,W=high.shape
    if H%h or W%w or H//h!=W//w or H//h<2:raise ValueError('reference must have same integer supersampling ratio on both axes >=2')
    n=H//h;return high.reshape(h,n,w,n).mean(axis=(1,3),dtype=np.float64)

def measures(low,ref):
    if low.shape!=ref.shape:raise ValueError('shape mismatch')
    delta=low-ref;support=(low>0)|(ref>0);count=int(support.sum());union=np.maximum(low,ref).sum();overlap=np.minimum(low,ref).sum()
    return {'pixels':low.size,'reference_area':float(ref.sum()),'retained_area':float(low.sum()),'area_bias':float(delta.sum()),'relative_area_bias':float(delta.sum()/ref.sum()) if ref.sum()>0 else None,'full_mae':float(np.abs(delta).mean()),'support_mae':float(np.abs(delta[support]).mean()) if count else 0.,'soft_iou':float(overlap/union) if union>0 else 1.,'false_positive_area':float(np.maximum(delta,0).sum()),'false_negative_area':float(np.maximum(-delta,0).sum())},delta

def list_masks(p):
    files={}
    for f in p.iterdir():
        if f.suffix.lower() not in ('.pgm','.png'):continue
        if f.stem in files:raise ValueError('duplicate frame stem')
        files[f.stem]=f
    if not files:raise ValueError(f'no masks at {p}')
    return files

def evaluate(ordinary,coverage,reference,output):
    groups=[list_masks(p) for p in (ordinary,coverage,reference)]
    if set(groups[0])!=set(groups[1]) or set(groups[0])!=set(groups[2]):raise ValueError('frame sets differ')
    keys=sorted(groups[0],key=lambda k:(int(k),k) if k.isdigit() else (0,k));records=[];last={}
    for key in keys:
        a,b,hi=(read_mask(group[key]) for group in groups)
        if a.shape!=b.shape:raise ValueError('policy mask shapes differ')
        ref=reduce_reference(hi,a.shape)
        for mode,low in [('ordinary',a),('coverage',b)]:
            stats,delta=measures(low,ref);prev=last.get(mode);stats.update(frame=key,policy=mode,residual_change_mae=float(np.abs(delta-prev).mean()) if prev is not None else None);records.append(stats);last[mode]=delta
    output.mkdir(parents=True,exist_ok=True)
    with (output/'per-frame.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=['frame','policy',*[k for k in records[0] if k not in ('frame','policy')]]);w.writeheader();w.writerows(records)
    summary={}
    for mode in ('ordinary','coverage'):
        rec=[r for r in records if r['policy']==mode];summary[mode]={'frames':len(rec)}
        for metric in ('full_mae','support_mae','soft_iou','relative_area_bias','residual_change_mae'):
            x=[r[metric] for r in rec if r[metric] is not None]
            if x:summary[mode][metric]={'median':float(np.median(x)),'p95':float(np.percentile(x,95)),'max':float(max(x))}
    (output/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');return summary

def self_test():
    h=np.array([[1,1,0,0],[1,0,0,0],[0,0,1,1],[0,0,1,1]],float);ref=reduce_reference(h,(2,2));assert np.array_equal(ref,[[.75,0],[0,1]])
    a=np.array([[1,0],[0,1]]);b=np.array([[0,0],[0,1]]);ma,_=measures(a,ref);mb,_=measures(b,ref);assert ma['full_mae']==.0625 and mb['full_mae']==.1875 and ma['area_bias']==.25
    try:reduce_reference(h,(3,2));raise AssertionError('invalid shape accepted')
    except ValueError:pass
    empty=np.zeros((2,2),dtype=float);stats,residual=measures(empty,empty)
    assert stats['soft_iou']==1 and stats['full_mae']==0 and stats['relative_area_bias'] is None and not residual.any()
    print('PASS: fractional area, bias, soft overlap, empty masks, invalid shape')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--self-test',action='store_true');p.add_argument('dirs',nargs='*',type=Path);a=p.parse_args()
    if a.self_test:self_test()
    else:
        if len(a.dirs)!=4:p.error('ordinary coverage reference output')
        print(json.dumps(evaluate(*a.dirs),indent=2))
