#!/usr/bin/env python3
"""Original bounded spatial growth prototype. Y-up, metres. Requires NumPy.
Output is a branch graph and anchored sprig placements, not a finished GLB.
"""
import argparse, json, math
from pathlib import Path
import numpy as np

def unit(v):
    n=np.linalg.norm(v)
    if n<1e-10: raise ValueError('zero axis')
    return v/n

def generate(seed=817, targets=850, cap=540):
    if not 100<=targets<=2000 or not 100<=cap<=1500: raise ValueError('bounded targets/cap')
    rng=np.random.default_rng(seed)
    # Uneven, broad crown envelope, with multiple overlapping volumes and gaps.
    lobes=[(-1.45,4.2,.30,1.7,1.35,1.6),(1.3,4.55,-.45,1.65,1.4,1.6),(.15,5.35,.55,1.7,1.35,1.55),(-.25,4.35,-1.1,1.55,1.3,1.5)]
    points=[]
    while len(points)<targets:
        cx,cy,cz,rx,ry,rz=lobes[int(rng.integers(len(lobes)))]; q=rng.uniform(-1,1,3)
        if np.dot(q,q)>1 or np.dot(q,q)<.10: continue
        p=np.array([cx,cy,cz])+q*np.array([rx,ry,rz])
        if p[1]>2.95: points.append(p)
    attraction=np.array(points)
    pos=[np.array([0.,0.,0.])]; parent=[-1]
    for y in np.arange(.35,5.26,.35):
        pos.append(np.array([.12*math.sin(y*.8),y,.08*math.sin(y*1.2)]));parent.append(len(pos)-2)
    trunk=len(pos)
    # Fixed iteration order, one child per assigned node per iteration. No random screen-space placement.
    for _ in range(100):
        if len(pos)>=cap or not len(attraction):break
        P=np.array(pos); delta=attraction[:,None,:]-P[None,:,:]; d2=np.einsum('ijk,ijk->ij',delta,delta)
        near=d2.argmin(axis=1);dist=np.sqrt(d2[np.arange(len(near)),near]); keep=dist>.26
        attraction=attraction[keep];near=near[keep];dist=dist[keep]
        if not len(near):break
        assigned=dist<1.9; made=0
        for i in sorted(set(near[assigned].tolist())):
            if len(pos)>=cap:break
            if i==0 or P[i,1]<2.55:continue
            v=attraction[assigned & (near==i)]-P[i]; v=v/np.linalg.norm(v,axis=1)[:,None]
            direction=unit(v.mean(axis=0)+np.array([0,.08,0])+rng.normal(0,.035,3))
            q=P[i]+.30*direction
            if q[1]<2.6 or min(np.linalg.norm(q-p) for p in pos)<.12:continue
            pos.append(q);parent.append(i);made+=1
        if not made:break
    children=[[] for _ in pos]
    for i,p in enumerate(parent):
        if p>=0:children[p].append(i)
    # Pipe-like radius heuristic, not structural simulation. Parent radius >= child radius.
    tips=[1.0]*len(pos)
    for i in range(len(pos)-1,-1,-1):
        if children[i]:tips[i]=sum(tips[j] for j in children[i])
    radius=[min(.43,max(.009,.009*math.sqrt(n))) for n in tips]
    for i in range(trunk):radius[i]=max(radius[i],.42*(1-pos[i][1]/5.65)**1.1)
    cards=[]
    # Attach to distributed fine branches; do not place cards on the trunk.
    for i in range(trunk,len(pos)):
        if radius[i]>.04 or len(cards)>=650:continue
        p=parent[i];axis=unit(pos[i]-pos[p]);count=2 if not children[i] else 1
        for _ in range(count):
            if len(cards)>=650:break
            t=float(rng.uniform(.35,.98)); anchor=pos[p]+t*(pos[i]-pos[p]);direction=unit(axis*.45+rng.normal(0,.65,3)+np.array([0,-.12,0]))
            h=float(rng.uniform(.34,.72));cards.append(dict(edge=i,t=t,anchor=anchor.tolist(),direction=direction.tolist(),height=h,width=h*float(rng.uniform(.65,.95)),roll=float(rng.uniform(-math.pi,math.pi)),sprite=int(rng.integers(4))))
    return dict(seed=seed,trunk_count=trunk,positions=[p.tolist() for p in pos],parent=parent,radius=radius,cards=cards,remaining_targets=len(attraction))

def validate(g):
    p=np.array(g['positions']);pa=g['parent'];r=g['radius'];assert len(p)==len(pa)==len(r) and pa[0]==-1
    assert np.isfinite(p).all() and all(math.isfinite(x) and x>0 for x in r)
    for i in range(1,len(p)):
        assert 0<=pa[i]<i and np.linalg.norm(p[i]-p[pa[i]])>.1
        assert r[pa[i]]+1e-10>=r[i]
    assert len(g['cards'])>80 and len(g['cards'])<=650
    for c in g['cards']:
        i=c['edge'];assert i>=g['trunk_count'] and 0<=c['t']<=1
        assert np.allclose(c['anchor'],p[pa[i]]+c['t']*(p[i]-p[pa[i]]))
        assert abs(np.linalg.norm(c['direction'])-1)<1e-8 and c['width']>0 and c['height']>0 and 0<=c['sprite']<4

def preview(g,path):
    # Schematic projected graph and sprig axes, not rendered foliage.
    s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 800 440"><rect width="800" height="440" fill="#e8e6da"/>']
    for v,angle in enumerate((0,math.pi/2)):
        def xy(p):return (200+400*v+49*(p[0]*math.cos(angle)+p[2]*math.sin(angle)),385-49*p[1])
        for i in range(1,len(g['parent'])):
            x,y=xy(g['positions'][i]);a,b=xy(g['positions'][g['parent'][i]]);s.append(f'<path d="M{a:.2f} {b:.2f}L{x:.2f} {y:.2f}" stroke="#74513c" stroke-width="{max(.6,g["radius"][i]*64):.2f}" stroke-linecap="round"/>')
        for c in g['cards']:
            a=np.array(c['anchor']);b=a+np.array(c['direction'])*c['height'];x,y=xy(a);xx,yy=xy(b);s.append(f'<path d="M{x:.2f} {y:.2f}L{xx:.2f} {yy:.2f}" stroke="{["#47714b","#819650","#537d67","#a3a45b"][c["sprite"]]}" stroke-width="3" opacity=".65"/>')
        s.append(f'<text x="{200+400*v}" y="420" text-anchor="middle" font-family="sans-serif" font-size="15">{"Front" if v==0 else "Side"} schematic</text>')
    Path(path).write_text(''.join(s)+'</svg>')

def main():
    p=argparse.ArgumentParser();p.add_argument('--seed',type=int,default=817);p.add_argument('--output',type=Path,required=True);a=p.parse_args();g=generate(a.seed);validate(g);a.output.mkdir(parents=True,exist_ok=True);(a.output/'crown.json').write_text(json.dumps(g,sort_keys=True,indent=2)+'\n');preview(g,a.output/'crown-preview.svg');print(f"seed={a.seed} nodes={len(g['positions'])} cards={len(g['cards'])} remaining_targets={g['remaining_targets']}")
if __name__=='__main__':main()
