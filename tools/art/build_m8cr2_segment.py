"""Original Blender-authored stone segment with one shared UV layout.
Runs entirely locally and uses an already-licensed research diffuse input.
Blender -b --factory-startup --threads 4 --python tools/art/build_m8cr2_segment.py -- OUTDIR
"""
import bpy,math,random,sys
from pathlib import Path
out=Path(sys.argv[sys.argv.index('--')+1]).resolve();out.mkdir(parents=True,exist_ok=True)
rng=random.Random(8231)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=12;scene.cycles.device='CPU';scene.render.bake.margin=6;scene.view_settings.view_transform='Standard';scene.view_settings.look='None'
objects=[]
def block(name,xyz,dims,bevel=.025):
 bpy.ops.mesh.primitive_cube_add(size=1,location=xyz);o=bpy.context.object;o.name=name;o.dimensions=dims
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if bevel:
  mod=o.modifiers.new('worn corners','BEVEL');mod.width=bevel;mod.segments=2
  bpy.context.view_layer.objects.active=o;bpy.ops.object.modifier_apply(modifier=mod.name)
 objects.append(o);return o
# Close staggered courses, individually bevelled; joints remain real geometry.
for row in range(5):
 z=.28+row*.57;x=-1.55-(row%2)*.24
 while x<1.55:
  width=rng.uniform(.42,.66);lo=max(-1.55,x+.008);hi=min(1.55,x+width-.008)
  if hi-lo>.09:block('sandstone_course',((lo+hi)/2,rng.uniform(-.015,.02),z),(hi-lo,.48,.555),rng.uniform(.016,.028))
  x+=width
# Projecting lower sill and upper lintel with separate chamfered silhouette.
for z,w,h,y in [(.07,3.3,.14,-.03),(2.94,3.3,.16,-.03),(3.08,3.45,.12,-.07)]:block('moulding',(0,y,z),(w,.62,h),.025)
# Asymmetric floral cartouche and flanking cut stone inserts; not a circular wheel.
block('carved_panel',(.38,-.275,1.75),(1.35,.08,1.25),.025)
for x in (-.38,1.12):block('panel_border',(x,-.335,1.75),(.07,.10,1.34),.012)
for z in (1.08,2.42):block('panel_border',(.37,-.335,z),(1.56,.10,.07),.012)
# Relief petals on front of stone, with varied lengths; rotated ellipsoid meshes.
for i in range(8):
 a=i*math.tau/8
 bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,location=(.38+.31*math.cos(a),-.36,1.75+.31*math.sin(a)))
 o=bpy.context.object;o.name='floral_relief';o.scale=(.23,.045,.082);o.rotation_euler[1]=-a
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);objects.append(o)
bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=10,location=(.38,-.40,1.75));o=bpy.context.object;o.scale=(.13,.06,.13);bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);objects.append(o)
# Inset diamond frieze and a narrow off-centre column with varied carved bands.
for i in range(9):
 x=-1.25+i*.29;o=block('diamond_frieze',(x,-.288,.64),(.13,.07,.13),.009);o.rotation_euler[1]=math.pi/4
block('pilaster',(-1.10,-.32,1.77),(.25,.15,2.05),.02)
for z in (.84,1.03,2.45,2.64):block('capital_band',(-1.10,-.37,z),(.39,.19,.10),.015)
# A broken upper-left corner and an offset shard make the outline nonuniform.
block('edge_shard',(-1.61,.03,2.41),(.18,.42,.33),.045)
bpy.ops.object.select_all(action='DESELECT')
for o in objects:o.select_set(True)
bpy.context.view_layer.objects.active=objects[0];bpy.ops.object.join();obj=bpy.context.object;obj.name='M8CR2_original_stone_segment'
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(island_margin=.008);bpy.ops.object.mode_set(mode='OBJECT')
mat=bpy.data.materials.new('segment_base_colour');mat.use_nodes=True;obj.data.materials.clear();obj.data.materials.append(mat)
n=mat.node_tree.nodes;n.clear();links=mat.node_tree.links
source=bpy.data.images.load(str(Path('assets/research/m8c-polyhaven/sandstone_cracks_diff_1k.jpg').resolve()));source.colorspace_settings.name='sRGB';source.pack()
tex=n.new('ShaderNodeTexImage');tex.image=source;em=n.new('ShaderNodeEmission');links.new(tex.outputs['Color'],em.inputs['Color']);outnode=n.new('ShaderNodeOutputMaterial');links.new(em.outputs[0],outnode.inputs['Surface'])
target=n.new('ShaderNodeTexImage');n.active=target
base=bpy.data.images.new('base_bake',width=1024,height=1024,alpha=False);target.image=base;bpy.ops.object.bake(type='EMIT')
ao=bpy.data.images.new('ao_bake',width=1024,height=1024,alpha=False);target.image=ao;bpy.ops.object.bake(type='AO')
for im,name in ((base,'base.png'),(ao,'ao.png')):
 im.filepath_raw=str(out/name);im.file_format='PNG';im.save();im.pack();im.use_fake_user=True;im.filepath='//'+name
# Blender image pixels are scene-linear. Fold 18% AO into base with no baked sun.
import numpy as np
pixels=np.asarray(base.pixels[:],dtype=np.float32).reshape(-1,4);occlusion=np.asarray(ao.pixels[:],dtype=np.float32).reshape(-1,4)
pixels[:,:3]*=(.82+.18*occlusion[:,:3]);combined=bpy.data.images.new('bounded_ao_base',width=1024,height=1024,alpha=False);combined.pixels=pixels.ravel().tolist();combined.filepath_raw=str(out/'combined.png');combined.file_format='PNG';combined.save();combined.pack()
# Use only base color in GLB: no normal, roughness or occlusion texture slots.
n.clear();n_out=n.new('ShaderNodeOutputMaterial');bsdf=n.new('ShaderNodeBsdfPrincipled');bsdf.inputs['Roughness'].default_value=1.0;tex=n.new('ShaderNodeTexImage');tex.image=combined;links.new(tex.outputs['Color'],bsdf.inputs['Base Color']);links.new(bsdf.outputs[0],n_out.inputs['Surface'])
source.use_fake_user=True;source.filepath='//packed-sandstone.jpg';combined.filepath='//combined.png'
for image in (source,base,ao,combined):
 for packed in image.packed_files:packed.filepath=image.filepath
bpy.ops.wm.save_as_mainfile(filepath=str(out/'segment-authoring.blend'))
bpy.ops.export_scene.gltf(filepath=str(out/'segment.glb'),export_format='GLB',export_apply=True,export_yup=True,export_cameras=False,export_lights=False)
print('M8CR2_SEGMENT_OK',len(obj.data.polygons),len(obj.data.vertices))
