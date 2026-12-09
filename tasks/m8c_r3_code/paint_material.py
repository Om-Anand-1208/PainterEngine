"""Offline periodic painterly abstraction, not a runtime shader or exact paper reproduction.
Input must be authorized opaque sRGB base colour, never reference frames or lit screenshots.
Requires NumPy and Pillow (already installed for PainterEngine art tools).
"""
import argparse, hashlib, json
from pathlib import Path
import numpy as np
from PIL import Image, ImageCms
import io

PALETTES={
 'sandstone': [[110,85,64],[157,119,82],[194,151,107],[224,184,132],[246,216,165]],
 'wood': [[70,52,49],[113,76,57],[154,106,70],[190,143,91],[220,181,121]],
 'rock': [[77,83,85],[113,119,116],[151,153,142],[186,184,164],[221,216,193]],
}

def load(path):
 with Image.open(path) as im:
  if im.width*im.height>4_194_304: raise ValueError('source > 4M pixels; pre-resize explicitly')
  if 'A' in im.getbands() and im.getchannel('A').getextrema()!=(255,255): raise ValueError('alpha foliage requires separate coverage pipeline')
  if 'transparency' in im.info: raise ValueError('transparency not supported')
  if im.info.get('icc_profile'):
   im=ImageCms.profileToProfile(im.convert('RGB'),ImageCms.ImageCmsProfile(io.BytesIO(im.info['icc_profile'])),ImageCms.createProfile('sRGB'),outputMode='RGB')
  elif any(k in im.info for k in ('gamma','chromaticity')) and 'srgb' not in im.info: raise ValueError('normalize tagged input to sRGB before conversion')
  return np.asarray(im.convert('RGB'),dtype=np.float32)/255

def linear(x):return np.where(x<=.04045,x/12.92,((x+.055)/1.055)**2.4)
def srgb(x):
 x=np.clip(x,0,1);return np.where(x<=.0031308,12.92*x,1.055*x**(1/2.4)-.055)
def lum(x):return x @ np.array([.2126,.7152,.0722],np.float32)

def window_mean(a,ry,rx):
 # Periodic box; float64 sum avoids catastrophic cancellation at flat edges.
 b=np.pad(a,((ry,ry),(rx,rx))+((0,0),)*(a.ndim-2),mode='wrap')
 s=np.pad(b,((1,0),(1,0))+((0,0),)*(a.ndim-2)).cumsum(0,dtype=np.float64).cumsum(1,dtype=np.float64)
 h,w=2*ry+1,2*rx+1
 return ((s[h:,w:]-s[:-h,w:]-s[h:,:-w]+s[:-h,:-w])/(h*w)).astype(np.float32)

def shifted(a,y,x):return np.roll(a,(-y,-x),axis=(0,1))

