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
from mesh_v6 import Geometry
import m8cr5_art_refine as reference
from mesh_v6 import write_glb

reference.leaf = leaf_surface.leaf
meshes, mats, boxes, placements = reference.build()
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
