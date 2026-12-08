"""Bake an original, editable texture-value ramp in Blender Cycles.

Run: blender -b --factory-startup --threads 4 --python tools/art/bake_anime_material.py -- INPUT OUTPUT KIND
KIND is rock or wood. Source must be an authorized local diffuse map.
This is an independent approximation of general techniques discussed in
Comfee Mug's public tutorial, not a copy of the tutorial's node group.
"""
import bpy,sys
from pathlib import Path
args=sys.argv[sys.argv.index('--')+1:]
if len(args)!=3 or args[2] not in ('rock','wood'):raise ValueError('INPUT OUTPUT rock|wood')
source=Path(args[0]).resolve();output=Path(args[1]).resolve();kind=args[2]
output.parent.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=1;scene.cycles.device='CPU';scene.render.bake.use_clear=True;scene.render.bake.margin=8
scene.view_settings.view_transform='Standard';scene.view_settings.look='None'
bpy.ops.mesh.primitive_plane_add(size=2);plane=bpy.context.object;plane.name='material_bake_target'
mat=bpy.data.materials.new('M8CR2_'+kind);mat.use_nodes=True;plane.data.materials.append(mat)
n=mat.node_tree.nodes;n.clear();l=mat.node_tree.links
uv=n.new('ShaderNodeTexCoord');src=n.new('ShaderNodeTexImage');src.image=bpy.data.images.load(str(source));src.image.colorspace_settings.name='sRGB'
l.new(uv.outputs['UV'],src.inputs['Vector'])
bw=n.new('ShaderNodeRGBToBW');l.new(src.outputs['Color'],bw.inputs['Color'])
ramp=n.new('ShaderNodeValToRGB');l.new(bw.outputs['Val'],ramp.inputs['Fac'])
# Gently compressed, deliberately warm hand-selected values; interpolation
# remains linear to avoid harsh posterization and retain source structure.
colors=([(0.0,(.14,.11,.09,1)),(.22,(.30,.22,.15,1)),(.48,(.58,.43,.28,1)),(.72,(.79,.65,.44,1)),(1.0,(.94,.84,.66,1))] if kind=='rock' else [(0.0,(.09,.045,.022,1)),(.22,(.22,.085,.035,1)),(.48,(.45,.21,.085,1)),(.72,(.69,.38,.16,1)),(1.0,(.88,.65,.32,1))])
ramp.color_ramp.elements.remove(ramp.color_ramp.elements[1]);e=ramp.color_ramp.elements[0];e.position=colors[0][0];e.color=colors[0][1]
for pos,col in colors[1:]: e=ramp.color_ramp.elements.new(pos);e.color=col
emit=n.new('ShaderNodeEmission');l.new(ramp.outputs['Color'],emit.inputs['Color']);material_out=n.new('ShaderNodeOutputMaterial');l.new(emit.outputs[0],material_out.inputs['Surface'])
target=bpy.data.images.new('m8cr2_bake',width=1024,height=1024,alpha=False);target.colorspace_settings.name='sRGB'
bake=n.new('ShaderNodeTexImage');bake.image=target;n.active=bake
bpy.ops.object.bake(type='EMIT');target.filepath_raw=str(output);target.file_format='PNG';target.save()
# Pack the authorized source so the editable scene remains self-contained.
src.image.pack();target.pack()
src.image.filepath='//packed-source.png';target.filepath='//packed-bake.png'
for image in (src.image,target):
 for packed in image.packed_files:packed.filepath=image.filepath
bpy.ops.wm.save_as_mainfile(filepath=str(output.with_suffix('.blend')))
print('M8CR2_BAKE_OK',kind,output)
