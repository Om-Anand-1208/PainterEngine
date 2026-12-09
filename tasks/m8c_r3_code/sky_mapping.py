"""CPU direction-to-equirectangular UV reference; not a sky artwork generator."""
import numpy as np

def uv(direction):
 d=np.asarray(direction,dtype=np.float64)
 if d.shape[-1]!=3 or not np.isfinite(d).all():raise ValueError('invalid direction')
 length=np.linalg.norm(d,axis=-1,keepdims=True)
 if np.any(length<=1e-12):raise ValueError('zero direction')
 x,y,z=np.moveaxis(d/length,-1,0)
 return np.stack((np.mod(np.arctan2(z,x)/(2*np.pi)+.5,1),.5-np.arcsin(np.clip(y,-1,1))/np.pi),axis=-1)

def direction(u,v):
 a=(np.asarray(u)-.5)*2*np.pi;e=(.5-np.asarray(v))*np.pi
 return np.stack((np.cos(e)*np.cos(a),np.sin(e),np.cos(e)*np.sin(a)),axis=-1)
