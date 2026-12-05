"""Place the original abbey, companion skerries and the optional sounding station in Harbour."""
from pathlib import Path
import runpy,unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));art=r/'Art/OffshoreAbbey'
lib=u.EditorAssetLibrary;assets=u.AssetToolsHelpers.get_asset_tools();em=u.MaterialEditingLibrary
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
folder='/Game/TidePost/OffshoreAbbey';lib.make_directory(folder)
runpy.run_path(str(r/'Tools/import_tripo.py'),init_globals={'prepared_dir':art/'Prepared','only_species':['SaltAbbey']})
def ingest(p,folder,fbx=False):
 t=u.AssetImportTask();t.filename=str(p);t.destination_path=folder;t.automated=True;t.save=True;t.replace_existing=True
 if fbx:
  o=u.FbxImportUI();o.automated_import_should_detect_type=False;o.import_mesh=True;o.import_as_skeletal=False;o.import_materials=False;o.import_textures=False;o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;t.factory=u.FbxFactory();t.options=o
 assets.import_asset_tasks([t]);obj=lib.load_asset(folder+'/'+p.stem);assert obj,p;return obj
for p in (art/'Audio').glob('*.wav'):ingest(p,'/Game/TidePost/Audio')
tex=ingest(art/'T_AbbeyReflection.png',folder);tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP);tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP);assert lib.save_loaded_asset(tex,False)
isle=lib.load_asset('/Game/TidePost/Tripo/SaltAbbey/SM_TP_SaltAbbey');stone=lib.load_asset('/Game/TidePost/Tripo/SaltAbbey/M_TP_SaltAbbey')
sk=ingest(art/'Models/SM_AbbeySkerry.fbx',folder,True);sk.set_material(0,stone);assert lib.save_loaded_asset(sk,False)
hollow=ingest(art/'Models/SM_SoundingHollow.fbx',folder,True)
def material(name,color,shine):
 dest=folder+'/'+name
 m=lib.load_asset(dest) if lib.does_asset_exist(dest) else assets.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
 m.set_editor_property('two_sided',True);em.delete_all_material_expressions(m)
 k=em.create_material_expression(m,u.MaterialExpressionConstant3Vector,-410,0);k.constant=u.LinearColor(*color,1)
 assert em.connect_material_property(k,'',u.MaterialProperty.MP_BASE_COLOR)
 s=em.create_material_expression(m,u.MaterialExpressionConstant,-180,200);s.r=shine;em.connect_material_property(s,'',u.MaterialProperty.MP_ROUGHNESS)
 if name=='M_SoundingSchist':
  wp=em.create_material_expression(m,u.MaterialExpressionWorldPosition,-820,370)
  ex=em.create_material_expression(m,u.MaterialExpressionCustom,-420,300);ex.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
  ex.set_editor_property('code','float rim=smoothstep(-310.,-40.,P.z); float bands=.6+.4*cos(P.z*.23+.8*sin(P.y*.019));return float3(.009,.033,.043)*rim*(.45+.55*bands);')
  pin=u.CustomInput();pin.set_editor_property('input_name','P');ex.set_editor_property('inputs',[pin]);em.connect_material_expressions(wp,'',ex,'P');em.connect_material_property(ex,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert lib.save_loaded_asset(m,False);return m
rock=material('M_SoundingSchist',(.068,.105,.109),.72);hollow.set_material(0,rock);assert lib.save_loaded_asset(hollow,False)
low=u.EditorStaticMeshLibrary
ses=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
for mesh,ratio in [(isle,.43),(sk,.53)]:
 settings=u.EditorScriptingMeshReductionOptions();settings.auto_compute_lod_screen_size=False
 entries=[]
 for fraction,screen in [(1.,1.),(ratio,.48),(.18,.16)]:
  opt=u.EditorScriptingMeshReductionSettings();opt.percent_triangles=fraction;opt.screen_size=screen;entries.append(opt)
 settings.reduction_settings=entries;count=ses.set_lods(mesh,settings);assert count>=3
 assert lib.save_loaded_asset(mesh,False)
placed={v.get_actor_label():v for v in actors.get_all_level_actors() if v.actor_has_tag('TideOffshoreAbbey')}
def put(label,mesh,pos,scale=(1,1,1),yaw=0,pitch=0,extra='',surface=None):
 obj=placed.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*pos),u.Rotator());obj.set_actor_label(label);obj.set_folder_path('Tide Post/Outer Sound')
 obj.tags=['TideOffshoreAbbey']+([extra] if extra else []);obj.set_actor_location_and_rotation(u.Vector(*pos),u.Rotator(pitch=pitch,yaw=yaw),False,True);obj.set_actor_scale3d(u.Vector(*scale))
 c=obj.static_mesh_component;c.set_static_mesh(mesh);c.set_collision_profile_name('NoCollision');c.set_cast_shadow(False)
 if surface:c.set_material(0,surface)
 return obj
put('Salt Abbey at the waterline',isle,(3350,1780,738),extra='TideAbbeyLandmark')
for i,(x,y,z,size,yaw) in enumerate([(2790,678,992,.32,-84),(3700,705,1044,.46,57),(3080,2820,974,.40,111),(3850,3260,1130,.32,43),(4280,1020,1070,.21,-78)]):put('Detached skerry '+str(i+1),sk,(x,y,z),(size,size*.90,size),yaw)
put('Hollow under the sounding line',hollow,(1855,1830,-71),(1.08,1.01,1.14),18,-19,'TideSoundingHollow')
rec=lib.load_asset('/Game/TidePost/Tripo/PocketCompass/SM_TP_PocketCompass')
put('Brass hydrophone pickup',rec,(154,106,101),(1.27,1.27,1.27),-34,9,'TideHydrophone')
coral=lib.load_asset('/Game/TidePost/Tripo/ScarletFan/SM_TP_ScarletFan');table=lib.load_asset('/Game/TidePost/Tripo/TableCoral/SM_TP_TableCoral')
for i,(x,y,z,s) in enumerate([(1480,1540,-109,1.26),(1568,1480,-107,.91),(1583,1510,-106,.61),(1655,1310,-128,1.05)]):put('Coral beside the old sounding line '+str(i+1),coral if i in (0,2) else table,(x,y,z),(s,s,s),i*43)
obj=placed.get('Salt Abbey cold skylight') or actors.spawn_actor_from_class(u.SpotLight,u.Vector(1760,1230,3410),u.Rotator())
obj.set_actor_label('Salt Abbey cold skylight');obj.set_folder_path('Tide Post/Outer Sound');obj.tags=['TideOffshoreAbbey'];obj.set_actor_rotation(u.Rotator(pitch=-43,yaw=19),True)
c=obj.spot_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_intensity(175000);c.set_light_color(u.LinearColor(.68,.83,.95,1));c.set_inner_cone_angle(20);c.set_outer_cone_angle(35);c.set_attenuation_radius(3200);c.set_cast_shadows(False)
assert level.save_current_level()
u.log('SALT_ABBEY_READY '+str(isle.get_bounding_box()))