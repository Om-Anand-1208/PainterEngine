"""Original y-up bank/bed profile for the R4 candidate. Units: metres."""
import math
SURFACE=-.02
AX,AZ=8.,6.6

def clamp(t): return max(0., min(1.,t))
def smooth(t):
    t=clamp(t); return t*t*(3-2*t)
def radius(x,z):
    x,z=x/AX,z/AZ
    theta=math.atan2(z,x)
    return math.hypot(x,z)/(1+.045*math.sin(3*theta+.7)+.03*math.cos(5*theta-.4))
def hermite(t,y0,y1,m0,m1,span):
    t=clamp(t); return (2*t**3-3*t*t+1)*y0+(t**3-2*t*t+t)*span*m0+(-2*t**3+3*t*t)*y1+(t**3-t*t)*span*m1

def bank(r):
    if r<=.6: return SURFACE-2.8
    if r<.9: return hermite((r-.6)/.3,SURFACE-2.8,SURFACE-.45,0,4.5,.3)
    if r<=1.06: return SURFACE+4.5*(r-1)
    if r<1.18: return hermite((r-1.06)/.12,SURFACE+.27,SURFACE+.54,4.5,0,.12)
    return SURFACE+.54

def height(x,z):
    edge=max(abs(x),abs(z)); ridge=smooth((edge-11.5)/7.5)
    # Asymmetric ridges and distinct peaks beyond the walking route.
    peaks=4.0*math.exp(-((x+13)/4.2)**2-((z+17)/5.5)**2)+6.0*math.exp(-((x-10)/3.5)**2-((z+18)/5)**2)
    hills=7.2+1.8*math.sin(x*.32+z*.23)+1.5*math.cos(z*.41-x*.17)+peaks
    undulation=(.12*math.sin(x*.55)+.10*math.cos(z*.44))*smooth((edge-9)/5)
    return bank(radius(x,z))+ridge*hills+undulation

def mesh_height(x,z):
    """Exactly match the existing 76x76 terrain mesh and diagonal."""
    if not (-19<=x<=19 and -19<=z<=19): raise ValueError('outside mesh')
    i=min(75,math.floor((x+19)*2));j=min(75,math.floor((z+19)*2))
    x0,z0=-19+i*.5,-19+j*.5;u,v=(x-x0)*2,(z-z0)*2
    a,b,c,d=[height(xx,zz) for xx,zz in [(x0,z0),(x0,z0+.5),(x0+.5,z0),(x0+.5,z0+.5)]]
    return a+(c-a)*u+(b-a)*v if u+v<=1 else d+(b-d)*(1-u)+(c-d)*(1-v)
