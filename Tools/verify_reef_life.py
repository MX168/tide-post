from pathlib import Path
import json, unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
report=json.loads((root/'Art/Life/bindings.json').read_text())
L=u.EditorAssetLibrary;P=u.AnimPoseExtensions
for name,s in report.items():
    path='/Game/TidePost/Life/'+name+'/'
    mesh=L.load_asset(path+'SK_'+name);anim=L.load_asset(path+'AN_'+name)
    assert anim.get_editor_property('skeleton')==mesh.get_editor_property('skeleton')
    s['ue_duration_s']=round(anim.get_play_length(),3)
    assert abs(s['ue_duration_s']-s['seconds'])<.06
    poses=[P.get_anim_pose_at_time(anim,t*anim.get_play_length(),u.AnimPoseEvaluationOptions()) for t in (0,.21,.47,.73,1)]
    bones=list(map(str,P.get_bone_names(poses[0])))
    def extent(transforms):
        return max(max(getattr(t.translation,k) for t in transforms)-min(getattr(t.translation,k) for t in transforms) for k in 'xyz')
    baseline=extent([P.get_ref_bone_pose(poses[0],b,u.AnimPoseSpaces.WORLD) for b in bones])
    posed=[extent([P.get_bone_pose(p,b,u.AnimPoseSpaces.WORLD) for b in bones])/baseline for p in poses]
    assert all(.70<r<1.30 for r in posed),(name,'animated size vs bind',posed)
    s['posed_to_bind_span']=[round(r,4) for r in posed]
    moved=[]
    for b in bones:
        q=[P.get_bone_pose(p,b,u.AnimPoseSpaces.LOCAL).rotation for p in poses]
        delta=lambda a,h: 1-abs(sum(getattr(a,k)*getattr(h,k) for k in 'xyzw'))
        assert delta(q[0],q[-1])<.001,(name,b,'seam')
        if max(delta(q[0],t) for t in q)>.00015:moved.append(b)
    assert len(moved)>=3,(name,moved)
    s['animated_joints']=moved
    s['material']=[v.material_interface.get_path_name() for v in mesh.materials]
    box=mesh.get_bounds().box_extent
    s['ue_dimensions_cm']=[round(2*x,2) for x in (box.x,box.y,box.z)]
    assert .77<max(s['ue_dimensions_cm'])/max(s['dimensions_cm'])<1.24
(root/'Docs/reef-audit.json').write_text(json.dumps(report,indent=2),encoding='utf8')
u.log('REEF_ANIMATION_PASS')
