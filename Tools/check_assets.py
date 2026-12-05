import unreal as u,json
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary
anim=L.load_asset('/Game/TidePost/Fish/AN_MS03_Swim')
fish=L.load_asset('/Game/TidePost/Fish/SK_MS03')
fish_surfaces=[slot.material_interface.get_name() if slot.material_interface else None for slot in fish.materials]
assert set(fish_surfaces)=={'M_MS03_Body','M_MS03_Mouth','M_MS03_Gear'},fish_surfaces
opt=u.AnimPoseEvaluationOptions()
lib=u.AnimPoseExtensions
poses=[lib.get_anim_pose_at_frame(anim,i,opt) for i in (0,10,25,51)]
bones=list(map(str,lib.get_bone_names(poses[0])))
data={}
for b in bones:
    if b.startswith(('EYE','GEAR','JAW','TAIL','CAUDAL','LURE')):
        quats=[lib.get_bone_pose(p,b,u.AnimPoseSpaces.LOCAL).rotation for p in poses]
        delta=max(1-abs(sum(getattr(quats[0],k)*getattr(q,k) for k in 'xyzw')) for q in quats)
        data[b]=round(max(delta,0),6)
u.log('TIDE_ANIMATION_AUDIT '+str(data))
meshes={}
for n in ('ClockSnail','EchoBell','ProofCrab','PaperRay','Stamp'):
    m=L.load_asset('/Game/TidePost/Tripo/'+n+'/SM_TP_'+n);mat=m.get_material(0).get_path_name()
    assert '/Tripo/' in mat,mat
    bb=m.get_bounding_box();sz=bb.max-bb.min;meshes[n]={'ue_size_cm':[round(v,2) for v in [sz.x,sz.y,sz.z]],'material':mat}
assert len([b for b,d in data.items() if b.startswith('GEAR') and d>.002])==10
assert len([b for b,d in data.items() if b.startswith('EYE') and d>.0001])==2
assert data['JAW_lower']>.0001 and data['CAUDAL']>.001
(root/'Docs'/'asset-audit.json').write_text(json.dumps({'frames_sampled':[0,10,25,51],'loop_seconds':anim.get_play_length(),'bone_count_with_fbx_root':len(bones),'local_rotation_deltas':data,'fish_materials':fish_surfaces,'environment':'original Ship sublevel component layout','Tripo':meshes},indent=2),encoding='utf8')
u.log('TIDE_ASSETS_PASS')



