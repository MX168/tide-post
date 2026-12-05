"""Deliver standalone skinned glTFs; verify bone coverage, bind pose, cycles and foot attachment."""
from pathlib import Path
import json,struct,sys,bpy,numpy as np
r=Path(sys.argv[sys.argv.index('--')+1]);sys.path.insert(0,str(r/'Tools'));import garden_skeleton as garden
import pelagic_skeleton as ocean
is_pelagic='Pelagic' in sys.argv[sys.argv.index('--')+2:]
import post_route_skeleton as post
is_route='PostRoute' in sys.argv[sys.argv.index('--')+2:]
cycles=post.CYCLES if is_route else ocean.CYCLES if is_pelagic else garden.CYCLES
out=r/('Art/PostRoute/Animated' if is_route else 'Art/Pelagic/Animated' if is_pelagic else 'Art/ReefGarden/Animated');out.mkdir(exist_ok=True)
result={}
for name in cycles:
    root=r/'Art/Life'/name;bpy.ops.wm.open_mainfile(filepath=str(root/(name+'.blend')))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    scene=bpy.context.scene;obj=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
    def pose(frame):
        scene.frame_set(frame);m=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
        return np.array([tuple(m.matrix_world@v.co) for v in m.data.vertices])
    a=pose(1);b=pose(1+cycles[name]//4);c=pose(1+cycles[name])
    change=np.linalg.norm(a-b,axis=1)*100;seam=np.linalg.norm(a-c,axis=1).max()*100
    root_id=mesh.vertex_groups.get('Body').index
    weights=np.array([sum(g.weight for g in v.groups) for v in mesh.data.vertices])
    assert np.max(np.abs(weights-1))<.003 and change.max()>.001 and seam<.011,(name,change.max(),seam)
    if name in garden.ROOTED or name=='BellLimpet':
        base=a[:,2]<a[:,2].min()+np.ptp(a[:,2])*.1;assert change[base].max()<.01,(name,change[base].max())
    scene.frame_set(1);target=out/(name+'.glb')
    bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',export_animations=True,
        export_skins=True,export_animation_mode='ACTIONS',export_all_influences=False,
        export_force_sampling=True,export_frame_range=False,export_cameras=False,export_lights=False)
    binary=target.read_bytes();size=struct.unpack_from('<I',binary,12)[0]
    data=json.loads(binary[20:20+size]);assert len(data['skins'])==1
    clips=[x['name'] for x in data['animations']]
    assert 'AN_'+name in clips and ((name not in garden.TOUCH and name not in ('GiantReefOctopus','BellLimpet')) or 'AN_'+name+'_Touch' in clips),(name,clips)
    prim=data['meshes'][0]['primitives'][0];assert {'JOINTS_0','WEIGHTS_0'}<=set(prim['attributes'])
    result[name]=dict(bones=len(rig.data.bones),actions=clips,period_s=cycles[name]/24,
        max_cycle_deformation_cm=round(float(change.max()),4),max_loop_seam_cm=round(float(seam),5),
        fixed_colony_base=name in garden.ROOTED or name=='BellLimpet',max_weight_error=round(float(np.max(np.abs(weights-1))),8),
        triangle_count=sum(data['accessors'][p['indices']]['count']//3 for p in data['meshes'][0]['primitives']))
(out/'checked.json').write_text(json.dumps(result,indent=2),'utf8')