def quadrant(a,ry,rx):
 # Four rectangular regions meeting at the center; choose lowest variance.
 # Radius multiples of two permit exact inclusive quadrant boxes.
 if ry<2 or rx<2 or ry%2 or rx%2:raise ValueError('positive even radii >=2 required')
 v=lum(a);m=window_mean(a,ry//2,rx//2);l=window_mean(v,ry//2,rx//2);l2=window_mean(v*v,ry//2,rx//2)
 var=np.maximum(l2-l*l,0);best=np.full(v.shape,np.inf,np.float32);out=np.empty_like(a)
 for y in (-ry//2,ry//2):
  for x in (-rx//2,rx//2):
   vv=shifted(var,y,x);sel=vv<best-1e-8;out[sel]=shifted(m,y,x)[sel];best[sel]=vv[sel]
 return out

def soft_quadrant(a,ry,rx):
 # Smooth variance weights suppress abrupt selection artifacts, still preferring homogeneous regions.
 v=lum(a);m=window_mean(a,ry//2,rx//2);l=window_mean(v,ry//2,rx//2);l2=window_mean(v*v,ry//2,rx//2)
 var=np.maximum(l2-l*l,0);out=np.zeros_like(a);weights=np.zeros(v.shape,np.float32)
 for y in (-ry//2,ry//2):
  for x in (-rx//2,rx//2):
   w=1/(1+shifted(var,y,x)/.00035)**2
   out+=shifted(m,y,x)*w[...,None];weights+=w
 return out/weights[...,None]

def map_palette(v,kind,lo,hi):
 # Narrow smooth transitions rather than a binary cel threshold.
 t=np.clip((v-lo)/max(hi-lo,1e-6),0,1)*4
 i=np.minimum(t.astype(np.int32),3);f=t-i
 f=.32*f+.68*(f*f*(3-2*f))
 p=linear(np.asarray(PALETTES[kind],np.float32)/255)
 return p[i]*(1-f[...,None])+p[i+1]*f[...,None]

def process(rgb,kind='sandstone',strength=1.,scale=1.):
 if kind not in PALETTES or not 0<=strength<=1 or not .25<=scale<=4:raise ValueError('invalid settings')
 if rgb.ndim!=3 or rgb.shape[2]!=3 or min(rgb.shape[:2])<16 or not np.isfinite(rgb).all() or rgb.min()<0 or rgb.max()>1:raise ValueError('expected finite RGB [0,1], >=16px')
 a=linear(rgb);v=lum(a)
 # Longer grain-aligned neighbourhood for bark; sandstone broad horizontal patches.
 r=max(2,2*round(min(rgb.shape[:2])*scale/256))
 ry,rx=(min(32,4*r),r) if kind=='wood' else (r,min(32,2*r)) if kind=='sandstone' else (r,r)
 coarse=soft_quadrant(a,ry,rx);fine=soft_quadrant(a,2,2)
 base=.72*coarse+.28*fine
 # Keep medium scale structural details; suppress the single-pixel texture noise.
 bv=lum(base);fv=lum(fine);delta=fv-window_mean(fv,4,4)
 detail=np.clip(delta,-.055,.055)*.27
 abstract=np.clip(bv+detail,0,1)
 lo,hi=np.percentile(v,[4,96]);lo=float(lo);hi=float(hi)
 if hi-lo<.16:
  mid=(lo+hi)/2;lo=mid-.08;hi=mid+.08
 ramp=map_palette(v,kind,lo,hi)
 painted=map_palette(abstract,kind,lo,hi)
 # Small amount of source colour keeps mineral/wood variation, but does not re-add raw grain.
 painted=.90*painted+.10*base
 return srgb(ramp),srgb((1-strength)*a+strength*painted)

def save(a,p):Image.fromarray(np.round(np.clip(a,0,1)*255).astype(np.uint8),'RGB').save(p,compress_level=6)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def metrics(a):
 y=lum(linear(a));d=y-window_mean(y,1,1)
 return {'high_frequency_rms':float(np.sqrt(np.mean(d*d))), 'mean_luminance':float(y.mean())}

def run(src,out,kind,scale,strength):
 out.mkdir(parents=True,exist_ok=True);a=load(src);r,b=process(a,kind,strength,scale)
 for name,img in [('source',a),('ramp',r),('abstract',b)]:save(img,out/(name+'.png'))
 doc={'source_name':src.name,'source_sha256':sha(src),'kind':kind,'scale':scale,'strength':strength,'metrics':{n:metrics(x) for n,x in [('source',a),('ramp',r),('abstract',b)]},'output_hashes':{p.name:sha(p) for p in sorted(out.glob('*.png'))}}
 (out/'manifest.json').write_text(json.dumps(doc,indent=2)+'\n');return doc
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--kind',choices=PALETTES,default='sandstone');p.add_argument('--scale',type=float,default=1);p.add_argument('--strength',type=float,default=1);a=p.parse_args();print(json.dumps(run(a.source,a.output,a.kind,a.scale,a.strength),indent=2))
