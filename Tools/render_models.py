"""Render a photographic contact sheet of the six delivered meshes using their game UVs."""
import bpy,math,sys
from pathlib import Path
from mathutils import Vector
root=Path(sys.argv[sys.argv.index('--')+1])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=14;scene.cycles.use_denoising=True
scene.render.resolution_x=1440;scene.render.resolution_y=840;scene.render.resolution_percentage=100
world=bpy.data.worlds.new('Slate backdrop');scene.world=world;world.use_nodes=True
bg=world.node_tree.nodes.get('Background');bg.inputs[0].default_value=(.18,.23,.25,1);bg.inputs[1].default_value=.62
def area(x,y,z,energy,color,size):
    light=bpy.data.lights.new('Softbox','AREA');light.energy=energy;light.color=color;light.shape='DISK';light.size=size
    a=bpy.data.objects.new('Softbox',light);scene.collection.objects.link(a);a.location=(x,y,z);a.rotation_euler=(Vector((0,0,0))-a.location).to_track_quat('-Z','Y').to_euler()
area(-4,-5,6,830,(1,.87,.68),5);area(5,-4,1,540,(.68,.86,1),5);area(0,3,4,920,(.6,.82,1),4)
cam_data=bpy.data.cameras.new('Orthographic study');cam=bpy.data.objects.new('Orthographic study',cam_data);scene.collection.objects.link(cam);cam.location=(0,-14,0);cam.rotation_euler=(math.pi/2,0,0);cam_data.type='ORTHO';cam_data.ortho_scale=8.7;scene.camera=cam
def fish_material():
    for m in bpy.data.materials:
        if not m.use_nodes:continue
        bs=m.node_tree.nodes.get('Principled BSDF')
        if not bs:continue
        if 'gear' in m.name.lower():bs.inputs['Base Color'].default_value=(.28,.18,.075,1);bs.inputs['Metallic'].default_value=.78
        if 'mouth' in m.name.lower():bs.inputs['Base Color'].default_value=(.033,.008,.012,1)
        if 'tripo' not in m.name.lower():continue
        nodes=m.node_tree.nodes;links=m.node_tree.links
        for k in ('basecolor','normal','rm'):
            tex=nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(next((root/'Art/Fish').glob('*_'+k+'.*'))))
            if k=='basecolor':links.new(tex.outputs['Color'],bs.inputs['Base Color']);continue
            tex.image.colorspace_settings.name='Non-Color'
            if k=='normal':
                norm=nodes.new('ShaderNodeNormalMap');links.new(tex.outputs['Color'],norm.inputs['Color']);links.new(norm.outputs['Normal'],bs.inputs['Normal'])
            else:
                sep=nodes.new('ShaderNodeSeparateColor');links.new(tex.outputs['Color'],sep.inputs[0]);links.new(sep.outputs['Green'],bs.inputs['Roughness']);links.new(sep.outputs['Blue'],bs.inputs['Metallic'])
for idx,(name,yaw,pitch) in enumerate([('MS03',195,2),('ProofCrab',-24,13),('EchoBell',-12,5),('ClockSnail',-64,10),('PaperRay',-98,48),('Stamp',16,14)]):
    before=set(bpy.data.objects)
    if idx==0:
        bpy.ops.import_scene.fbx(filepath=str(root/'Art/Fish/SK_MS03.fbx'));fish_material()
    else:bpy.ops.import_scene.gltf(filepath=str(root/'Art/Tripo'/(name+'.glb')))
    objects=list(set(bpy.data.objects)-before)
    group=bpy.data.objects.new(name+'_study',None);scene.collection.objects.link(group)
    for o in objects:
        if o.parent is None:o.parent=group
    group.rotation_euler=(math.radians(pitch),0,math.radians(yaw))
    bpy.context.view_layer.update()
    coords=[o.matrix_world@Vector(c) for o in objects if o.type=='MESH' for c in o.bound_box]
    lo=Vector(tuple(min(v[j] for v in coords) for j in range(3)));hi=Vector(tuple(max(v[j] for v in coords) for j in range(3)))
    s=min(2.40/max(.01,hi.x-lo.x),1.79/max(.01,hi.z-lo.z));group.scale=(s,)*3
    group.location=Vector(((idx%3-1)*2.89,0,1.32 if idx<3 else -1.18))-(lo+hi)*.5*s
scene.render.film_transparent=True
scene.render.filepath=str(root/'Saved/Work/model_sheet.png');bpy.ops.render.render(write_still=True)


