"""Original R5 art kit, in the R5 world coordinate system.
Offline asset authoring only; no engine or phone execution.
"""
import argparse, math, json, random, sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tasks/r5_art_code"))
import numpy as np
from PIL import Image, ImageDraw
from mesh_v6 import Geometry, write_glb, unit
from lake_profile import mesh_height, radius
R=random.Random
def stone_texture(seed=21, cliff=False):
    # Long mineral bands, not isotropic camouflage. Tile through periodic coordinates.
    n=512; y,x=np.mgrid[0:n,0:n]/n; t=math.tau
    bend=.033*np.sin(t*(x*2+y))+.012*np.sin(t*(x*5-y*2))
    wave=np.sin(t*(y*(10 if cliff else 5)+bend*8))
    layer=np.floor((wave+1)*2.5)/5
    fissure=np.exp(-((np.sin(t*(y*9+bend*5)))**2)/.018)
    shade=.12*layer-.09*fissure+.025*np.sin(t*(x*7+y*3))
    base=np.array([154,139,108] if cliff else [206,171,116])
    rgb=np.clip(base[None,None,:]*(1+shade[:,:,None]),0,255).astype('uint8')
    return Image.fromarray(rgb)
def rgba(rgb):return Image.new('RGBA',(8,8),(*rgb,255))
def face(g,poly):
    poly=np.asarray(poly,float); normal=unit(np.cross(poly[1]-poly[0],poly[2]-poly[0]))
    k=len(g.pos);g.pos.extend(map(tuple,poly));g.norm.extend([tuple(normal)]*len(poly))
    g.uv.extend((float(i%2),float(i//2)) for i in range(len(poly)))
    for i in range(1,len(poly)-1):g.idx.extend([k,k+i,k+i+1])
def leaf(g,origin,angle,L,W,lift,arch,segments=6):
    """Curved folded leaf, tapering to a single tip. One double-sided material."""
    O=np.array(origin); d=np.array([math.cos(angle),0,math.sin(angle)]);s=np.array([-d[2],0,d[0]])
    def row(t):
        C=O+d*(L*t)+np.array([0,lift*t+arch*math.sin(math.pi*t),0])
        w=W*(.06+.94*math.sin(math.pi*t)**.8)
        return C-s*w+np.array([0,-.16*w,0]),C,C+s*w+np.array([0,-.16*w,0])
    for i in range(segments):
        a,b=row(i/segments),row((i+1)/segments)
        for j in (0,1):
            face(g,[a[j],b[j],b[j+1]]);face(g,[a[j],b[j+1],a[j+1]])
def cliff(g,x,z,base,rx,rz,h,seed):
    """Layered offset rock mass: rings use fixed angles and changing radii."""
    rng=R(seed); n=9
    angles=[math.tau*(i+.08*rng.uniform(-1,1))/n for i in range(n)]
    radial=[rng.uniform(.79,1.14) for _ in angles]
    rings=[]
    for j,(f,w) in enumerate([(0,1),(.22,.95),(.42,.87),(.65,.78),(.86,.62),(1,.42)]):
        rings.append([np.array([x+rx*w*r*math.cos(a)+f*.55,base+h*(f+.017*math.sin(i*2+j)),z+rz*w*r*math.sin(a)-f*.35]) for i,(a,r) in enumerate(zip(angles,radial))])
    for a,b in zip(rings,rings[1:]):
        for i in range(n):
            j=(i+1)%n
            # Ring angular winding is reversed for the outer wall; UV uses world-space strata.
            for tri in ([a[i],b[i],b[j]],[a[i],b[j],a[j]]):
                k=len(g.pos);face(g,tri)
                g.uv[k:]=[(float(p[0]*.38+p[2]*.17),float(p[1]*.34)) for p in tri]
    top=np.mean(rings[-1],axis=0);top[1]+=.06
    for i in range(n):face(g,[top,rings[-1][(i+1)%n],rings[-1][i]])
def build():
    rock,temple,detail,leaves,fern,petals,under= [Geometry() for _ in range(7)]
    boxes=[]; placements=[]
    def solid(g,x0,x1,y0,y1,z0,z1,bevel=.04,collision=False):
        g.box(x0,x1,y0,y1,z0,z1,bevel)
        if collision:boxes.append([[x0,y0,z0],[x1,y1,z1]])
    # Backdrop geology outside the existing 38 m walking boundary. Keep sky visible.
    for i,(x,z,rx,rz,h) in enumerate([(-15,-26,7,5.4,6),(-6,-27,7.8,5.1,9),(4,-28,8.7,5.5,7),(14,-27,7.2,5.6,10),(-26,-8,5.3,7,7),(26,-9,5.4,7,8)]):
        cliff(rock,x,z,0,rx,rz,h+5,330+i)
    # A partly collapsed sanctuary behind the existing central gate. No raised
    # walking floor, and a clear central opening. Collisions from the same boxes.
    for side in (-1,1):
        x=side*2.05; z=-13.35
        y=min(mesh_height(x+dx,z+dz) for dx in (-.52,.52) for dz in (-.48,.48))-.12
        solid(temple,x-.50,x+.50,y,y+.25,z-.49,z+.49,.09,True)
        for j in range(7):
            solid(temple,x-.32,x+.32,y+.25+j*.48,y+.25+(j+1)*.48,z-.34,z+.34,.055,True)
        solid(detail,x-.46,x+.46,y+3.61,y+3.83,z-.45,z+.45,.07,True)
        # Broken return walls; preserve a walkable central corridor.
        for j in range(4):
            for k in range(3 if side<0 else 2):
                zz=-14.0-k*.68;xx=x+(j%2)*side*.05
                solid(temple,xx-.32,xx+.32,y+j*.43,y+(j+1)*.43,zz-.34,zz+.34,.025,True)
        for j in range(3):
            yy=y+.75+j*.82
            # Raised diamond relief on pillar front, not coplanar.
            detail.prism([(x,yy+.20),(x+.16,yy),(x,yy-.20),(x-.16,yy)],2,z+.341,z+.40)
    # Rear ruined wall with open centre, staggered courses. Foundations can bury into terrain.
    for side in (-1,1):
        for j in range(5):
            for k in range(2):
                x=side*(1.2+k*.70+(j%2)*.08);z=-15.1
                y=mesh_height(x,z)-.15
                solid(temple,x-.35,x+.35,y+j*.42,y+(j+1)*.42,z-.26,z+.26,.025,True)
    # Layered lake-facing sanctuary wings grounded against the old central gate.
    # Each block contributing a traversable obstruction shares its collision box.
    for side in (-1,1):
        for col in range(4):
            xc=side*(1.77+col*.63); z=-10.85
            by=min(mesh_height(xc+dx,z+dz) for dx in (-.29,.29) for dz in (-.24,.24))-.08
            levels=(6,5,4,2)[col] if side<0 else (6,5,3,1)[col]
            for row in range(levels):
                solid(temple,xc-.30,xc+.30,by+row*.43,by+(row+1)*.43-.012,z-.25,z+.25,.025,True)
            if col<2:
                solid(detail,xc-.30,xc+.30,by+levels*.43,by+levels*.43+.13,z-.29,z+.29,.02,True)
                for row in (1,3):
                    yy=by+row*.43+.21
                    detail.prism([(xc,yy+.13),(xc+.12,yy),(xc,yy-.13),(xc-.12,yy)],2,z+.251,z+.30)
        # Narrow, irregular vine curves are material geometry, not fixed shading.
        x=side*2.0; z=-10.54; y=mesh_height(x,z)
        for j in range(5):
            xx=x+side*.06*math.sin(j*1.5); yy=y+.35+j*.34
            leaf(leaves,(xx,yy,z),side*.9+j*.34,.28,.065,.18,.035,4)
    # Taller connected gate piers and stepped cornices make the sanctuary
    # legible across the lake. All structural elements have matching boxes.
    for side in (-1,1):
        x=side*1.92; z=-10.85
        base=min(mesh_height(x+dx,z+dz) for dx in (-.25,.25) for dz in (-.25,.25))-.09
        for j in range(10):
            solid(temple,x-.22,x+.22,base+j*.48,base+(j+1)*.48-.008,z-.32,z+.32,.022,True)
        for j in range(3):
            width=.38-j*.055; yy=base+4.8+j*.13
            solid(detail,x-width,x+width,yy,yy+.13,z-.38,z+.38,.018,True)
        for j in range(4):
            yy=base+1+j*.87
            detail.prism([(x,yy+.18),(x+.14,yy),(x,yy-.18),(x-.14,yy)],2,z+.321,z+.38)
    # Full-width beam spans the piers and its jambs; a broken upper course
    # leaves a stepped silhouette. This does not add a traversable floor.
    for x0,x1 in [(-2.3,-.82),(-.81,.81),(.82,2.3)]:
        solid(temple,x0,x1,5.27,5.58,-11.16,-10.54,.028,True)
    for x0,x1 in [(-2.27,-1.52),(-1.5,-.74),(.78,1.5),(1.52,2.25)]:
        solid(detail,x0,x1,5.58,5.72,-11.22,-10.48,.015,True)
    # Three distinct foreground plant shapes; leave entry path centre clear.
    for i,(x,z) in enumerate([(-2.1,10.7),(2.3,10.5),(-4.8,9.5),(4.8,9.5),(-6,7.7),(6,7.7),(-8.6,3),(8.9,4),(-8,-5),(8,-5),(-2.8,-9.0),(2.8,-9.0),(-4.3,11.8),(4.3,12.1)]):
        if radius(x,z)<1.12:continue
        y=mesh_height(x,z);r=R(700+i)
        placements.append((x,z,'broadleaf' if i%2==0 else 'fern'))
        if i%2==0:
            for j in range(7):
                a=math.tau*j/7+r.uniform(-.13,.13);leaf(leaves,(x,y+.04,z),a,r.uniform(.45,.85),r.uniform(.095,.16),r.uniform(.24,.55),.14)
        else:
            for j in range(6):
                a=math.tau*j/6; d=np.array([math.cos(a),0,math.sin(a)])
                for k in range(1,6):
                    t=k/6;p=np.array([x,y+.18+.48*math.sin(t*math.pi/2),z])+d*t*.65
                    for side in (-1,1):
                        leaf(fern,p,a+side*.95,.27*(1-.60*t),.035,.035,.045,3)
        if i%3!=1:
            for j in range(3):
                xx=x+r.uniform(-.32,.32);zz=z+r.uniform(-.32,.32); yy=mesh_height(xx,zz)
                leaf(fern,(xx,yy,zz),r.random()*math.tau,.18,.045,.28,.05,4)
                for k in range(5):leaf(petals,(xx,yy+.28,zz),math.tau*k/5,.10,.044,.025,.035,3)
    # Submerged ruin fragments and curved aquatic plants; no opaque surface changes.
    for i,(x,z) in enumerate([(-2.8,-1.6),(2.3,-2.1),(-2.5,2.0),(2.7,2.1),(0,-3.3)]):
        y=mesh_height(x,z)
        solid(under,x-.32,x+.32,y-.08,y+.25,z-.26,z+.26,.09)
        for j in range(5):leaf(fern,(x+.42,y+.03,z),j*math.tau/5,.22,.045,.55,.12,5)
    meshes={'r5_cliffs':(rock,'cliff'),'r5_temple':(temple,'stone'),'r5_relief':(detail,'trim'),'r5_broadleaf':(leaves,'leaf'),'r5_fern_aquatic':(fern,'fern'),'r5_flowers':(petals,'flower'),'r5_submerged':(under,'stone')}
    mats={'cliff':(stone_texture(cliff=True),False),'stone':(stone_texture(),False),'trim':(Image.new('RGB',(4,4),(224,188,132)),False),'leaf':(rgba((105,170,56)),True),'fern':(rgba((57,139,65)),True),'flower':(rgba((185,93,186)),True)}
    return meshes,mats,boxes,placements
def main(out):
    out.mkdir(parents=True,exist_ok=True)
    meshes,mats,boxes,places=build()
    for name,(g,_) in meshes.items():
        a=np.array(g.pos);t=np.array(g.idx).reshape(-1,3);norm=np.array(g.norm)
        if not np.isfinite(a).all() or np.any(np.linalg.norm(np.cross(a[t[:,1]]-a[t[:,0]],a[t[:,2]]-a[t[:,0]]),axis=1)<1e-8) or not np.allclose(np.linalg.norm(norm,axis=1),1):raise ValueError(name)
    glb=write_glb(meshes,[(k,k,(0,0,0)) for k in meshes],mats)
    (out/'r5-art-addon.glb').write_bytes(glb)
    (out/'collision.json').write_text(json.dumps(boxes,indent=2))
    (out/'r5_art_obstacles.hpp').write_text('#pragma once\n#include "walk_ground.hpp"\nnamespace painter::explore {\ninline std::vector<Box> jungleR5ArtObstacles(){auto b=jungleR4Obstacles();\n'+''.join('b.push_back({{%s},{%s}});\n'%(','.join(f'{v:.7f}f' for v in a),','.join(f'{v:.7f}f' for v in d)) for a,d in boxes)+'return b;}\n}\n')
    stats={'draws':len(meshes),'triangles':{k:len(g.idx)//3 for k,(g,_) in meshes.items()},'collision_boxes':len(boxes),'plant_sites':places}
    (out/'stats.json').write_text(json.dumps(stats,indent=2));print(json.dumps(stats))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);main(p.parse_args().output)
