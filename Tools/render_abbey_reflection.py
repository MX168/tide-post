"""Bake the actual remote landmark from the harbour bearing for stereo-safe distant reflection."""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector
r=Path(sys.argv[sys.argv.index('--')+1]);a=r/'Art/OffshoreAbbey'
bpy.ops.wm.open_mainfile(filepath=str(a/'Models/SaltAbbey.blend'))
for obj in bpy.context.scene.objects:obj.hide_render=obj.name!='SM_SaltAbbey'
sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.samples=8;sc.cycles.use_denoising=True;sc.render.film_transparent=True
sc.world=bpy.data.worlds.new('Sea sky');sc.world.use_nodes=True;nodes=sc.world.node_tree.nodes;bg=next((n for n in nodes if n.type=='BACKGROUND'),None) or nodes.new('ShaderNodeBackground');wo=next((n for n in nodes if n.type=='OUTPUT_WORLD'),None) or nodes.new('ShaderNodeOutputWorld');sc.world.node_tree.links.new(bg.outputs[0],wo.inputs[0]);bg.inputs[0].default_value=(.44,.59,.72,1);bg.inputs[1].default_value=.7
def point(obj,target):obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(-46,0,9.747));cam=bpy.context.object;point(cam,(0,0,9.747));cam.data.type='ORTHO';cam.data.ortho_scale=20.8;sc.camera=cam
bpy.ops.object.light_add(type='AREA',location=(-14,-15,32));o=bpy.context.object;o.data.energy=5900;o.data.shape='DISK';o.data.size=15;point(o,(0,0,10))
sc.render.resolution_x=768;sc.render.resolution_y=768;sc.render.resolution_percentage=100;sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA';sc.render.filepath=str(a/'T_AbbeyReflection.png');bpy.ops.render.render(write_still=True)