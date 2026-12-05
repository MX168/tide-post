from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
dst='/Game/TidePost/Optics';name='M_DeepWater'
m=L.load_asset(dst+'/'+name) if L.does_asset_exist(dst+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,dst,u.Material,u.MaterialFactoryNew())
m.set_editor_property('material_domain',u.MaterialDomain.MD_POST_PROCESS)
m.set_editor_property('blendable_location',u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
E.delete_all_material_expressions(m)
def node(n,x,y,**props):
    obj=E.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y)
    for k,v in props.items():obj.set_editor_property(k,v)
    return obj
shader=node('Custom',0,0,code=(root/'Art/Optics/DeepWater.hlsl').read_text(),output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
refs={'Source':(node('SceneTexture',-500,0,scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0),'Color'),'DepthCm':(node('SceneDepth',-500,150),''),'Sight':(node('CameraVectorWS',-500,300),''),'Clock':(node('Time',-500,450),'')}
refs['Mask']=(node('SceneTexture',-700,720,scene_texture_id=u.SceneTextureId.PPI_CUSTOM_STENCIL),'Color')
refs['EyePosition']=(node('CameraPositionWS',-630,990),'')
refs['SkinZ']=(node('SceneTexture',-700,880,scene_texture_id=u.SceneTextureId.PPI_CUSTOM_DEPTH),'Color')
pins=[]
for k in refs:
    p=u.CustomInput();p.set_editor_property('input_name',k);pins.append(p)
shader.set_editor_property('inputs',pins)
for k,(n,port) in refs.items():assert E.connect_material_expressions(n,port,shader,k)
assert E.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.save_loaded_asset(m,False)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
old={a.get_actor_label():a for a in actors.get_all_level_actors()}
label='Deep blue water optics'
a=old.get(label) or actors.spawn_actor_from_class(u.PostProcessVolume,u.Vector(),u.Rotator())
a.set_actor_label(label);a.set_folder_path('Tide Post/Reef light');a.set_editor_property('unbound',True)
a.add_or_update_blendable(m,1.)
key=old['Filtered daylight'].light_component
key.set_light_color(u.LinearColor(.40,.65,1,1))
key.set_intensity(2.5)
old['Submerged ambient reflections'].light_component.set_intensity(.74)
old['Courier rim'].light_component.set_intensity(310)
old['Courier rim'].light_component.set_light_color(u.LinearColor(.43,.67,1,1))
old['Brass instrument fill'].light_component.set_intensity(235)
old['Brass instrument fill'].light_component.set_light_color(u.LinearColor(.76,.83,.91,1))
old['Refracted surface light'].light_component.set_light_color(u.LinearColor(.49,.68,1,1))
lamp=old.get('Portside refracted key') or actors.spawn_actor_from_class(u.SpotLight,u.Vector(920,-680,960),u.Rotator(pitch=-57,yaw=-24))
lamp.set_actor_label('Portside refracted key');lamp.set_folder_path('Tide Post/Reef light')
spot=lamp.spot_light_component;spot.set_mobility(u.ComponentMobility.MOVABLE);spot.set_editor_property('intensity_units',u.LightUnits.LUMENS)
spot.set_intensity(8700);spot.set_inner_cone_angle(20);spot.set_outer_cone_angle(43);spot.set_attenuation_radius(2400)
spot.set_light_color(u.LinearColor(.57,.79,1,1));spot.set_cast_shadows(True)
spot.set_light_function_material(L.load_asset('/Game/UnderwaterShip/Materials/Light_Mat/MI_Caustics'))
assert level.save_current_level()
u.log('DEEP_WATER_READY')
