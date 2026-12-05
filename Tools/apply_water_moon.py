"""Edit the pre-existing water material without loading or saving the Harbour map."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools();base='/Game/TidePost/Optics';L.make_directory(base)
def ingest(path):
    dest=base+'/'+path.stem
    if L.does_asset_exist(dest):return L.load_asset(dest)
    t=u.AssetImportTask();t.filename=str(path);t.destination_path=base;t.save=True;t.automated=True;tools.import_asset_tasks([t]);return L.load_asset(dest)
maps={k:ingest(root/'Art/Optics'/v) for k,v in [('MoonMap','T_LunarAlbedo.jpg'),('Relief','T_LunarRelief.jpg'),('SceneProbe','T_WaterReflection.hdr')]}
maps['Relief'].set_editor_property('srgb',False);L.save_loaded_asset(maps['Relief'],False)
maps['Ripple']=L.load_asset('/Game/UnderwaterShip/Textures/Environment/T_Water_N')
maps['WaterSky']=L.load_asset('/Game/TidePost/Surfaces/T_SubmergedLight')
assert all(maps.values()),maps
mat=L.load_asset('/Game/TidePost/Surfaces/M_SubmergedHorizon')
E.delete_all_material_expressions(mat)
def node(cls,x,y,**props):
    nd=E.create_material_expression(mat,getattr(u,'MaterialExpression'+cls),x,y)
    for k,v in props.items():nd.set_editor_property(k,v)
    return nd
inputs={'ToEye':node('CameraVectorWS',-580,-550),'EyePosition':node('CameraPositionWS',-580,-390),'TimeSec':node('Time',-580,-250),'WaterHeight':node('ScalarParameter',-580,-110,parameter_name='WaterHeightCm',default_value=1510.),'Wash':node('VectorParameter',-580,60,parameter_name='Wash',default_value=u.LinearColor(1,1,1,1))}
for i,(k,t) in enumerate(maps.items()):
    st=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if t.compression_settings==u.TextureCompressionSettings.TC_NORMALMAP else u.MaterialSamplerType.SAMPLERTYPE_COLOR if t.srgb else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    inputs[k]=node('TextureObjectParameter',-710,270+i*210,parameter_name=k,texture=t,sampler_type=st)
shader=node('Custom',-120,100,description='Submerged water interface and lunar disc',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code=(root/'Art/Optics/WaterMoon.hlsl').read_text('utf8'))
pins=[]
for k in inputs:
    pin=u.CustomInput();pin.set_editor_property('input_name',k);pins.append(pin)
shader.set_editor_property('inputs',pins)
for k,v in inputs.items():assert E.connect_material_expressions(v,'',shader,k),k
assert E.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.save_loaded_asset(mat,False)
u.log('TIDE_OPTICS_READY')

