"""Install the image-generated relics, route discoveries, ripple lighting and sound in Harbour."""
from pathlib import Path
import json,math,runpy,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
asset=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
names=['WatchLedger','DispatchBag','PocketCompass']
prepared=root/'Art/Relics/Prepared'
if (prepared/'WritingDesk/SM_TP_WritingDesk.fbx').exists():names.append('WritingDesk')
def needs_import(name):
    package=root/('Content/TidePost/Tripo/'+name+'/SM_TP_'+name+'.uasset')
    return not package.exists() or package.stat().st_mtime<max(p.stat().st_mtime for p in (prepared/name).iterdir())
changed=[n for n in names if needs_import(n)]
if changed:runpy.run_path(str(root/'Tools/import_tripo.py'),init_globals={'prepared_dir':prepared,'only_species':changed})
runpy.run_path(str(root/'Tools/apply_water_moon.py'))
meshes={}
records={}
sm_editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
for name in names:
    mesh=asset.load_asset('/Game/TidePost/Tripo/'+name+'/SM_TP_'+name)
    opts=u.StaticMeshReductionOptions()
    opts.auto_compute_lod_screen_size=False
    opts.reduction_settings=[u.StaticMeshReductionSettings(percent_triangles=ratio,screen_size=ss) for ratio,ss in [(1.,1.),(.40,.17),(.12,.06)]]
    if sm_editor.get_lod_count(mesh)!=3:sm_editor.set_lods(mesh,opts)
    assert sm_editor.get_lod_count(mesh)==3
    assert asset.save_loaded_asset(mesh,False)
    meshes[name]=mesh
    triangles=[]
    for lod in range(mesh.get_num_lods()):
        triangles.append(sum(len(u.ProceduralMeshLibrary.get_section_from_static_mesh(mesh,lod,i)[1])//3 for i in range(mesh.get_num_sections(lod))))
    assert triangles[0]>triangles[1]>triangles[2]>0,triangles
    records[name]={'lod_count':3,'lod_triangles':triangles}
for name in ['Gurgle1','Gurgle2','Gurgle3','OpenWater']:
    task=u.AssetImportTask();task.filename=str(root/'Art'/('S_TP_'+name+'.wav'));task.destination_path='/Game/TidePost/Audio';task.automated=True;task.replace_existing=True;task.save=True;tools.import_asset_tasks([task])
    sound=asset.load_asset('/Game/TidePost/Audio/S_TP_'+name);assert sound
    sound.set_editor_property('looping',name=='OpenWater');assert asset.save_loaded_asset(sound,False)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
old={a.get_actor_label():a for a in actors.get_all_level_actors()}
rack=old['NQ Dead letter pigeonholes'];rack.set_actor_rotation(u.Rotator(yaw=104),False)
old['NQ Mail pool'].light_component.set_intensity(40)
old['NQ Chart lamp'].light_component.set_intensity(48)
rot=math.radians(-76)
def ship(x,y,z):return u.Vector(1550+math.cos(rot)*x-math.sin(rot)*y,-920+math.sin(rot)*x+math.cos(rot)*y,z)
def fit(a,name,pos,yaw,max_height):
    mesh=meshes[name];bb=mesh.get_bounding_box();size=bb.max-bb.min;scale_z=min(1.,max_height/size.z)
    a.static_mesh_component.set_static_mesh(mesh);a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    a.set_actor_rotation(u.Rotator(yaw=yaw+(90 if size.x>size.y and name!='PocketCompass' else 0)),False)
    a.set_actor_scale3d(u.Vector(1,1,scale_z));a.set_actor_location(pos-u.Vector(0,0,bb.min.z*scale_z),False,True)
    records[name]['placed_height_cm']=round(size.z*scale_z,2)
fit(old['NQ Mailroom ledger'],'WatchLedger',ship(-204,-170,81.8),-76,7.8)
fit(old['NQ Mailbag seven and shell button'],'DispatchBag',ship(748,88,26.1),-76,13.7)
compass=old.get('NQ Keepsake compass') or actors.spawn_actor_from_class(u.StaticMeshActor,ship(653,-112,222),u.Rotator())
compass.set_actor_label('NQ Keepsake compass');compass.set_folder_path('Tide Post/Nanqi cabins')
compass.tags=['WreckInvestigation','CaseCompass']
vertices=u.ProceduralMeshLibrary.get_section_from_static_mesh(meshes['PocketCompass'],0,0)[0]
z0=min(v.z for v in vertices);height=max(v.z for v in vertices)-z0
def centre(group):return complex(sum(v.x for v in group),sum(v.y for v in group))/len(group)
front=centre([v for v in vertices if v.z<z0+.27*height])-centre([v for v in vertices if v.z>z0+.68*height])
viewer=ship(567,-72,246)-ship(653,-112,221.2)
yaw=math.degrees(math.atan2(viewer.y,viewer.x)-math.atan2(front.imag,front.real))
fit(compass,'PocketCompass',ship(653,-112,221.2),yaw,18)
records['PocketCompass']['face_yaw']=round(yaw,2)
if 'WritingDesk' in names:
    mesh=meshes['WritingDesk'];bb=mesh.get_bounding_box();d=bb.max-bb.min
    for label,pos,w,h,top in [('Mail',(-204,-170,39.8),102,57,41.8),('Chart',(626,-123,180.5),88,55,40.6)]:
        # Retain the original table's solid contact and the item hit regions.
        original=old['NQ '+label+' desk'];original.static_mesh_component.set_visibility(False);original.set_actor_hidden_in_game(True)
        title='NQ '+label+' carved desk';table=old.get(title) or actors.spawn_actor_from_class(u.StaticMeshActor,ship(*pos),u.Rotator())
        table.set_actor_label(title);table.set_folder_path('Tide Post/Nanqi cabins');table.tags=['WreckInvestigation']
        table.static_mesh_component.set_static_mesh(mesh);table.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        wide_x=d.x>=d.y
        table.set_actor_scale3d(u.Vector((w if wide_x else h)/d.x,(h if wide_x else w)/d.y,top/d.z))
        table.set_actor_rotation(u.Rotator(yaw=-76+(0 if wide_x else 90)),False);table.set_actor_location(ship(*pos),False,True)
bottle=old['NQ Watch belongings 1'];bottle.tags=['WreckInvestigation','CaseBottle']
original_z=bottle.get_actor_location().z
bottle.set_actor_location(ship(-176,-152,original_z),False,True)
# Moving wave interference projected in world coordinates by the two existing refracted lights.
path='/Game/TidePost/Optics/M_ShallowCaustic';edit=u.MaterialEditingLibrary
mat=asset.load_asset(path) if asset.does_asset_exist(path) else tools.create_asset('M_ShallowCaustic','/Game/TidePost/Optics',u.Material,u.MaterialFactoryNew())
mat.set_editor_property('material_domain',u.MaterialDomain.MD_LIGHT_FUNCTION);edit.delete_all_material_expressions(mat)
shader=edit.create_material_expression(mat,u.MaterialExpressionCustom,-100,0);shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
pins=[]
for n,kind,y in [('P',u.MaterialExpressionWorldPosition,-110),('T',u.MaterialExpressionTime,100)]:
    p=u.CustomInput();p.set_editor_property('input_name',n);pins.append(p)
shader.set_editor_property('inputs',pins)
for n,kind,y in [('P',u.MaterialExpressionWorldPosition,-110),('T',u.MaterialExpressionTime,100)]:
    src=edit.create_material_expression(mat,kind,-390,y);assert edit.connect_material_expressions(src,'',shader,n)
shader.set_editor_property('code',"""float2 p=(P.xy+float2(.19,-.12)*P.z)*.032;
float2 warp=p+.82*float2(sin(p.y*.87+T*.36),cos(p.x*.77-T*.28));
float a=sin(dot(warp,float2(.86,.49))+T*.47);
float b=sin(dot(warp,float2(-.53,.91))-T*.39);
float w=max(.13,min(.42,.12+fwidth(a-b)));
float crest=1.-smoothstep(0.,w,abs(a-b));
float fade=1.-smoothstep(.22,.65,max(fwidth(a),fwidth(b)));
return .34+.62*crest*fade;""")
assert edit.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR);assert asset.save_loaded_asset(mat,False)
for label in ('Portside refracted key','Outer Reef surface caustics'):old[label].light_component.set_light_function_material(mat)
assert level.save_current_level()
(root/'Art/Relics/scene_measurements.json').write_text(json.dumps(records,indent=2),encoding='utf8')
u.log('DIVE_RELICS_INSTALLED '+str(records))

