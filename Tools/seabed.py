"""Apply sand scattering to the broad seabed, matching the distant water column."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
base='/Game/TidePost/Surfaces';L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
D='/Game/TidePost/Surfaces/M_SubmergedSand'
m=L.load_asset(D) if L.does_asset_exist(D) else tools.create_asset('M_SubmergedSand',base,u.Material,u.MaterialFactoryNew())
E.delete_all_material_expressions(m)
def node(kind,x,y,**props):
    n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def connect(a,b,pin,out=''):assert E.connect_material_expressions(a,out,b,pin)
def op(name,a,b,x,y):
    n=node(name,x,y);connect(a,n,'A');connect(b,n,'B');return n
def prop(a,k,out=''):assert E.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+k))
def scalar(v,x,y):return node('Constant',x,y,r=v)
world=node('WorldPosition',-1400,0)
xy=node('ComponentMask',-1200,0,r=True,g=True);connect(world,xy,'Input')
uv=op('Multiply',xy,scalar(1/190,-1200,100),-1050,0)
p=next((root/'Content/UnderwaterShip/Textures').rglob('T_Ground_B.uasset'))
src='/Game/'+p.relative_to(root/'Content').with_suffix('').as_posix()
bc=node('TextureSample',-850,0,texture=L.load_asset(src),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR);connect(uv,bc,'Coordinates')
col=node('Constant3Vector',-860,200,constant=u.LinearColor(.32,.50,.48,1))
sand=op('Multiply',bc,col,-620,0)
normal=L.load_asset(src[:-1]+'N')
if normal.compression_settings==u.TextureCompressionSettings.TC_NORMALMAP:
    nt=node('TextureSample',-790,400,texture=normal,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL);connect(uv,nt,'Coordinates');prop(nt,'NORMAL','RGB')
dist=node('PixelDepth',-1150,650)
offset=op('Subtract',dist,scalar(480,-1150,750),-900,640)
distance=op('Multiply',offset,scalar(1/2600,-920,790),-690,650)
haze=node('Saturate',-480,650);connect(distance,haze,'Input')
fade=node('OneMinus',-240,550);connect(haze,fade,'Input')
wave=node('Custom',-430,-225,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,code='''float2 q=P.xy*.021; q+=float2(.58*sin(q.y*.72+T*.31),.72*sin(q.x*.59-T*.26)); float a=sin(q.x+T*.44)+.72*sin(q.y-T*.32); float b=sin(dot(q,float2(.54,.88))-T*.29)+.63*sin(q.x*.58+T*.19); float w=max(fwidth(a),.045); float ridge=1.-smoothstep(.025,.105+w,abs(a)); float causticLine=1.-smoothstep(.03,.17+fwidth(b),abs(b)); return .65+.52*ridge+.21*causticLine;''')
pins=[]
for k in ('P','T'):
    pin=u.CustomInput();pin.set_editor_property('input_name',k);pins.append(pin)
wave.set_editor_property('inputs',pins);connect(world,wave,'P');connect(node('Time',-675,-310),wave,'T')
sand=op('Multiply',sand,wave,-200,-80)
prop(op('Multiply',sand,fade,0,0),'BASE_COLOR');prop(scalar(.91,-230,200),'ROUGHNESS')
cam=node('CameraVectorWS',-1000,1040);view=op('Multiply',cam,scalar(-1,-970,1160),-730,1040)
probe=node('TextureSample',-510,1010,texture=L.load_asset(base+'/T_SubmergedLight'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);connect(view,probe,'Coordinates')
far_water=op('Multiply',probe,node('Constant3Vector',-490,1200,constant=u.LinearColor(.58,.66,.72,1)),-280,980)
prop(op('Multiply',far_water,haze,-120,850),'EMISSIVE_COLOR')
assert L.save_loaded_asset(m,False)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
a=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Sandy seabed')
a.static_mesh_component.set_material(0,m)
assert level.save_current_level()
u.log('TIDE_SANDFALL_READY')

