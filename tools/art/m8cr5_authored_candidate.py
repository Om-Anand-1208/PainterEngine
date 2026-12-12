#!/usr/bin/env python3
"""Replace R5 art foliage geometry/materials in a separate asset study.

The R5 art source is regenerated with continuous-UV foliage and CC0 rocks.
The broadleaf texture uses prior AI-generated, Krita-processed project art;
fern and flower textures are procedural studies. No private pixels are used.
"""
import json
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tasks/r5_pipeline_code'))
import r5_leaf_surface as leaf_surface
import numpy as np
from mesh_v6 import Geometry, sweep
sys.path.insert(0, str(ROOT / 'tasks/m8c_r5_code'))
from bake_terrain import read_glb
import m8cr5_art_refine as reference
from mesh_v6 import write_glb

reference.leaf = leaf_surface.leaf
meshes, mats, boxes, placements = reference.build()
def plant_wood_texture():
    """Original painted-streak study for the visible stems and exposed roots."""
    from PIL import ImageDraw
    bark = Image.new('RGB', (128, 256), (91, 75, 45))
    draw = ImageDraw.Draw(bark)
    for i in range(74):
        rng = reference.R(1200 + i)
        x = rng.randrange(128)
        y = rng.randrange(256)
        length = rng.randrange(18, 95)
        shade = rng.choice(((58, 60, 34), (118, 95, 53), (146, 115, 66)))
        draw.line((x, y, x + rng.randrange(-4, 5), min(255, y + length)), fill=shade, width=rng.randrange(1, 4))
    return bark

# The original leaves/flowers were unsupported surfaces. Rebuild the visible
# plant geometry so every frond, broadleaf and bloom grows from a swept stalk.
leaf_mesh, fern_mesh, flower_mesh, stems, green_stems, tufts = (Geometry() for _ in range(6))
sites = [(-2.1,10.7),(2.3,10.5),(-4.8,9.5),(4.8,9.5),(-6,7.7),(6,7.7),(-8.6,3),(8.9,4),(-8,-5),(8,-5),(-2.8,-9.0),(2.8,-9.0),(-4.3,11.8),(4.3,12.1)]
for i,(x,z) in enumerate(sites):
    if reference.radius(x,z) < 1.12: continue
    y=reference.mesh_height(x,z); rng=reference.R(700+i)
    if i%2==0:
        sweep(stems, [(x,y-.035,z),(x,y+.14,z),(x,y+.35,z)], [.068,.053,.027], 6)
        # Low leaves and short radial roots hide the abrupt stump/ground seam.
        # They also give the painted canopy a visible path back to the terrain.
        for j in range(5):
            a=reference.math.tau*(j+.23)/5
            d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
            sweep(stems,[(x,y+.035,z),(x+d[0]*.13,reference.mesh_height(x+d[0]*.13,z+d[2]*.13)-.012,z+d[2]*.13)],[.022,.009],5)
            reference.leaf(leaf_mesh,(x,y+.075,z),a,.30,.105,.08,.045,3)
        for j in range(7):
            a=reference.math.tau*j/7+rng.uniform(-.13,.13)
            d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
            L=rng.uniform(.52,.78); W=rng.uniform(.24,.34); lift=rng.uniform(.20,.48)
            shoulder=reference.np.array([x,y+.25,z])+d*.24
            middle=reference.np.array([x,y+.19,z])+d*.12
            sweep(stems, [(x,y+.14,z),tuple(middle),tuple(shoulder)], [.038,.026,.014], 5)
            # The painted alpha begins around 25% along this UV-mapped leaf.
            # A narrow green petiole must overlap that visible region, or the
            # top view shows a gap even when mesh positions technically meet.
            def axis(t):return tuple(shoulder+d*(L*t)+reference.np.array([0,lift*t+.14*reference.math.sin(reference.math.pi*t),0]))
            sweep(green_stems,[tuple(shoulder),axis(.20),axis(.42)],[.015,.010,.005],5)
            reference.leaf(leaf_mesh,shoulder,a,L,W,lift,.14)
    else:
        for j in range(6):
            a=reference.math.tau*j/6; d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
            points=[(x,y-.025,z)]
            for k in (2,4,6):
                t=k/6; points.append((x+d[0]*t*.65,y+.18+.48*reference.math.sin(t*reference.math.pi/2),z+d[2]*t*.65))
            sweep(green_stems,points,[.031,.026,.018,.008],5)
            for k in range(1,6):
                t=k/6
                p=reference.np.array([reference.np.interp(t,(0,1/3,2/3,1),[point[c] for point in points]) for c in range(3)])
                for side in (-1,1):
                    reference.leaf(fern_mesh,p,a+side*.95,.41*(1-.42*t),.105,.045,.045,3)
    if i%3!=1:
        for j in range(3):
            xx=x+rng.uniform(-.32,.32);zz=z+rng.uniform(-.32,.32);yy=reference.mesh_height(xx,zz)
            sweep(green_stems,[(x,y+.10,z),(xx+.025,yy+.17,zz),(xx,yy+.28,zz)],[.018,.012,.006],5)
            # Two small leaves sprout from the flower's own stem, so the
            # blossom is a plant rather than a pink disc on an isolated wire.
            for side in (-1,1):
                a=rng.uniform(-.18,.18)+(0 if side>0 else reference.math.pi)
                reference.leaf(fern_mesh,(xx,yy+.105,zz),a,.21,.072,.085,.035,3)
            for k in range(5):reference.leaf(flower_mesh,(xx,yy+.28,zz),reference.math.tau*k/5,.10,.044,.025,.035,3)
