"""Attach the water light transport to existing opaque receivers and the sky in Harbour.
Vendor materials remain available for reuse; only opted-in level components get the lit copies.
"""
from pathlib import Path
import json,unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));art=r/'Art/Optics'
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
lev=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
dst='/Game/TidePost/Optics';copies=dst+'/Receivers';L.make_directory(copies)
def ingest(name,mask):
 path=dst+'/'+name;task=u.AssetImportTask();task.filename=str(art/(name+'.png'));task.destination_path=dst;task.automated=True;task.save=True;task.replace_existing=True;tools.import_asset_tasks([task])
 t=L.load_asset(path);assert t
 t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if mask else u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
 t.set_editor_property('srgb',False);t.set_editor_property('never_stream',True);t.set_editor_property('filter',u.TextureFilter.TF_TRILINEAR if mask else u.TextureFilter.TF_BILINEAR)
 if not mask:t.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
 assert L.save_loaded_asset(t,False);return t
if globals().get('reef_receivers_only'):
 waves=L.load_asset(dst+'/T_SurfaceLensing');shadow=L.load_asset(dst+'/T_DownlightVisibility');assert waves and shadow
else:
 waves=ingest('T_SurfaceLensing',True);shadow=ingest('T_DownlightVisibility',False)
name='MPC_TideDaylight';path=dst+'/'+name
mpc=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dst,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
if not mpc.get_editor_property('vector_parameters'):
 v=u.CollectionVectorParameter();v.set_editor_property('parameter_name','Downwelling');v.set_editor_property('default_value',u.LinearColor(.42,.85,1,1))
 mpc.set_editor_property('vector_parameters',[v]);params=[]
 for key,value in [('Enabled',1.),('OpticalClock',-1.)]:
  v=u.CollectionScalarParameter();v.set_editor_property('parameter_name',key);v.set_editor_property('default_value',value);params.append(v)
 mpc.set_editor_property('scalar_parameters',params);assert L.save_loaded_asset(mpc,False)
P=u.MaterialProperty;em=P.MP_EMISSIVE_COLOR;base=P.MP_BASE_COLOR
def light_material(m,strength,sky=False):
 old=E.get_material_property_input_node(m,em)
 code=(art/'Downwelling.hlsl').read_text('utf8');surface=(art/'WaveSurface.hlsl').read_text('utf8')
 species=m.get_name().removeprefix('M_TP_')
 if species in reef_species:
  rooted=species in ('ScarletFan','CarnationCoral','TableCoral')
  coeff=(.50,.55,.62,.32) if rooted else (.38,.49,.57,.14) if species=='BlueNudibranch' else (.34,.48,.54,.47)
  fill=(art/'ReefIrradiance.hlsl').read_text('utf8')
  for k,v in zip(('GARDEN_R','GARDEN_G','GARDEN_B','GARDEN_STRENGTH'),coeff):fill=fill.replace(k,str(v))
  fill=fill.replace('WET_SPECULAR_SCALE',str(.055 if rooted else .80 if species in ('SilverGlassfish','YellowtailScad') else .27))
  marker='colour += Strength*direct*reflectance;'
  assert marker in code
  code=code.replace(marker,marker+'\n    '+fill)
 if old and old.get_editor_property('desc')=='Tide daylight sum':
  for v in E.get_inputs_for_material_expression(m,old):
   if isinstance(v,u.MaterialExpressionCustom):
    desc=v.get_editor_property('description')
    if desc in ('Under-surface wave crests','Refraction and participating water'):
     v.set_editor_property('code',surface if desc=='Under-surface wave crests' else code)
    elif m.get_name()=='M_LaminatedLimestone' and [str(pin.get_editor_property('input_name')) for pin in v.get_editor_property('inputs')]==['C']:
     v.set_editor_property('code','return C.rgb*float3(.028,.074,.105);')
  L.save_loaded_asset(m,False);return
 def node(kind,x,y,**props):
  n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def source(n,out=''):return (n,out)
 def collection(k,y):return source(node('CollectionParameter',-1050,y,collection=mpc,parameter_name=k))
 def custom(description,text,refs,y):
  s=node('Custom',-310,y,description=description,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code=text)
  pins=[]
  for key in refs:
   pin=u.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
  s.set_editor_property('inputs',pins)
  for key,(v,port) in refs.items():assert E.connect_material_expressions(v,port,s,key),(description,key,v)
  return s
 pig=E.get_material_property_input_node(m,base)
 pigment=source(pig,E.get_material_property_input_node_output_name(m,base)) if pig and not sky else source(node('Constant3Vector',-720,1760,constant=u.LinearColor(.07,.08,.08,1)))
 refs=dict(P=source(node('WorldPosition',-1110,980)),N=source(node('PixelNormalWS',-1100,1100)),Eye=source(node('CameraPositionWS',-1100,1200)),Clock=source(node('Time',-1100,1310)),
 OpticalClock=collection('OpticalClock',1430),Tint=collection('Downwelling',1550),Enabled=collection('Enabled',1660),
 Waves=source(node('TextureObject',-1040,1860,texture=waves,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)),
 Visibility=source(node('TextureObject',-1040,2050,texture=shadow,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)),
 Strength=source(node('Constant',-660,1550,r=strength)),Pigment=pigment)
 radiance=custom('Refraction and participating water',code,refs,970)
 out=node('Add',170,1010,desc='Tide daylight sum',const_a=0.)
 if sky:
  assert old
  inputs={k:refs[k] for k in ('Eye','Clock','OpticalClock','Tint','Enabled','Waves')}
  inputs['ViewToEye']=source(node('CameraVectorWS',-1180,2250));inputs['Original']=source(old,E.get_material_property_input_node_output_name(m,em))
  old=custom('Under-surface wave crests',surface,inputs,1440);org=''
 else:org=E.get_material_property_input_node_output_name(m,em) if old else ''
 if old:assert E.connect_material_expressions(old,org,out,'A')
 assert E.connect_material_expressions(radiance,'',out,'B');assert E.connect_material_property(out,'',em);assert L.save_loaded_asset(m,False)
