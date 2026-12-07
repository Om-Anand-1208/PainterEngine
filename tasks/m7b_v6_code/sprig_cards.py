"""Geometry helper compatible with generate_m7a.Geometry (pos/norm/uv/idx lists).
Original 256px prototype sprites have twig base at image UV (.5,232/256).
Use separate full-image textures, one mesh/primitive per sprite material as needed.
"""
import math

def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,s):return tuple(x*s for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):
    length=math.sqrt(dot(a,a))
    if not math.isfinite(length) or length<1e-8:raise ValueError('invalid axis')
    return mul(a,1/length)

def append_card(g,anchor,direction,width,height,roll=0.,stem_uv=(.5,232/256)):
    """Place the texture's stem point exactly on a 3D twig anchor (not card edge)."""
    if len(anchor)!=3 or len(direction)!=3 or len(stem_uv)!=2 or not all(math.isfinite(x) for x in (*anchor,*direction,width,height,roll,*stem_uv)) or min(width,height)<=0 or not all(0<=v<=1 for v in stem_uv):raise ValueError('invalid card')
    axis=unit(direction);reference=(0,1,0) if abs(axis[1])<.95 else (1,0,0)
    a=unit(cross(reference,axis));b=cross(axis,a)
    side=add(mul(a,math.cos(roll)),mul(b,math.sin(roll)))
    normal=unit(cross(side,axis));uv=[(0,1),(1,1),(1,0),(0,0)]
    positions=[add(anchor,add(mul(side,(u-stem_uv[0])*width),mul(axis,(stem_uv[1]-v)*height))) for u,v in uv]
    i=len(g.pos);g.pos.extend(positions);g.norm.extend([normal]*4);g.uv.extend(uv);g.idx.extend([i,i+1,i+2,i,i+2,i+3]);return positions

if __name__=='__main__':
    from types import SimpleNamespace
    g=SimpleNamespace(pos=[],norm=[],uv=[],idx=[]);anchor=(3.,2.,1.)
    for direction in [(0,1,0),(0,-1,0),(1,.2,0),(0,0,-1)]:
        p=append_card(g,anchor,direction,.7,1.2,.63)
        u,v=.5,232/256
        restored=add(add(mul(p[0],(1-u)*v),mul(p[1],u*v)),add(mul(p[2],u*(1-v)),mul(p[3],(1-u)*(1-v))))
        assert max(abs(a-b) for a,b in zip(restored,anchor))<1e-10
        n=unit(cross(add(p[1],mul(p[0],-1)),add(p[2],mul(p[0],-1))))
        assert dot(n,g.norm[-1])>1-1e-10
    print('PASS: anchor UV reconstruction, vertical/downward/side axes and triangle winding')