# Replace the 48 historical R4 plant instances in this candidate. Their leaf
# cards and thin stems are both present in the source GLB, but their visual
# relationship is weak. Preserve that original scene and its node records;
# the final R5-only GLB deactivates those 96 root nodes after composition.
base_doc,_ = read_glb(ROOT / 'assets/demo/m8c-r5/jungle-lake-r5.glb')
old_plants=sorted((n for n in base_doc['nodes'] if n.get('name','').startswith('jungle-plant-') and n.get('name','').endswith('-anime_curved_leaves')),
                  key=lambda n:int(n['name'].split('-')[2]))
if len(old_plants)!=48:raise ValueError('unexpected historical plant count')
for i,node in enumerate(old_plants):
    x,_,z=node['translation']; y=reference.mesh_height(x,z)
    scale=node['scale'][0];rng=reference.R(17000+i)
    if not .5<scale<1.5:raise ValueError('unexpected old plant scale')
    for j in range(4):
        a=reference.math.tau*(j+.13)/4
        d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
        rx=x+d[0]*.15*scale;rz=z+d[2]*.15*scale
        root=(rx,reference.mesh_height(rx,rz)-.012,rz)
        sweep(green_stems if i%4==0 else stems,[(x,y+.055*scale,z),root],[.020*scale,.008*scale],5)
    if i%4==0:
        # The fern rachises visibly start below the local ground, arc outward,
        # and carry paired wide leaflets instead of unsupported leaf cards.
        for j in range(5):
            a=reference.math.tau*(j+.12)/5+rng.uniform(-.08,.08)
            d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
            length=.48*scale
            points=[(x,y-.045,z),(x+d[0]*length*.25,y+.22*scale,z+d[2]*length*.25),
                    (x+d[0]*length*.72,y+.45*scale,z+d[2]*length*.72),
                    (x+d[0]*length,y+.48*scale,z+d[2]*length)]
            sweep(green_stems,points,[.034,.027,.017,.007],5)
            for t in (.27,.46,.65,.83):
                p=reference.np.array([reference.np.interp(t,(0,.25,.72,1),[point[c] for point in points]) for c in range(3)])
                for side in (-1,1):reference.leaf(fern_mesh,p,a+side*1.04,.25*scale*(1-.32*t),.092*scale,.055*scale,.04*scale,3)
    else:
        top=.54*scale
        sweep(stems,[(x,y-.055,z),(x,y+.22*scale,z),(x+rng.uniform(-.04,.04),y+top,z)],
              [.063*scale,.047*scale,.025*scale],6)
        for j in range(7):
            a=reference.math.tau*j/7+rng.uniform(-.19,.19)
            d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
            attach=y+(.20+.035*j)*scale
            mid=(x+d[0]*.12*scale,attach+.032*scale,z+d[2]*.12*scale)
            shoulder=(x+d[0]*.25*scale,attach+.07*scale,z+d[2]*.25*scale)
            sweep(stems,[(x,attach,z),mid,shoulder],[.031*scale,.023*scale,.011*scale],5)
            L=rng.uniform(.42,.57)*scale; W=rng.uniform(.17,.24)*scale
            lift=rng.uniform(.12,.24)*scale; arch=.095*scale
            d=reference.np.asarray(d)
            def axis(t):return (shoulder[0]+d[0]*L*t,shoulder[1]+lift*t+arch*reference.math.sin(reference.math.pi*t),shoulder[2]+d[2]*L*t)
            sweep(green_stems,[shoulder,axis(.20),axis(.42)],[.013*scale,.009*scale,.004*scale],5)
            reference.leaf(leaf_mesh,shoulder,a,L,W,lift,arch,4)
        for j in range(3):
            a=reference.math.tau*j/3
            reference.leaf(leaf_mesh,(x,y+.045,z),a,.23*scale,.09*scale,.075*scale,.035*scale,3)
