"""Build an original curved-leaf jungle plant in Blender from the Krita leaf painting.
Run from the repository root with Blender in background mode. Output remains editable.
"""
import bpy,math,random
from mathutils import Vector
from pathlib import Path
root=Path.cwd();out=root/'assets/art-source/m8c-r3';rng=random.Random(1937)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
image=bpy.data.images.load(str(out/'anime-leaf-krita.png'));image.pack();image.filepath='//anime-leaf-krita.png'
for packed in image.packed_files:packed.filepath=image.filepath
mat=bpy.data.materials.new('anime_leaf_cutout');mat.use_nodes=True;mat.diffuse_color=(.34,.65,.14,1)
nodes=mat.node_tree.nodes;links=mat.node_tree.links;bsdf=nodes.get('Principled BSDF');tex=nodes.new('ShaderNodeTexImage');tex.image=image;links.new(tex.outputs['Color'],bsdf.inputs['Base Color']);links.new(tex.outputs['Alpha'],bsdf.inputs['Alpha']);bsdf.inputs['Roughness'].default_value=1.0
try:mat.surface_render_method='DITHERED'
except Exception:pass
stemmat=bpy.data.materials.new('leaf_stem');stemmat.diffuse_color=(.17,.25,.08,1);stemmat.use_nodes=True;stemmat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.17,.25,.08,1)
verts=[];faces=[];uvs=[]
for k in range(16):
 a=k*math.tau/7.3+rng.uniform(-.2,.2);direction=Vector((math.cos(a),math.sin(a),0));side=Vector((-math.sin(a),math.cos(a),0));length=rng.uniform(.60,1.0);width=rng.uniform(.42,.72);base=Vector((.22*math.cos((k%4)*math.tau/4),.22*math.sin((k%4)*math.tau/4),.15+(k%5)*.105));start=len(verts);nx=5;ny=6
 for j in range(ny+1):
  v=j/ny;center=base+direction*(.12+length*.72*v)+Vector((0,0,length*(.68*v-.22*v*v)))
  for i in range(nx+1):
   u=i/nx; p=center+side*((u-.5)*width)+Vector((0,0,.06*math.sin(math.pi*v)*(1-abs(2*u-1))))
   verts.append(tuple(p));uvs.append((u,v))
 for j in range(ny):
  for i in range(nx):
   q=start+j*(nx+1)+i;faces.append((q,q+1,q+nx+2,q+nx+1))
 # Each blade is supported by an actual stem, not all intersecting at one center.
 end=base+direction*.18+Vector((0,0,.12));axis=end-Vector((0,0,.04));mid=(end+Vector((0,0,.04)))/2
 bpy.ops.mesh.primitive_cylinder_add(vertices=6,radius=.018,depth=axis.length,location=mid);o=bpy.context.object;o.name='leaf_stem';o.rotation_euler=axis.to_track_quat('Z','Y').to_euler();o.data.materials.append(stemmat);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
mesh=bpy.data.meshes.new('curved_leaf_mesh');mesh.from_pydata(verts,[],faces);mesh.update();obj=bpy.data.objects.new('anime_curved_leaves',mesh);bpy.context.collection.objects.link(obj);obj.data.materials.append(mat)
uv=mesh.uv_layers.new(name='leaf_uv')
for poly in mesh.polygons:
 for li in poly.loop_indices:uv.data[li].uv=uvs[mesh.loops[li].vertex_index]
for poly in mesh.polygons:poly.use_smooth=True
# Join stems to make a single draw and use object-space vertices.
stems=[o for o in bpy.context.scene.objects if o.name.startswith('leaf_stem')];bpy.ops.object.select_all(action='DESELECT')
for o in stems:o.select_set(True)
bpy.context.view_layer.objects.active=stems[0];bpy.ops.object.join();stems[0].name='anime_leaf_stems'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'anime-broadleaf-plant.blend'))
bpy.ops.export_scene.gltf(filepath=str(out/'anime-broadleaf-plant-raw.glb'),export_format='GLB',export_apply=True,export_yup=True,export_cameras=False,export_lights=False)
print('BLENDER_FOLIAGE_OK',len(verts),len(faces))
