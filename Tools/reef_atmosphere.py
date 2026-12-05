"""Photometric edits to existing lights plus six finite, depth-clipped water shafts."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
named={a.get_actor_label():a for a in all_actors}
for label,intensity in [('Filtered daylight',2.65),('Submerged ambient reflections',.83),('Refracted surface light',5300),('Courier rim',620),('Brass instrument fill',390)]:
    light=named[label].light_component
    light.set_intensity(intensity)
projector=named['Refracted surface light'].spot_light_component
projector.set_attenuation_radius(2000);projector.set_outer_cone_angle(52)
base='/Game/TidePost/Optics';name='M_WaterShaft'
mat=L.load_asset(base+'/'+name) if L.does_asset_exist(base+'/'+name) else tools.create_asset(name,base,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property('two_sided',True);mat.set_editor_property('disable_depth_test',True)
E.delete_all_material_expressions(mat)
def node(kind,x,y,**attrs):
    n=E.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in attrs.items():n.set_editor_property(k,v)
    return n
shader=node('Custom',-110,0,code=(root/'Art/Optics/Shaft.hlsl').read_text(),output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
inputs={'Surface':'WorldPosition','Eye':'CameraPositionWS','Center':'ObjectPositionWS','Axis':'ObjectOrientation','Face':'TwoSidedSign','SceneZ':'SceneDepth','SurfZ':'PixelDepth','Clock':'Time'}
pins=[]
for k in inputs:
    p=u.CustomInput();p.set_editor_property('input_name',k);pins.append(p)
shader.set_editor_property('inputs',pins)
for i,(k,kind) in enumerate(inputs.items()):assert E.connect_material_expressions(node(kind,-520,i*140),'',shader,k)
assert E.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert E.connect_material_property(node('Constant',-120,360,r=1),'',u.MaterialProperty.MP_OPACITY)
assert L.save_loaded_asset(mat,False)
cylinder=L.load_asset('/Engine/BasicShapes/Cylinder')
for i,(x,y,z) in enumerate([(630,-398,345),(982,-655,390),(1040,-193,360),(765,476,365),(1260,720,420),(1495,278,382)]):
    label='Water shaft %02d'%i
    beam=named.get(label)
    if not beam:
        beam=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(x,y,z),u.Rotator(pitch=-17,roll=22))
        beam.set_actor_label(label);beam.set_folder_path('Tide Post/Reef light')
    c=beam.static_mesh_component;c.set_static_mesh(cylinder);c.set_material(0,mat)
    c.set_cast_shadow(False);c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    beam.set_actor_scale3d(u.Vector(1.8,1.8,12))
assert level.save_current_level()
u.log('REEF_ATMOSPHERE_COMPLETE')
