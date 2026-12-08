"""CPU controls for lighting palettes and percentage-closer filtering."""
import numpy as np
PALETTES={
    "existing":([.24,.32,.43],[.72,.60,.40]),
    "bright":([.38,.43,.52],[.60,.55,.43]),
    "cool":([.30,.42,.58],[.68,.55,.39]),
}
def linear_to_srgb(x):
    x=np.clip(x,0,1);return np.where(x<=.0031308,12.92*x,1.055*x**(1/2.4)-.055)
def srgb_to_linear(x):
    x=np.clip(x,0,1);return np.where(x<=.04045,x/12.92,((x+.055)/1.055)**2.4)
def lit(base,ndotl,visibility,palette):
    a,d=map(np.asarray,PALETTES[palette])
    if np.any(a+d>1):raise ValueError("invalid light")
    return linear_to_srgb(srgb_to_linear(np.asarray(base))*np.clip(a+d*np.clip(ndotl,0,1)*np.clip(visibility,0,1),0,1))
def pcf4(depth,uv,receiver):
    depth=np.asarray(depth);h,w=depth.shape;p=np.asarray(uv)*[w,h]-.5
    x,y=np.floor(p).astype(int);fx,fy=p-[x,y]
    def tap(x,y):return float(receiver<=depth[np.clip(y,0,h-1),np.clip(x,0,w-1)])
    return (1-fy)*((1-fx)*tap(x,y)+fx*tap(x+1,y))+fy*((1-fx)*tap(x,y+1)+fx*tap(x+1,y+1))
