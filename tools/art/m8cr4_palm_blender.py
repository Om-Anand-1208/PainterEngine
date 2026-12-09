"""Create an editable Blender copy of the procedural palm used by M8C-R4.
Run from the repository root: blender --background --python tools/art/m8cr4_palm_blender.py
The canonical runtime GLB is made by m8cr4_jungle_lake.py, not this blend file.
"""
import sys
from pathlib import Path
import bpy
root=Path.cwd();sys.path.insert(0,str(root/'tools/art'))
from m8cr4_jungle_lake import palm_tree,painted_leaf_palette
out=root/'assets/art-source/m8c-r4';out.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
image_path=out/'palm-palette.png';painted_leaf_palette().save(image_path)
for name,geo in zip(('palm_trunk','palm_fronds'),palm_tree()):
 verts=[(x,-z,y) for x,y,z in geo.pos];faces=[geo.idx[i:i+3] for i in range(0,len(geo.idx),3)]
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update();obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj)
 uv=mesh.uv_layers.new(name='UVMap')
 for poly in mesh.polygons:
  for li in poly.loop_indices:uv.data[li].uv=geo.uv[mesh.loops[li].vertex_index]
 mat=bpy.data.materials.new(name);mat.diffuse_color=(.17,.43,.10,1) if name=='palm_fronds' else (.29,.18,.10,1);obj.data.materials.append(mat)
 if name=='palm_fronds':
  mat.use_nodes=True;nodes=mat.node_tree.nodes;tex=nodes.new('ShaderNodeTexImage');image=bpy.data.images.load(str(image_path));image.pack();image.filepath='//palm-palette.png';tex.image=image;mat.node_tree.links.new(tex.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color'])
bpy.ops.wm.save_as_mainfile(filepath=str(out/'palm.blend'))
print('M8CR4_PALM_BLEND_READY')
