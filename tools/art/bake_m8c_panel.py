"""Blender Cycles AO and diffuse-color bake of an original relief study.
Run: blender -b --factory-startup --python tools/art/bake_m8c_panel.py -- OUTDIR
The plane is the low-poly target; original raised rings/rays are occluders.
"""
import bpy, math, sys
from pathlib import Path
out=Path(sys.argv[sys.argv.index('--')+1]);out.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=16
scene.cycles.device='CPU';scene.render.bake.use_clear=True;scene.render.bake.margin=8
bpy.ops.mesh.primitive_plane_add(size=2,location=(0,0,0));plane=bpy.context.object;plane.name='bake_target'
mat=bpy.data.materials.new('bake_material');mat.use_nodes=True;plane.data.materials.append(mat)
bsdf=mat.node_tree.nodes.get('Principled BSDF');bsdf.inputs['Base Color'].default_value=(.65,.43,.26,1)
node=mat.node_tree.nodes.new('ShaderNodeTexImage');mat.node_tree.nodes.active=node
# Broad, deliberately designed wheel; no input reference pixels.
for radius in (.22,.47,.70):
 bpy.ops.mesh.primitive_torus_add(major_segments=48,minor_segments=8,location=(0,0,.026),major_radius=radius,minor_radius=.022)
for i in range(16):
 angle=i*math.tau/16
 bpy.ops.mesh.primitive_cube_add(size=1,location=(.45*math.cos(angle),.45*math.sin(angle),.035))
 o=bpy.context.object;o.rotation_euler.z=angle;o.scale=(.46,.022,.07)
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=.13,depth=.07,location=(0,0,.035))
bpy.ops.object.select_all(action='DESELECT');plane.select_set(True);bpy.context.view_layer.objects.active=plane
for name,kind in [('panel-ao.png','AO'),('panel-diffuse.png','DIFFUSE')]:
 image=bpy.data.images.new(name,width=512,height=512,alpha=False);node.image=image
 if kind=='DIFFUSE':scene.render.bake.use_pass_direct=False;scene.render.bake.use_pass_indirect=False;scene.render.bake.use_pass_color=True
 bpy.ops.object.bake(type=kind);image.filepath_raw=str(out/name);image.file_format='PNG';image.save()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'panel-authoring.blend'))
print('BAKE_COMPLETE',out)
