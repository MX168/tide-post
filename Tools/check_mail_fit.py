"""Read vertices from the installed level, test seven envelopes against their individual cell, in cm."""
from pathlib import Path
import json,unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));level=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
rack=next(a for a in actors if a.actor_has_tag('NQMailCase'));t=rack.get_actor_transform()
mesh_cache={}
def case_points(a):
 c=a.static_mesh_component;m=c.static_mesh;key=m.get_path_name()
 if key not in mesh_cache:
  mesh_cache[key]=[v for i in range(m.get_num_sections(0)) for v in u.ProceduralMeshLibrary.get_section_from_static_mesh(m,0,i)[0]]
 wt=c.get_world_transform()
 return [t.inverse_transform_location(wt.transform_location(v)) for v in mesh_cache[key]]
out=[]
for a in sorted([a for a in actors if a.actor_has_tag('NQMailPacket')],key=lambda a:a.get_actor_label()):
 v=case_points(a);x=t.inverse_transform_location(a.get_actor_location());row=min(range(3),key=lambda i:abs(x.z-(4.275,22.925,41.975)[i]))
 col=min(range(3),key=lambda i:abs(x.x-(-26.65,0,26.65)[i]));low,high=[(-38.7,-14.03),(-12.67,12.67),(14.03,38.7)][col]
 floor=(4.275,22.925,41.975)[row];roof=(21.275,40.325,59.675)[row]
 margins=dict(left=min(k.x for k in v)-low,right=high-max(k.x for k in v),back=11.425-max(k.y for k in v),front=min(k.y for k in v)+13.5,overhead=roof-max(k.z for k in v),on_shelf=min(k.z for k in v)-floor)
 assert abs(margins['on_shelf'])<.055 and all(v>.05 for k,v in margins.items() if k!='on_shelf'),(a.get_actor_label(),margins)
 out.append(dict(label=a.get_actor_label(),mesh=a.static_mesh_component.static_mesh.get_name(),row=row+1,column_from_player=3-col,margins_cm={k:round(v,3) for k,v in margins.items()}))
all_rack=case_points(rack);desk=next(a for a in actors if a.actor_has_tag('NQMailDeskContact'))
gap=min(p.y for p in case_points(desk))-max(p.y for p in all_rack)
water=[a for a in actors if a.get_actor_label()=='Water column' or a.get_actor_label().startswith('Water shaft ')]
assert len(water)==7 and all(a.static_mesh_component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION for a in water)
assert len(out)==7 and len({(row['row'],row['column_from_player'])for row in out})==7 and gap>5
(r/'Art/Mailroom/fit_validation.json').write_text(json.dumps({'passed':True,'seven_independent_occupied_cells':out,'table_gap_cm_using_vertices':round(gap,3),'nonphysical_water_effects':len(water)},indent=2),'utf8')
u.log('MAIL_FIT_PASSED '+str(gap))
