import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();ed=u.MaterialEditingLibrary
base='/Game/TidePost/Records';L.make_directory(base)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def ingest(p,opts=None):
    if L.does_asset_exist(base+'/'+p.stem):return L.load_asset(base+'/'+p.stem)
    t=u.AssetImportTask();t.filename=str(p);t.destination_path=base;t.automated=True;t.save=True
    if opts:t.factory=u.FbxFactory();t.options=opts
    tools.import_asset_tasks([t]);return L.load_asset(base+'/'+p.stem)
for p in sorted((root/'Art/Records').glob('*.png')):assert ingest(p)
ui=u.FbxImportUI();ui.automated_import_should_detect_type=False;ui.import_as_skeletal=False;ui.import_materials=False;ui.import_textures=False;ui.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
mesh=ingest(root/'Art/Records/SM_TP_Record.fbx',ui)
name='M_TP_Record';mat=L.load_asset(base+'/'+name) if L.does_asset_exist(base+'/'+name) else tools.create_asset(name,base,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
ed.delete_all_material_expressions(mat)
def node(cls,x,y,**kw):
    n=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+cls),x,y)
    for k,v in kw.items():n.set_editor_property(k,v)
    return n
tex=node('TextureSampleParameter2D',-600,0,texture=L.load_asset(base+'/T_Record_01'),parameter_name='Print')
wash=node('VectorParameter',-600,240,parameter_name='Wash',default_value=u.LinearColor(1,1,1,1))
health=node('ScalarParameter',-810,400,parameter_name='Integrity',default_value=1)
uv=node('TextureCoordinate',-820,570)
wear=node('Custom',-450,340,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code='''float damage=1.-saturate(H);float2 ip=floor(U*float2(96,144));float hash=frac(sin(dot(ip,float2(13.73,39.51)))*43758.54);float ink=saturate(1.-dot(C,float3(.22,.70,.08)));float miss=smoothstep(hash,hash+.075,damage*.93);float fibre=sin(U.y*690.+sin(U.x*79.)*1.6)*.018+hash*.027;float3 paper=float3(.73,.71,.61)+fibre;float3 cleaned=lerp(C,paper,miss*ink*damage);return lerp(cleaned,float3(.55,.62,.65)+.15*cleaned,damage*.70);''')
pins=[]
for key in ('C','H','U'):
    pin=u.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
wear.set_editor_property('inputs',pins)
for n,out,pin in [(tex,'RGB','C'),(uv,'','U'),(health,'','H')]:assert ed.connect_material_expressions(n,out,wear,pin)
m=node('Multiply',-270,0);ed.connect_material_expressions(wear,'',m,'A');ed.connect_material_expressions(wash,'',m,'B')
# Light scattering by a saturated sheet is bounded separately from metal reflections.
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
light=node('ScalarParameter',-240,560,parameter_name='PaperLight',default_value=.3)
bounded=node('Custom',0,120,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code='return clamp(C,0.,1.)*lerp(float3(.11,.16,.19),float3(.37,.34,.26),saturate(L))+.009;')
pins=[]
for key in ('C','L'):
    pin=u.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
bounded.set_editor_property('inputs',pins)
assert ed.connect_material_expressions(m,'',bounded,'C') and ed.connect_material_expressions(light,'',bounded,'L')
assert ed.connect_material_property(bounded,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.save_loaded_asset(mat,False)
mesh.set_material(0,mat);assert L.save_loaded_asset(mesh,False)
u.log('TIDE_RECORD_SURFACES_OK')