# Keep the submerged plants separate from the land fern material. Their base
# and tips meet the same locations as the historical study's aquatic leaves.
aquatic = Geometry()
for x,z in [(-2.8,-1.6),(2.3,-2.1),(-2.5,2.0),(2.7,2.1),(0,-3.3)]:
    y=reference.mesh_height(x,z)
    for j in range(5):
        a=j*reference.math.tau/5;d=reference.np.array([reference.math.cos(a),0,reference.math.sin(a)])
        p=(x+.42,y+.03,z)
        sweep(green_stems,[p,(x+.42+d[0]*.09,y+.30,z+d[2]*.09),(x+.42+d[0]*.2,y+.53,z+d[2]*.2)],[.018,.012,.006],5)
        reference.leaf(aquatic,p,a,.22,.045,.55,.12,5)
meshes['r5_broadleaf']=(leaf_mesh,'leaf')
meshes['r5_fern_aquatic']=(fern_mesh,'fern')
meshes['r5_flowers']=(flower_mesh,'flower')
meshes['r5_aquatic-leaves']=(aquatic,'fern')
meshes['r5_visible-stems']=(stems,'wood')
meshes['r5_green-rachis']=(green_stems,'green-stem')
mats['wood']=(plant_wood_texture(),False)
mats['green-stem']=(Image.new('RGB',(16,16),(71,112,52)),False)
# Short, sparse blades give the foreground grass a readable silhouette. They
# are gathered into one draw, rooted in the same terrain used for walking.
for row in range(19):
    for col in range(29):
        rng=reference.R(9000+row*29+col)
        x=-9.4+col*.68+rng.uniform(-.19,.19)
        z=-10.8+row*1.27+rng.uniform(-.23,.23)
        if reference.radius(x,z)<1.51 or (abs(x)<.65 and z>8): continue
        y=reference.mesh_height(x,z)
        for k in range(3):
            a=rng.uniform(0,reference.math.tau)
            reference.leaf(tufts,(x,y-.008,z),a,rng.uniform(.17,.29),rng.uniform(.014,.026),rng.uniform(.10,.21),.025,3)
meshes['r5_ground-blades']=(tufts,'fern')
for material, kind in (('leaf', 'broadleaf'), ('fern', 'fern'), ('flower', 'flower')):
    mats[material] = (leaf_surface.painted_texture(kind), True)
