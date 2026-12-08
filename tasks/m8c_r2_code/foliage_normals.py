"""Original matched GLB normal-transfer control: same geometry and texture.
This is a technical experiment, not final botanical art.
No third-party assets or reference pixels used.
"""
import argparse, json, math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from mesh_v6 import Geometry, write_glb, unit

def volume_normal(point, centre, axes):
    p=np.asarray(point,float);c=np.asarray(centre,float);a=np.asarray(axes,float)
    if not (np.isfinite(p).all() and np.isfinite(c).all() and np.isfinite(a).all()) or np.any(a<=0):
        raise ValueError("invalid ellipsoid")
    g=(p-c)/(a*a)
    return unit(g) if np.linalg.norm(g)>1e-8 else np.array([0.,1.,0.])

def texture():
    # Supersampled original botanical silhouette. RGB in transparent texels
    # is green rather than black; no alpha premultiplication.
    im=Image.new("RGBA",(512,512),(77,128,43,0));d=ImageDraw.Draw(im)
    d.line([(256,485),(246,250),(262,35)],fill=(134,162,60,255),width=9)
    for i in range(5):
        y=385-i*70
        for s in (-1,1):
            tip=(256+s*(180-i*14),y-90)
            pts=[(256,y),(256+s*75,y-12),(256+s*146,y-51),tip,
                 (256+s*125,y-120),(256+s*50,y-75)]
            d.polygon(pts,fill=(68+i*15,126+i*13,39+i*3,255))
            d.line([(256,y),tip],fill=(171,202,77,255),width=5)
    d.polygon([(257,130),(209,82),(260,18),(302,73)],fill=(154,189,58,255))
    return im.resize((256,256),Image.Resampling.LANCZOS)

def build(seed=120, count=160):
    rng=np.random.default_rng(seed);cent=np.array([0.,1.05,0.]);axes=np.array([1.,.7,.85])
    base=Geometry();smooth=Geometry()
    for i in range(count):
        d=unit(rng.normal(size=3));p=cent+d*axes*rng.uniform(.58,1.)
        u=unit(np.cross(d,[0,1,0] if abs(d[1])<.95 else [1,0,0]))
        v=unit(np.cross(d,u))
        ang=rng.uniform(-.8,.8);u,v=u*math.cos(ang)+v*math.sin(ang),v*math.cos(ang)-u*math.sin(ang)
        size=rng.uniform(.22,.39)
        corners=[p-u*size-v*size,p+u*size-v*size,p+u*size+v*size,p-u*size+v*size]
        n=unit(np.cross(corners[1]-corners[0],corners[2]-corners[0]))
        start=len(base.pos)
        for g in (base,smooth):
            g.pos.extend(map(tuple,corners));g.uv.extend([(0,1),(1,1),(1,0),(0,0)])
            g.idx.extend([start,start+1,start+2,start,start+2,start+3])
        base.norm.extend([tuple(n)]*4)
        smooth.norm.extend(tuple(volume_normal(q,cent,axes)) for q in corners)
    return base,smooth

def export(out):
    out.mkdir(parents=True,exist_ok=True);a,b=build();im=texture();im.save(out/'original-sprig.png')
    for name,g in [('flat',a),('volume',b)]:
        data=write_glb({'foliage':(g,'sprig')},[('foliage','foliage',(0,0,0))],{'sprig':(im,True)})
        (out/f'foliage-{name}.glb').write_bytes(data)
    print(json.dumps(dict(cards=len(a.idx)//6,triangles=len(a.idx)//3,draws=1)))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);export(p.parse_args().output)
