"""Calibrate the far landmark and local relief to the fixed exposure of the dive, including handheld VR."""
from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));art=r/'Art/OffshoreAbbey'
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;A=u.AssetToolsHelpers.get_asset_tools();root='/Game/TidePost/OffshoreAbbey'
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
def node(m,kind,x,y,**props):
 n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
 for key,v in props.items():n.set_editor_property(key,v)
 return n
def make(name,code,items):
 path=root+'/'+name;m=L.load_asset(path) if L.does_asset_exist(path) else A.create_asset(name,root,u.Material,u.MaterialFactoryNew())
 m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('two_sided',True);E.delete_all_material_expressions(m)
 refs={'P':node(m,'WorldPosition',-810,0),'G':node(m,'VertexNormalWS',-810,120),'UV':node(m,'TextureCoordinate',-810,220),'Clock':node(m,'Time',-810,340),'Occ':node(m,'VertexColor',-810,450)}
 for i,(arg,t,samp) in enumerate(items):
  obj=L.load_asset(t);assert obj,t;refs[arg]=node(m,'TextureObject',-810,610+100*i,texture=obj,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+samp))
 ex=node(m,'Custom',-184,0,description='Calibrated offshore radiance',code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
 pins=[]
 for k in refs:
  v=u.CustomInput();v.set_editor_property('input_name',k);pins.append(v)
 ex.set_editor_property('inputs',pins)
 for k,v in refs.items():assert E.connect_material_expressions(v,'',ex,k)
 assert E.connect_material_property(ex,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert L.save_loaded_asset(m,False);return m
base='/Game/TidePost/Tripo/SaltAbbey/T_SaltAbbey_'
island=make('M_WeatheredAbbey','''
float3 stone=Texture2DSample(BC,BCSampler,UV).rgb;
float3 nmap=Texture2DSample(Nm,NmSampler,UV).rgb;
float3 orm=Texture2DSample(Pack,PackSampler,UV).rgb;
float3 normal=normalize(G+float3(nmap.rg-.5,0.)*.22);
float key=saturate(dot(normal,normalize(float3(-.72,-.42,.72))));
float bounce=.10+.11*saturate(normal.z*.5+.5);
float3 shade=stone*(bounce+key*.46)*lerp(.64,1.,orm.r);
float wet=1.-smoothstep(1503.,1552.,P.z);
float film=.5+.5*cos(P.y*.014+Clock*.48+1.7*sin(P.x*.009-Clock*.37));
float3 dry=shade*float3(.90,.93,.94)+float3(.015,.026,.034);
float3 sea=shade*float3(.25,.50,.61)+float3(.013,.036,.047)+stone*(wet*key*.055*film);
return lerp(dry,sea,wet);''',[('BC',base+'BC','COLOR'),('Nm',base+'N','NORMAL'),('Pack',base+'ORM','MASKS')])
cave=make('M_SoundingRockLining','''
float2 a=P.xy*.011,b=float2(P.y+.23*P.x,P.z)*.012;
float top=saturate(abs(G.z));
float3 rock=lerp(Texture2DSample(BC,BCSampler,b).rgb,Texture2DSample(BC,BCSampler,a).rgb,top);
float2 bump=Texture2DSample(Nm,NmSampler,lerp(b,a,top)).rg-.5;
float3 n=normalize(G+float3(bump*.47,0));float key=.22+.78*saturate(dot(n,normalize(float3(-.45,-.53,.78))));
float stratum=.77+.23*cos(P.z*.095+sin(P.x*.011)*1.8+cos(P.y*.016));
float cavity=saturate(Occ.r);
float3 wall=(float3(.025,.050,.057)+rock*float3(.15,.22,.225))*key*stratum;
return lerp(float3(.0022,.0055,.009),wall,pow(cavity,.82));''',[('BC','/Game/UnderwaterShip/Textures/Environment/T_Rock_B','COLOR'),('Nm','/Game/UnderwaterShip/Textures/Environment/T_Rock_N','NORMAL')])
src=L.load_asset('/Engine/EngineMaterials/Widget3DPassThrough_Translucent')
while isinstance(src,u.MaterialInstance):src=src.parent
dst=root+'/M_ObservationGlass';glass=L.load_asset(dst) if L.does_asset_exist(dst) else L.duplicate_asset(src.get_path_name().split('.')[0],dst)
glass.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT);glass.set_editor_property('disable_depth_test',True);glass.set_editor_property('two_sided',True);assert L.save_loaded_asset(glass,False)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
t=u.AssetImportTask();t.filename=str(art/'Models/SM_SoundingHollow.fbx');t.destination_path=root;t.automated=True;t.save=True;t.replace_existing=True
opts=u.FbxImportUI();opts.automated_import_should_detect_type=False;opts.import_as_skeletal=False;opts.import_mesh=True;opts.import_textures=False;opts.import_materials=False;opts.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
opts.static_mesh_import_data.vertex_color_import_option=u.VertexColorImportOption.REPLACE;t.options=opts;t.factory=u.FbxFactory();A.import_asset_tasks([t])
hollow=L.load_asset(root+'/SM_SoundingHollow');hollow.set_material(0,cave);assert L.save_loaded_asset(hollow,False)
for obj in actors.get_all_level_actors():
 label=obj.get_actor_label()
 if label=='Salt Abbey at the waterline' or label.startswith('Detached skerry '):obj.static_mesh_component.set_material(0,island)
 elif label=='Hollow under the sounding line':
  obj.set_actor_location_and_rotation(u.Vector(1855,1830,330),u.Rotator(pitch=8,yaw=18),False,True);obj.set_actor_scale3d(u.Vector(1.10,1.04,.52));obj.static_mesh_component.set_material(0,cave)
 elif label in ('Den reflected daylight','Salt Abbey cold skylight','Cold rim of the sounding hollow'):
  obj.spot_light_component.set_intensity({'Den reflected daylight':850,'Salt Abbey cold skylight':1250,'Cold rim of the sounding hollow':420}[label])
assert level.save_current_level()
u.log('TIDE_OFFSHORE_EXPOSURE_READY')