# Previously generated project artwork, processed in Krita (see R3 provenance).
# The alpha mask is kept so the painted silhouette remains visible.
image = Image.open(ROOT / 'assets/art-source/m8c-r3/anime-leaf-krita.png').convert('RGBA').resize((512,512), Image.Resampling.LANCZOS)
mats['leaf'] = (Image.frombytes('RGBA', image.size, image.tobytes()), True)
# Replace the prior procedural backdrop cliffs with three artist-authored rocks.
# Uniform scaling keeps the artists' UV layouts intact. Two small shoreline
# examples have collision boxes generated from the same transformed vertices.
meshes.pop('r5_cliffs')
rocks = json.loads((ROOT / 'assets/art-source/m8c-r5/cc0-rocks.json').read_text())
placements_by_rock = {
    1: [(-13.0, -23.0, 5.0, 5.2, False), (-3.2, 10.1, .65, 0.0, True)],
    2: [(0.0, -24.0, 4.8, 5.4, False), (3.3, 10.0, .58, 0.0, True)],
    3: [(13.0, -23.0, 5.3, 5.4, False)]}
rock_boxes = []
for i, rock in enumerate(rocks, 1):
    g = Geometry()
    source = np.asarray([c['p'] for c in rock['corners']], dtype=float)
    for x, z, scale, ground, collidable in placements_by_rock[i]:
        transformed = source * scale
        if collidable:
            x0, x1 = x + transformed[:, 0].min(), x + transformed[:, 0].max()
            z0, z1 = z + transformed[:, 2].min(), z + transformed[:, 2].max()
            ground = min(reference.mesh_height(xx, zz) for xx in (x0, x1) for zz in (z0, z1))
        transformed[:, 0] += x
        transformed[:, 2] += z
        transformed[:, 1] += ground - transformed[:, 1].min() - .08
        start = len(g.pos)
        for pos, corner in zip(transformed, rock['corners']):
            g.pos.append(tuple(pos))
            g.norm.append(tuple(corner['n']))
            g.uv.append(tuple(corner['uv']))
        g.idx.extend(range(start, start + len(transformed)))
        if collidable:
            rock_boxes.append((transformed.min(axis=0).tolist(), transformed.max(axis=0).tolist()))
    source_image = Image.open(ROOT / f'assets/research/m8c-r5/cc0-rocks/rock{i}.png').convert('RGB').resize((512,512), Image.Resampling.LANCZOS)
    mats[f'cc0-rock-{i}'] = (Image.frombytes('RGB', source_image.size, source_image.tobytes()), False)
    meshes[f'authored-rock-{i}'] = (g, f'cc0-rock-{i}')
out = ROOT / 'build/r5-authored-candidate'
out.mkdir(parents=True, exist_ok=True)
raw = write_glb(meshes, [(name, name, (0, 0, 0)) for name in meshes], mats)
(out / 'addon.glb').write_bytes(raw)
(out / 'rock_boxes.json').write_text(json.dumps(rock_boxes, indent=2) + '\n')
(out / 'r5_authored_obstacles.hpp').write_text('#pragma once\n#include \"r5_art_obstacles.hpp\"\nnamespace painter::explore {\ninline std::vector<Box> jungleR5AuthoredObstacles(){auto b=jungleR5ArtObstacles();\n' + ''.join('b.push_back({{%s},{%s}});\n' % (','.join(f'{v:.7f}f' for v in lo), ','.join(f'{v:.7f}f' for v in hi)) for lo, hi in rock_boxes) + 'return b;}\n}\n')
(out / 'stats.json').write_text(json.dumps({
    'triangles': {name: len(mesh.idx) // 3 for name, (mesh, _) in meshes.items()},
    'collision_boxes': len(boxes), 'plant_sites': placements,
    'note': 'Experimental continuous-UV procedural material study; not artist-approved.'
}, indent=2) + '\n')
print('Generated', out / 'addon.glb')
