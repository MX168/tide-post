"""Build three streamed interiors from the original transforms, validate each and keep interactive actors in Harbour."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
lev=u.get_editor_subsystem(u.LevelEditorSubsystem); actors=u.get_editor_subsystem(u.EditorActorSubsystem); L=u.EditorAssetLibrary
base='/Game/TidePost/Harbour';groups={'MailDressing':['Mail carved desk','Watch belongings 2','Salvaged 1','Salvaged 2','Mail pool'],'ChartDressing':['Chart carved desk','Watch belongings 3','Salvaged 3','Chart lamp'],'HoldDressing':['Mailbag seven and shell button','Salvaged 4','Salvaged 5','Cargo hatch']}
assert lev.load_level(base)
catalog={a.get_actor_label():a for a in actors.get_all_level_actors()}
descriptors={}
for group,labels in groups.items():
    records=[]
    for name in labels:
        label='NQ '+name
        if label not in catalog:continue
        a=catalog[label];light=isinstance(a,u.PointLight);record=dict(label=label,pos=a.get_actor_location(),scale=a.get_actor_scale3d(),rot=a.get_actor_rotation(),tags=list(a.tags),light=light)
        assert not any(str(tag).startswith('Case') for tag in a.tags)
        if light:
            c=a.point_light_component
            record.update(intensity=c.intensity,color=c.get_light_color(),radius=c.attenuation_radius,units=c.intensity_units,shadow=c.cast_shadows)
        else:
            c=a.static_mesh_component
            record.update(mesh=c.static_mesh.get_path_name(),mats=[c.get_material(i).get_path_name() for i in range(c.get_num_materials())],profile=c.get_collision_profile_name(),collision=c.get_collision_enabled(),shadow=c.cast_shadow)
        records.append(record)
    if records:assert len(records)==len(labels)
    descriptors[group]=records
for group,recs in descriptors.items():
    path='/Game/TidePost/Cabins/'+group
    if recs:
        if L.does_asset_exist(path):assert lev.load_level(path)
        else:assert lev.new_level(path,False)
        existing={a.get_actor_label():a for a in actors.get_all_level_actors()}
        for row in recs:
            a=existing.get(row['label'])
            if a is None:a=actors.spawn_actor_from_class(u.PointLight if row['light'] else u.StaticMeshActor,row['pos'],row['rot'])
            a.set_actor_label(row['label']);a.set_folder_path('Tide Post/Nanqi cabins');a.tags=row['tags'];a.set_actor_scale3d(row['scale'])
            if row['light']:
                c=a.point_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',row['units']);c.set_intensity(row['intensity']);c.set_light_color(row['color']);c.set_attenuation_radius(row['radius']);c.set_cast_shadows(row['shadow'])
            else:
                c=a.static_mesh_component;c.set_static_mesh(L.load_asset(row['mesh']))
                for i,m in enumerate(row['mats']):c.set_material(i,L.load_asset(m))
                c.set_collision_profile_name(row['profile']);c.set_collision_enabled(row['collision']);c.set_cast_shadow(row['shadow'])
        assert lev.save_current_level()
    assert lev.load_level(path)
    actual={a.get_actor_label():a for a in actors.get_all_level_actors()}
    assert all('NQ '+n in actual for n in groups[group])
assert lev.load_level(base)
keep={a.get_actor_label():a for a in actors.get_all_level_actors()}
for group,recs in descriptors.items():
    for row in recs:assert actors.destroy_actor(keep[row['label']])
assert lev.save_current_level()
u.log('CABIN_STREAMS_READY')
