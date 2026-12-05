"""Bind the original UV meshes and bake seamless anatomical cycles in Blender."""
import math, sys, json
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector, Matrix, Quaternion

root = Path(sys.argv[sys.argv.index('--') + 1])
life = root / 'Art/Life'
sys.path.insert(0,str(root/'Tools'))
import garden_skeleton as garden
import pelagic_skeleton as ocean
import post_route_skeleton as post
report = {}
for species, frames in [('ProofCrab', 48), ('EchoBell', 80), ('ClockSnail', 96),
                         ('PaperRay', 64), ('Shoal01', 32), ('Shoal02', 40), ('Starfish',144), ('Cuttlefish',64), ('SeaTurtle',112), *garden.CYCLES.items(), *ocean.CYCLES.items(), *post.CYCLES.items()]:
    if len(sys.argv)>sys.argv.index('--')+2 and species not in sys.argv[sys.argv.index('--')+2:]:continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    source = (life / 'Source' / ('SM_Fish' + species[-2:] + '.fbx') if species.startswith('Shoal')
              else root / 'Art/Tripo/Prepared' / species / ('SM_TP_' + species + '.fbx'))
    if species in garden.CYCLES:source=root/'Art/ReefGarden/Prepared'/species/('SM_TP_'+species+'.fbx')
    if species in ocean.CYCLES:source=root/'Art/Pelagic/Prepared'/species/('SM_TP_'+species+'.fbx')
    if species=='BottlenoseDolphin':source=root/'Art/Dolphin/Prepared'/species/('SM_TP_'+species+'.fbx')
    if species in post.CYCLES:source=root/'Art/PostRoute/Prepared'/species/('SM_TP_'+species+'.fbx')
    if species=='Starfish':source=life/'Source/SM_Starfish.fbx'
    bpy.ops.import_scene.fbx(filepath=str(source), use_anim=False)
    obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
    obj.data.transform(obj.matrix_world.copy())
    obj.parent = None
    obj.matrix_world = Matrix.Identity(4)
    obj.name = 'SK_' + species
    prepared=root/'Art/Tripo/Prepared'/species
    if species in garden.CYCLES:prepared=root/'Art/ReefGarden/Prepared'/species
    if species in ocean.CYCLES:prepared=root/'Art/Pelagic/Prepared'/species
    if species=='BottlenoseDolphin':prepared=root/'Art/Dolphin/Prepared'/species
    if species in post.CYCLES:prepared=root/'Art/PostRoute/Prepared'/species
    if prepared.exists():
        material=bpy.data.materials.new('M_TP_'+species)
        material.use_nodes=True
        nodes=material.node_tree.nodes;links=material.node_tree.links
        bs=nodes.get('Principled BSDF')
        for tag in ('BC','N','ORM'):
            image=bpy.data.images.load(str(next(prepared.glob('*_'+tag+'.*'))))
            image.colorspace_settings.name='sRGB' if tag=='BC' else 'Non-Color'
            image.pack()
            texture=nodes.new('ShaderNodeTexImage');texture.image=image
            if tag=='BC':links.new(texture.outputs['Color'],bs.inputs['Base Color'])
            elif tag=='N':
                normal=nodes.new('ShaderNodeNormalMap');links.new(texture.outputs['Color'],normal.inputs['Color']);links.new(normal.outputs['Normal'],bs.inputs['Normal'])
            else:
                sep=nodes.new('ShaderNodeSeparateColor');links.new(texture.outputs['Color'],sep.inputs['Color'])
                links.new(sep.outputs['Green'],bs.inputs['Roughness']);links.new(sep.outputs['Blue'],bs.inputs['Metallic'])
        obj.data.materials.clear();obj.data.materials.append(material)
    points = np.array([v.co[:] for v in obj.data.vertices])
    low, high = points.min(0), points.max(0)
    origin, radius = (low + high) / 2, (high - low) / 2
    arm = bpy.data.armatures.new(species)
    rig = bpy.data.objects.new('Armature', arm)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode='EDIT')
    segments = []
    def bone(name, a, b, parent='Body', axis=(0,0,1), angle=0, phase=0, pulse=0):
        start, end = origin + radius * a, origin + radius * b
        joint = arm.edit_bones.new(name)
        joint.head, joint.tail = start, end
        if parent: joint.parent = arm.edit_bones[parent]
        segments.append((name,start,end,axis,angle,phase,pulse))
        return name
    if species in post.CYCLES:
        post.anatomy(species,(points-origin)/radius,bone)
    elif species in ocean.CYCLES:
        ocean.anatomy(species,(points-origin)/radius,bone)
    elif species in garden.CYCLES:
        garden.anatomy(species,(points-origin)/radius,bone)
    elif species.startswith('Shoal'):
        bone('Body',(.98,0,.05),(.02,0,0),None)
        bone('Spine',(.02,0,0),(-.43,0,.03),angle=8)
        bone('Peduncle',(-.43,0,.03),(-.74,0,.05),'Spine',angle=13,phase=-.6)
        bone('Caudal',(-.74,0,.05),(-1,0,.05),'Peduncle',angle=18,phase=-1.1)
        for s in [-1,1]:
            bone('Pectoral'+str(s),(.24,s*.48,-.12),(.04,s*.98,-.61),axis=(1,0,0),angle=s*9,phase=.6)
    elif species == 'SeaTurtle':
        bone('Body',(0,-.84,.05),(0,.38,.22),None)
        bone('Neck',(0,.38,.22),(0,.80,.37),axis=(1,0,0),angle=4,phase=.5)
        bone('Head',(0,.80,.37),(0,.98,.38),'Neck',angle=4,phase=-.4)
        for s in [-1,1]:
            j=bone('Foreflipper'+str(s),(s*.35,.40,.12),(s*.70,.54,.22),axis=(0,1,0),angle=s*20,phase=.16*s)
            bone('Paddle'+str(s),(s*.70,.54,.22),(s*.98,.25,-.12),j,axis=(0,1,0),angle=s*13,phase=-.56)
            bone('Hindflipper'+str(s),(s*.34,-.65,-.38),(s*.57,-.93,-.80),angle=s*10,phase=-.9)
    elif species == 'Cuttlefish':
        bone('Body',(0,-.92,-.17),(0,.28,.10),None)
        bone('Head',(0,.24,.10),(0,.53,.45),axis=(1,0,0),angle=4)
        for s in [-1,1]:
            for j,y in enumerate([-.72,-.43,-.13,.16,.34]):
                bone(f'Fin{s}_{j}',(s*.45,y,-.06),(s*(.82 if j in (0,4) else .96),y,-.20),axis=(0,1,0),angle=s*17,phase=-j*.85)
        for i in range(8):
            off=(i-3.5)/3.5
            j=bone('Arm'+str(i),(off*.29,.49,.38),(off*.57,.73,.35),'Head',axis=(1,0,0),angle=9,phase=i*.79)
            bone('Curl'+str(i),(off*.57,.73,.35),(off*.73,.96,-.38),j,angle=13,phase=i*.79-.7)
    elif species == 'Starfish':
        flat=points[:,:2]
        center=np.median(flat,axis=0)
        radial=flat-center
        angle=np.arctan2(radial[:,1],radial[:,0])
        distance=np.linalg.norm(radial,axis=1)
        baseangle=angle[distance.argmax()]
        bone('Body',(-.12,0,-.17),(.13,0,.42),None)
        for i in range(5):
            heading=baseangle+i*math.tau/5
            sector=abs(np.angle(np.exp(1j*(angle-heading))))<.38
            tip=points[np.argmax(np.where(sector,distance,-1))]
            target=(tip-origin)/radius
            start=target*np.array([.19,.19,.0]);mid=target*np.array([.62,.62,.26])
            axis=(-math.sin(heading),math.cos(heading),0)
            j=bone(f'Ray{i}',start,mid,axis=axis,angle=4,phase=i*.92)
            bone(f'RayTip{i}',mid,target,j,axis=axis,angle=8,phase=i*.92-.8)
    elif species == 'PaperRay':
        bone('Body',(-.85,0,.05),(-.12,0,-.03),None)
        for s in [-1,1]:
            j=bone('Wing'+str(s),(-.55,s*.15,0),(-.61,s*.52,.23),axis=(1,0,0),angle=s*15)
            bone('Wingtip'+str(s),(-.61,s*.52,.23),(-.85,s,.76),j,axis=(1,0,0),angle=s*20,phase=-.65)
        bone('TailBase',(-.12,0,-.03),(.40,.01,.01),angle=8)
        bone('TailTip',(.40,.01,.01),(.98,.02,.12),'TailBase',angle=15,phase=-.8)
    elif species == 'EchoBell':
        bone('Body',(0,.32,.85),(0,.23,.17),None)
        for i in range(8):
            c,s=math.cos(i*math.tau/8),math.sin(i*math.tau/8)
            j=bone('Rim%02d'%i,(.28*c,.26+.36*s,.52),(.83*c,.2+.65*s,.12),axis=(-s,c,0),angle=8,pulse=.065)
            j=bone('OralArm%02d'%i,(.83*c,.2+.65*s,.12),(.60*c,-.25+.50*s,-.38),j,axis=(0,1,0),angle=7,phase=.35*i-.7)
            bone('Tendril%02d'%i,(.60*c,-.25+.50*s,-.38),(.36*c,-.70+.27*s,-.95),j,axis=(1,0,0),angle=11,phase=.35*i-1.2)
    elif species == 'ClockSnail':
        bone('Body',(0,-.80,.18),(0,-.05,.60),None)
        bone('FootHeel',(0,-.75,-.74),(0,-.12,-.82),axis=(1,0,0),angle=4,pulse=.035)
        bone('FootSole',(0,-.12,-.82),(0,.45,-.76),'FootHeel',axis=(1,0,0),angle=5,phase=-1)
        bone('Neck',(0,.3,-.66),(0,.78,-.44),'FootSole',angle=8,phase=-1.5)
        for s in [-1,1]:bone('Feeler'+str(s),(s*.23,.59,-.43),(s*.69,.98,-.13),'Neck',axis=(1,0,0),angle=11,phase=.6*s)
    else:
        bone('Body',(0,-.55,.2),(0,.55,.3),None)
        for s in [-1,1]:
            for i,y in enumerate([-.68,-.24,.23,.66]):
                j=bone(f'Coxa{s}_{i}',(s*.31,y*.75,-.07),(s*.69,y,-.27),axis=(0,0,1),angle=s*8,phase=math.pi*(i%2+(s>0)))
                bone(f'Tarsus{s}_{i}',(s*.69,y,-.27),(s*.91,y+(.09 if y>0 else -.09),-.88),j,axis=(0,1,0),angle=s*12,phase=math.pi*(i%2+(s>0))+.65)
            bone('Claw'+str(s),(s*.32,.42,.16),(s*.67,.91,.37),axis=(1,0,0),angle=6,phase=s*.7)
    bpy.ops.object.mode_set(mode='OBJECT')
    obj.parent=rig
    deform=obj.modifiers.new('Skin','ARMATURE')
    deform.object=rig
    groups=[]; ds=[]
    for name,start,end,*_ in segments:
        groups.append(obj.vertex_groups.new(name=name))
        axis=end-start
        nearest=start+np.clip((points-start)@axis/(axis@axis),0,1)[:,None]*axis
        ds.append(((points-nearest)**2).sum(1))
    distances=np.stack(ds,axis=1)
    ids=np.argsort(distances,axis=1)[:,:4]
    d=np.take_along_axis(distances,ids,axis=1)
    w=1/(d+(max(radius)*.075)**2)**2.5
    w/=w.sum(1)[:,None]
    for i,(bones,weights) in enumerate(zip(ids,w)):
        if species=='BellLimpet' and (points[i,2]<low[2]+(high[2]-low[2])*.14 or points[i,2]>origin[2]):
            groups[0].add([i],1.,'REPLACE')
            continue
        if species in garden.ROOTED and (points[i,2]<low[2]+(high[2]-low[2])*.18 or
           (species=='TableCoral' and min(distances[i,1:])>(max(radius)*.115)**2)):
            groups[0].add([i],1.,'REPLACE')
            continue
        for k,weight in zip(bones,weights):
            groups[k].add([i],float(weight),'REPLACE')
    scene=bpy.context.scene
    scene.render.fps=24;scene.frame_start=1;scene.frame_end=frames+1
    for frame in range(1,frames+2,2):
        t=(frame-1)*math.tau/frames
        for name,_,__,axis,angle,phase,pulse in segments[1:]:
            p=rig.pose.bones[name]
            local=arm.bones[name].matrix_local.to_quaternion().inverted() @ Vector(axis)
            wave=math.sin(t+phase)
            p.rotation_quaternion=Quaternion(local,math.radians(angle)*wave)
            p.keyframe_insert(data_path='rotation_quaternion',frame=frame)
            if pulse:
                p.scale=(1,1+pulse*wave,1)
                p.keyframe_insert(data_path='scale',frame=frame)
    rig.animation_data.action.name='AN_'+species
    scene.frame_set(1)
    bpy.ops.object.select_all(action='DESELECT')
    rig.select_set(True);obj.select_set(True);bpy.context.view_layer.objects.active=rig
    target=life/species;target.mkdir(parents=True,exist_ok=True)
    bpy.context.preferences.filepaths.save_version=0
    idle=rig.animation_data.action
    idle.use_fake_user=True
    contact=None
    if species in garden.TOUCH or species in ('GiantReefOctopus','BellLimpet'):
        rig.animation_data.action=None
        for frame in range(1,34,2):
            for name,*_ in segments[1:]:
                p=rig.pose.bones[name]
                if species=='BellLimpet':axis,angle,scale=post.mantle_touch(name,(frame-1)/32)
                elif species=='GiantReefOctopus':axis,angle,scale=ocean.reach_pose(name,(frame-1)/32)
                else:axis,angle,scale=garden.contact_pose(species,name,(frame-1)/32)
                local=arm.bones[name].matrix_local.to_quaternion().inverted()@Vector(axis)
                p.rotation_quaternion=Quaternion(local,math.radians(angle));p.scale=scale
                p.keyframe_insert(data_path='rotation_quaternion',frame=frame);p.keyframe_insert(data_path='scale',frame=frame)
        contact=rig.animation_data.action;contact.name='AN_'+species+'_Touch';contact.use_fake_user=True
        rig.animation_data.action=idle
        for p in rig.pose.bones:p.scale=(1,1,1)
        scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(target/(species+'.blend')))
    # UE strips the FBX Armature node. Export in centimetres so stripping it
    # cannot remove a factor of 100 from the animation's root transform.
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    obj.data.transform(Matrix.Scale(100,4))
    arm.transform(Matrix.Scale(100,4))
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(target/('SK_'+species+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',add_leaf_bones=False,
        bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
        bake_anim_step=1,bake_anim_simplify_factor=0,mesh_smooth_type='FACE',path_mode='STRIP')
    if contact:
        rig.animation_data.action=contact;scene.frame_end=33;scene.frame_set(1)
        bpy.ops.export_scene.fbx(filepath=str(target/('AN_'+species+'_Touch.fbx')),use_selection=True,
            object_types={'ARMATURE'},axis_forward='-Y',axis_up='Z',add_leaf_bones=False,
            bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
            bake_anim_step=1,bake_anim_simplify_factor=0,path_mode='STRIP')
    report[species]=dict(bones=len(segments),seconds=frames/24,vertices=len(points),
        actions=[idle.name]+([contact.name] if contact else []),moving_bones=len(segments)-1,dimensions_cm=((high-low)*100).round(2).tolist())
manifest=life/'bindings.json'
previous=json.loads(manifest.read_text()) if manifest.exists() else {}
previous.update(report)
manifest.write_text(json.dumps(previous,indent=2),encoding='utf8')
