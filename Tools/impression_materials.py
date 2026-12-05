from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
dst='/Game/TidePost/Impressions';L.make_directory(dst)
def texture(p):
    path=dst+'/'+p.stem
    if not L.does_asset_exist(path):
        task=u.AssetImportTask();task.filename=str(p);task.destination_path=dst;task.automated=True;task.save=True;tools.import_asset_tasks([task])
    tex=L.load_asset(path);assert tex;return tex
for p in (root/'Art/Impressions').glob('*.png'):texture(p)
def material(name):
    m=L.load_asset(dst+'/'+name) if L.does_asset_exist(dst+'/'+name) else tools.create_asset(name,dst,u.Material,u.MaterialFactoryNew())
    m.set_editor_property('two_sided',True);m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE);E.delete_all_material_expressions(m);return m
def node(m,n,x,y,**args):
    a=E.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y)
    for k,v in args.items():a.set_editor_property(k,v)
    return a
def custom(m,src,inputs,typ):
    n=node(m,'Custom',0,0,code=src,output_type=typ);pins=[]
    for k in inputs:
        p=u.CustomInput();p.set_editor_property('input_name',k);pins.append(p)
    n.set_editor_property('inputs',pins)
    for k,a in inputs.items():assert E.connect_material_expressions(a,'',n,k)
    return n
m=material('M_StateRing')
uv=node(m,'TextureCoordinate',-710,0)
mood=node(m,'ScalarParameter',-710,160,parameter_name='Alert',default_value=0)
clock=node(m,'Time',-710,320)
ring=custom(m,'''float2 p=U-.5;float r=length(p);float red=step(.5,A),warn=step(1.5,A);float width=max(.011,fwidth(r));float band=1.-smoothstep(width,width+.014,abs(r-.368));float a=atan2(p.y,p.x);float dash=step(-.35,sin(a*9.));float tooth=smoothstep(.62,.9,cos(a*40.));float marks=tooth*(1.-smoothstep(.022,.031,abs(r-.412)));float bezel=(1.-smoothstep(.004,.010,abs(r-.445)))*(.52+.38*cos(a-1.8));float ripple=warn*(1.-smoothstep(.01,.025,abs(r-.375-.105*frac(T*2.7))));return lerp(float3(.045,.61,.31),float3(1.,.12,.048),red)*(band*lerp(1.,.45+.55*dash,red)+ripple*.80)+float3(.52,.34,.16)*(bezel+marks*.74);''',{'U':uv,'A':mood,'T':clock},u.CustomMaterialOutputType.CMOT_FLOAT3)
E.connect_material_property(ring,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.save_loaded_asset(m,False)
m=material('M_Memory')
uv=node(m,'TextureCoordinate',-780,0);time=node(m,'ScalarParameter',-780,200,parameter_name='Progress',default_value=0)
grid=custom(m,'''float i=min(7.,floor(saturate(P)*8.));return (saturate(U)*.994+.003+float2(fmod(i,4.),floor(i/4.)))/float2(4,2);''',{'U':uv,'P':time},u.CustomMaterialOutputType.CMOT_FLOAT2)
tex=node(m,'TextureSampleParameter2D',260,0,parameter_name='Memory',texture=L.load_asset(dst+'/T_Memory_01'));E.connect_material_expressions(grid,'',tex,'Coordinates')
E.connect_material_property(tex,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.save_loaded_asset(m,False)
u.log('TIDE_IMPRESSIONS_READY')
