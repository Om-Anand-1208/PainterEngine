import json,subprocess,math
import numpy as np
from PIL import Image,ImageChops

scene=json.loads(subprocess.check_output(['build/debug/glb_probe','assets/demo/m4/arch_uv_test.glb','--json'],text=True))
matrices=[np.array(item['matrix']).reshape(4,4,order='F') for item in scene['items']]
inverses=[np.linalg.inv(m) for m in matrices]
corners=np.array([[x,y,z,1] for x in (-.5,.5) for y in (-.5,.5) for z in (-.5,.5)])
world=np.concatenate([(m@corners.T).T[:,:3] for m in matrices])
lo,hi=world.min(axis=0),world.max(axis=0)
center=(lo+hi)/2
radius=np.linalg.norm(hi-lo)/2
yaw=math.radians(-120); pitch=math.radians(-17.5)
f=np.array([math.cos(yaw)*math.cos(pitch),math.sin(pitch),math.sin(yaw)*math.cos(pitch)])
r=np.cross(f,[0,1,0]);r/=np.linalg.norm(r);u=np.cross(r,f)
origin=center-f*(radius/math.sin(math.radians(20)))
images=[Image.open('build/m2-qa/arch_uv_test-'+s+'.png').convert('RGB') for s in ('forward','reverse')]
d=np.array(ImageChops.difference(*images))
ys,xs=np.where(np.any(d != 0,axis=2))
ties=near=hits=0; examples=[]
for x,y in zip(xs,ys):
    ray=f+((x+.5)/960*2-1)*math.tan(math.radians(26))*1.6*r-((y+.5)/600*2-1)*math.tan(math.radians(26))*u
    entries=[]
    for idx,inv in enumerate(inverses):
        o=(inv@np.r_[origin,1])[:3]; direction=(inv@np.r_[ray,0])[:3]
        with np.errstate(divide='ignore',invalid='ignore'):
            a=(-.5-o)/direction; b=(.5-o)/direction
        tmin=np.max(np.minimum(a,b)); tmax=np.min(np.maximum(a,b))
        if tmax>=max(tmin,0): entries.append((tmin,idx))
    entries.sort()
    if len(entries)>=2:
        hits+=1
        delta=abs(entries[0][0]-entries[1][0])
        if delta<1e-5:
            ties+=1
            if len(examples)<4:
                points=[(inverses[k]@np.r_[origin+ray*t,1])[:3].round(4).tolist() for t,k in entries[:2]]
                examples.append((int(x),int(y),entries[:2],points,float(delta)))
        if delta<1e-3: near+=1
print('diff',len(xs),'multi_hits',hits,'ties_1e-5',ties,'ties_1e-3',near,'examples',examples)
