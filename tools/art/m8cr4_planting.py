"""Deterministic authored-cluster placement study; emits metadata, not GLB.
Use the same positions to build geometry and collision. Do not auto-place on ruins.
"""
import random, math, json, argparse
from pathlib import Path
from lake_profile import radius, mesh_height
CLUSTERS=[(-12,-8),(-5,-12),(5,-12),(12,-8),(-13,4),(13,4),(-10,12),(11,12)]
RUINS=[(-11,-6),(10,-8.5),(12,8),(0,-10.5)]
def layout(seed=8401):
    rng=random.Random(seed); trees=[]; shrubs=[]
    def point(group,spread):
        x,z=group; a=rng.random()*math.tau;d=spread*math.sqrt(rng.random());return x+d*math.cos(a),z+d*math.sin(a)
    def valid(x,z):
        return max(abs(x),abs(z))<16.8 and radius(x,z)>1.27 and not (abs(x)<2.3 and z>6) and all(math.hypot(x-a,z-b)>2.25 for a,b in RUINS)
    for i in range(2000):
        if len(trees)==27:break
        x,z=point(CLUSTERS[i%len(CLUSTERS)],3.2)
        if not valid(x,z) or any(math.hypot(x-q['x'],z-q['z'])<1.65 for q in trees):continue
        scale=rng.uniform(.72,1.38)
        trees.append(dict(x=x,y=mesh_height(x,z),z=z,yaw=rng.uniform(-math.pi,math.pi),scale=scale,collision_radius=.55*scale,kind='tree'))
    if len(trees)!=27:raise RuntimeError('insufficient tree locations')
    for i in range(4000):
        if len(shrubs)==48:break
        q=trees[i%len(trees)];x,z=point((q['x'],q['z']),2.5)
        if not valid(x,z) or any(math.hypot(x-p['x'],z-p['z'])<p['collision_radius']+.25 for p in trees):continue
        if any(math.hypot(x-p['x'],z-p['z'])<.65 for p in shrubs):continue
        shrubs.append(dict(x=x,y=mesh_height(x,z),z=z,yaw=rng.uniform(-math.pi,math.pi),scale=rng.uniform(.5,1.15),kind=['fern','broadleaf','flowers'][len(shrubs)%3]))
    if len(shrubs)!=48:raise RuntimeError('insufficient plant locations')
    return {'seed':seed,'trees':trees,'understory':shrubs,'note':'candidate layout; prototype kinds need approved assets; preserve actual collision bounds'}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.write_text(json.dumps(layout(),indent=2)+'\n')
