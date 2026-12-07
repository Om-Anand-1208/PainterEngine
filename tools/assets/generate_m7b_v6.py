#!/usr/bin/env python3
"""Runnable v6 asset candidate, including a reconstructed v5 tree control.
Uses shared project growth/card modules and an independent static GLB exporter.
Does not modify existing engine assets. Run with --output NEW_DIRECTORY.
"""
import argparse,hashlib,json,math,random
from pathlib import Path
import numpy as np
from PIL import Image
from generate_m7b_growth import growth
from generate_m7b_refined import cards
append_card = cards.append_card
from m7b_v6_geometry import Geometry,chains,project,sweep,unit,write_glb,png
from generate_m7a import make_kit
import m7b_v6_materials as mat

def tree(seed,mode):
    graph=growth.generate(seed);growth.validate(graph);p=np.asarray(graph['positions']);paths,mapping=chains(graph);r=graph['radius'];dist=[0.]*len(p);g=Geometry();groups=[Geometry() for _ in range(4)]
    for i in range(1,len(p)):dist[i]=dist[graph['parent'][i]]+float(np.linalg.norm(p[i]-p[graph['parent'][i]]))
    # Retain V5 branch topology to isolate foliage improvements. Candidate increases ring resolution on thick paths only.
    collars=0
    for path in paths:
        sides=(10 if max(r[i] for i in path)>.15 else 6 if max(r[i] for i in path)>.08 else 4) if mode=='v6' else (6 if max(r[i] for i in path)>.08 else 4)
        points=p[path];radii=[r[i] for i in path];uv0=dist[path[0]]
        if mode=='v6' and path[0]!=0 and r[path[0]]>=.08:
            # An open, tapered branch collar penetrates the parent. This is not welded.
            axis=unit(points[1]-points[0]);step=min(.055,float(np.linalg.norm(points[1]-points[0]))*.2)
            points=[points[0]-axis*step,points[0],points[0]+axis*step,*points[1:]]
            radii=[radii[0]*.72,radii[0]*1.08,radii[0]*.94,*radii[1:]];uv0-=step;collars+=1
        sweep(g,points,radii,sides,uv0)
    for j in range(7):
        a=math.tau*j/7;end=np.array([math.cos(a)*.72,0,math.sin(a)*.72]);sweep(g,[(0,.37,0),tuple(end*.28+np.array([0,.24,0])),tuple(end*.64+np.array([0,.07,0])),tuple(end)],[.15,.115,.065,.022],6)
    rng=np.random.default_rng(seed+6106);errors=[]
    for c in graph['cards']:
        path=paths[mapping[c['edge']]];anchor=project(c['anchor'],path,p);errors.append(float(np.linalg.norm(anchor-c['anchor'])))
        direction=np.asarray(c['direction']);w=c['width']*1.2;h=c['height']*1.2;roll=c['roll']
        if mode=='v6':
            # More lateral/drop-oriented foliage near the crown perimeter. Avoid identical radial fans.
            radial=np.array([anchor[0],0,anchor[2]])
            if np.linalg.norm(radial)>.01:radial=unit(radial)
            direction=unit(.74*direction+.32*radial+np.array([0,-.18,0])+rng.normal(0,.12,3))
            w*=1.27;h*=1.10;roll+=float(rng.uniform(-.3,.3))
        append_card(groups[c['sprite']],tuple(anchor),tuple(direction),w,h,roll)
    if max(errors)>.041:raise RuntimeError('anchor reprojection exceeded bound')
    out={'trunk':(g,'bark'),**{f'leaf{i}':(x,f'sprig{i}') for i,x in enumerate(groups)}}
    return out,{'nodes':len(p),'chains':len(paths),'cards':len(graph['cards']),'triangles':sum(len(x.idx)//3 for x,_ in out.values()),'max_anchor_error':max(errors),'major_collars':collars}

def quad(g,x,y,z,w,h,plane='ground'):
    i=len(g.pos)
    if plane=='ground':g.pos.extend([(x-w,y,z-h),(x-w,y,z+h),(x+w,y,z+h),(x+w,y,z-h)]);n=(0,1,0)
    else:g.pos.extend([(x-w,y-h,z),(x+w,y-h,z),(x+w,y+h,z),(x-w,y+h,z)]);n=(0,0,1)
    g.norm.extend([n]*4);g.uv.extend([(0,1),(0,0),(1,0),(1,1)] if plane=='ground' else [(0,1),(1,1),(1,0),(0,0)]);g.idx.extend([i,i+1,i+2,i,i+2,i+3])

def vine(seed):
    rng=random.Random(seed);g=Geometry();groups=[Geometry() for _ in range(4)]
    # Bounded connected climbing network, attached to wall front (z=.315+).
    for k in range(5):
        root=-1.5+k*.75;points=[(root+.23*math.sin(i*.61+k)+.08*math.sin(i*1.6),.05+i*.19,.334+.012*k) for i in range(12)]
        sweep(g,points,[.022-.012*i/11 for i in range(12)],5)
        for j in range(2,12):
            a=np.array(points[j]);sign=(-1)**(j+k);b=a+np.array([sign*rng.uniform(.18,.43),rng.uniform(.07,.22),.035]);c=b+np.array([sign*rng.uniform(.11,.24),rng.uniform(-.08,.11),.015]);sweep(g,[a,b,c],[.010,.007,.003],4)
            for t in (.15,.65,1.):
                anchor=b+(c-b)*t;direction=unit([sign*rng.uniform(.35,.8),rng.uniform(-.30,.72),.08]);append_card(groups[rng.randrange(4)],tuple(anchor),tuple(direction),.31,.41,math.pi/2+rng.uniform(-.20,.20))
    return {'vine_stem':(g,'bark'),**{f'vine{i}':(x,f'sprig{i}') for i,x in enumerate(groups)}}

def scene(seed,hero):
    meshes={**hero};kit=make_kit(714);nodes=[]
    for k in ('wall','arch','pillar','floor_tile','rubble'):meshes[k]=(kit[k],'stone')
    # Irregular floor UV variants and slightly broken path, not a uniform tile grid.
    import copy
    for i in range(4):
        g=copy.deepcopy(kit['floor_tile']);g.uv=[(u+.17*i,v+.31*i) for u,v in g.uv];meshes[f'floor{i}']=(g,'stone')
    for x in range(5):
        for z in range(5):
            key=f'floor{(x+3*z)%4}';nodes.append((f'floor{x}-{z}',key,((x-2)*1.92,0,(z-2)*1.92)))
    wall_variant=copy.deepcopy(kit['wall']);wall_variant.uv=[(u+.37,v+.21) for u,v in wall_variant.uv];meshes['wall-var']=(wall_variant,'stone')
    nodes += [('arch','arch',(0,0,-4.45)),('wallL','wall',(-3.85,0,-4.45)),('wallR','wall-var',(3.85,0,-4.45)),('pillarL','pillar',(-2.75,0,-1.9)),('pillarR','pillar',(2.75,0,-1.9))]
    path=Geometry();r=random.Random(seed)
    for i in range(9):
        z=3.6-i*.88;x=.14*math.sin(i*1.4);path.box(x-.55,x+.55,.026,.075,z-.34,z+.34,.12)
    meshes['path']=(path,'stone');nodes.append(('path','path',(0,0,0)))
    for k in hero:nodes.append((k,k,(-2.55,0,-.5)))
    other,stats=tree(seed+4,'v6')
    for k,(g,m) in other.items():
        g.pos=[tuple(.70*a for a in p) for p in g.pos];key='second-'+k;meshes[key]=(g,m);nodes.append((key,key,(3.0,0,-2.3)))
    for k,v in vine(seed).items():
        meshes[k]=v;nodes.extend([(k+'-left',k,(-3.85,0,-4.45)),(k+'-right',k,(3.85,0,-4.45))])
    moss=Geometry()
    # cluster around roots and wall bases; slight height staggering avoids coplanar ties.
    for cx,cz,sx,sz in [(-2.55,-.5,.72,.68),(3,-2.3,.65,.63),(-3.6,-3.98,1.3,.23),(3.55,-3.98,1.3,.23),(-2.75,-1.9,.38,.4),(2.75,-1.9,.38,.4)]:
        for i in range(10):
            x=cx+r.uniform(-sx,sx);z=cz+r.uniform(-sz,sz);quad(moss,x,.004+len(moss.idx)*.00002,z,r.uniform(.12,.31),r.uniform(.10,.25))
    meshes['moss']=(moss,'moss');nodes.append(('moss','moss',(0,0,0)))
    # Shallow wall moss faces sit just in front of masonry and avoid coplanar overlaps.
    wallmoss=Geometry()
    for side in (-1,1):
        for i in range(8):
            x=side*r.uniform(2.15,5.65);y=r.uniform(.14,1.45);quad(wallmoss,x,y,-4.45+.321+i*.0004,r.uniform(.12,.24),r.uniform(.10,.20),'wall')
    meshes['wall-moss']=(wallmoss,'moss');nodes.append(('wall-moss','wall-moss',(0,0,0)))
    for i,(x,z) in enumerate([(-1.8,-3.3),(2.1,-3.1),(-3,2.1),(3.9,.8)]):nodes.append((f'rubble{i}','rubble',(x,0,z)))
    # Remove unused geometry to avoid needless registry entries.
    used={m for _,m,_ in nodes};return {k:v for k,v in meshes.items() if k in used},nodes

def save(out,name,data):
    p=out/name
    if p.exists() and p.read_bytes()!=data:raise FileExistsError(p)
    p.write_bytes(data);return hashlib.sha256(data).hexdigest()

def generate(out,seed):
    out.mkdir(parents=True,exist_ok=True);manifest={};metrics={}
    for mode in ('v5-control','v6'):
        tree_mesh,stats=tree(seed,'v6' if mode=='v6' else 'v5');metrics[mode]=stats
        sprites=[(mat.sprite(seed,i) if mode=='v6' else mat.v5_sprite(seed,i),True) for i in range(4)]
        materials={'bark':(mat.bark(seed),False),**{f'sprig{i}':v for i,v in enumerate(sprites)}}
        # same bark, graph and camera in the control; this is not a byte-identical v5 GLB.
        for i,(im,_) in enumerate(sprites):manifest[f'{mode}-sprig{i}.png']=save(out,f'{mode}-sprig{i}.png',png(im))
        manifest[f'{mode}-tree.glb']=save(out,f'{mode}-tree.glb',write_glb(tree_mesh,[(k,k,(0,0,0)) for k in tree_mesh],materials))
        if mode=='v6':
            for count in (8,32):
                group=[]
                for index in range(count):
                    where=((index%8-3.5)*4.5,0,(index//8-1.5)*4.5)
                    group.extend((f'{name}-{index}',name,where) for name in tree_mesh)
                filename=f'stress-{count}.glb';manifest[filename]=save(out,filename,write_glb(tree_mesh,group,materials))
            stone=mat.stone(seed);wall={'wall':(make_kit(714)['wall'],'stone')}
            manifest['stone-wall.glb']=save(out,'stone-wall.glb',write_glb(wall,[('wall','wall',(0,0,0))],{'stone':(stone,False)}))
            materials.update(stone=(stone,False),moss=(mat.moss(seed),True));meshes,nodes=scene(seed,tree_mesh)
            manifest['v6-courtyard.glb']=save(out,'v6-courtyard.glb',write_glb(meshes,nodes,materials))
            for k in ('bark','stone','moss'):manifest[k+'.png']=save(out,k+'.png',png(materials[k][0]))
            metrics['courtyard']={'draw_items':len(nodes),'unique_meshes':len(meshes),'triangles_per_pass':sum(len(meshes[k][0].idx)//3 for _,k,_ in nodes)}
    manifest['metrics.json']=save(out,'metrics.json',(json.dumps(metrics,indent=2,sort_keys=True)+'\n').encode());save(out,'manifest.json',(json.dumps(manifest,indent=2,sort_keys=True)+'\n').encode());print(json.dumps(metrics,indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',required=True,type=Path);p.add_argument('--seed',type=int,default=817);a=p.parse_args();generate(a.output,a.seed)
