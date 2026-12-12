"""Import the approved CC0 rocks in Blender and export loop geometry for the GLB authoring tool.

Run: blender -b --factory-startup --python tools/art/m8cr5_prepare_cc0_rocks.py
The .blend remains editable, and contains the packed source textures.
"""
import bpy
import json
from pathlib import Path

root = Path.cwd()
source = root / 'assets/research/m8c-r5/cc0-rocks'
out = root / 'assets/art-source/m8c-r5'
out.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
records = []
for i in (1, 2, 3):
    before = set(bpy.data.objects)
    bpy.ops.wm.obj_import(filepath=str(source / f'rock{i}.obj'))
    objs = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
    if len(objs) != 1:
        raise RuntimeError(f'Expected one rock mesh for {i}, got {len(objs)}')
    obj = objs[0]
    obj.name = f'CC0_rock_{i}'
    mat = bpy.data.materials.new(f'CC0_rock_{i}_base')
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get('Principled BSDF')
    tex = mat.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image = bpy.data.images.load(str(source / f'rock{i}.png'), check_existing=True)
    tex.image.pack()
    mat.node_tree.links.new(tex.outputs['Color'], shader.inputs['Base Color'])
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    mesh = obj.data
    mesh.calc_loop_triangles()
    if not mesh.uv_layers.active:
        raise RuntimeError('Rock has no UV map')
    uv = mesh.uv_layers.active.data
    corners = []
    for tri in mesh.loop_triangles:
        for li in tri.loops:
            loop = mesh.loops[li]
            p = obj.matrix_world @ mesh.vertices[loop.vertex_index].co
            n = (obj.matrix_world.to_3x3().inverted().transposed() @ loop.normal).normalized()
            t = uv[li].uv
            corners.append({'p': [p.x, p.z, -p.y], 'n': [n.x, n.z, -n.y], 'uv': [t.x, 1-t.y]})
    records.append({'name': obj.name, 'corners': corners})
(out / 'cc0-rocks.json').write_text(json.dumps(records, separators=(',', ':')) + '\n')
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'cc0-rocks.blend'))
print('Prepared Blender rock assets:', [(r['name'], len(r['corners']) // 3) for r in records])