native={'M_SubmergedHorizon':0.,'M_SoakedTimber':1.,'M_WeatheredBrass':.50,'M_SubmergedSand':1.8,'M_OuterSand':1.9,'M_LaminatedLimestone':1.35,'M_WaterloggedOak':.95,'M_TP_WritingDesk':.68,'M_NQ_QuarterSawnOak':.87,'M_NQ_EdgeGrain':.74,'M_NQ_WornBrass':.45,'M_NQ_OxidizedBrass':.38,'M_TP_MailPacket':.29,'M_TP_DispatchFolio':.34,'M_ReefElkhorn':1.05,'M_ReefPocillopora':1.05,'M_ReefFinger':1.05,'M_ReefTube':1.05}
for n in ['Fish','Starfish']:native['M_Reef'+n]=.82
for n in ['Body','Mouth','Gear']:native['M_MS03_'+n]=.75
for n in ['Cuttlefish','SeaTurtle','ProofCrab','PaperRay','ScarletFan','CarnationCoral','TableCoral','ReefLionfish','LyretailAnthias','BlueNudibranch','SilverGlassfish','BlueGreenChromis','LongfinBannerfish','YellowtailScad','SpottedReefGoby']:native['M_TP_'+n]=.82
native['M_ReefButtress']=1.25
reef_species=set(json.loads((r/'Art/ReefGarden/provenance.json').read_text('utf8')))
if (r/'Art/Pelagic/provenance.json').exists():
 reef_species.update(json.loads((r/'Art/Pelagic/provenance.json').read_text('utf8')))
 for n in reef_species:native['M_TP_'+n]=.82
if globals().get('reef_receivers_only'):
 for n in globals().get('reef_selected',reef_species):light_material(L.load_asset('/Game/TidePost/Tripo/'+n+'/M_TP_'+n),.82)
 u.log('REEF_SKY_IRRADIANCE_READY')
else:
 applied=[]
 for asset in L.list_assets('/Game/TidePost',recursive=True,include_folder=False):
  n=asset.split('.')[-1]
  if n in native:
   light_material(L.load_asset(asset),native[n],n=='M_SubmergedHorizon');applied.append(n)
 cache={}
 def receiver(m):
  if not m:return None
  path=m.get_path_name().split('.')[0]
  if path.startswith(copies+'/'):
   root=m
   while isinstance(root,u.MaterialInstance):root=root.parent
   if root.get_path_name() not in cache:light_material(root,1.);cache[root.get_path_name()]=root
   return m
  if not path.startswith('/Game/UnderwaterShip/Materials/'):return None
  if path in cache:return cache[path]
  name='DL_'+m.get_name();target=copies+'/'+name
  new=L.load_asset(target) if L.does_asset_exist(target) else L.duplicate_asset(path,target)
  assert new
  if isinstance(m,u.MaterialInstance):
   parent=receiver(m.parent);assert parent
   E.set_material_instance_parent(new,parent);L.save_loaded_asset(new,False)
  elif isinstance(m,u.Material):light_material(new,1.)
  else:return None
  cache[path]=new;return new
 actor_count=0
 for place in ['Harbour','Cabins/MailDressing','Cabins/ChartDressing','Cabins/HoldDressing']:
  dest='/Game/TidePost/'+place;world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
  if not world or world.get_path_name().split('.')[0]!=dest:assert lev.load_level(dest)
  for a in actors.get_all_level_actors():
   if a.get_path_name().split(':')[0].split('.')[0]!=dest:continue
   n=a.get_actor_label()
   if n=='Filtered daylight':
    a.set_actor_rotation(u.Rotator(pitch=-47.39,yaw=90),False);continue
   if not isinstance(a,u.StaticMeshActor):continue
   if n.startswith('Water shaft '):
    # Single optical integration in the actual visible surface now replaces the six faint proxy cylinders.
    a.static_mesh_component.set_visibility(False);a.set_actor_hidden_in_game(True);continue
   c=a.static_mesh_component
   if not c.is_visible() or not c.static_mesh:continue
   touched=False
   for i,old in enumerate(c.get_materials()):
    new=receiver(old)
    if new and new!=old:c.set_material(i,new);touched=True
   actor_count+=int(touched)
  assert lev.save_current_level()
 (art/'downlight_install.json').write_text(json.dumps({'native_receivers':sorted(applied),'sun_to_surface_slope':[0.,-.92],'water_height_cm':1510.},indent=2),'utf8')
 u.log('DOWNLIGHT_INSTALLED '+str(len(applied))+' '+str(actor_count))
