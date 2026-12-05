"""Build the lit environment from the original Ship layout and its referenced source packages."""
import unreal as u
import json,gzip,random,math
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
base='/Game/TidePost'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.get_editor_subsystem(u.EditorActorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
assets=json.loads((root/'Art/EnvironmentPaths.json').read_text('utf8'))
texpaths={p.stem:'/Game/'+p.relative_to(root/'Content').with_suffix('').as_posix() for p in (root/'Content/UnderwaterShip/Textures').rglob('*.uasset')}
M=u.MaterialEditingLibrary
def surface(name,texture,scale,metal,sheen,glow=0):
    dst=base+'/Surfaces'
    lib.make_directory(dst)
    mat=lib.load_asset(dst+'/'+name) if lib.does_asset_exist(dst+'/'+name) else tools.create_asset(name,dst,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    def node(kind,x,y,**kw):
        n=M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in kw.items():n.set_editor_property(k,v)
        return n
    def con(a,b,pin,output=''):assert M.connect_material_expressions(a,output,b,pin),(a,b,pin)
    def prop(n,p,out=''):assert M.connect_material_property(n,out,getattr(u.MaterialProperty,'MP_'+p))
    def op(kind,a,b,x,y):
        n=node(kind,x,y);con(a,n,'A');con(b,n,'B');return n
    def const(x,y,r):return node('Constant',x,y,r=r)
    vertex=node('VertexColor',-1050,0)
    wash=node('VectorParameter',-1050,110,parameter_name='Wash',default_value=u.LinearColor(1,1,1,1))
    colour=op('Multiply',vertex,wash,-650,0)
    if texture:
        pos=node('LocalPosition',-1300,350)
        x=node('DotProduct',-950,300);con(pos,x,'A')
        con(node('Constant3Vector',-1250,420,constant=u.LinearColor(scale,.14*scale,.27*scale,1)),x,'B')
        y=node('DotProduct',-950,550);con(pos,y,'A')
        con(node('Constant3Vector',-1250,620,constant=u.LinearColor(.08*scale,scale,.92*scale,1)),y,'B')
        uv=op('AppendVector',x,y,-690,360)
        def sample(s,typ,yy):
            t=lib.load_asset(texpaths['T_'+texture+'_'+s])
            if s=='N' and t.compression_settings!=u.TextureCompressionSettings.TC_NORMALMAP:
                copy_path=dst+'/T_'+texture+'_Normal'
                t=lib.load_asset(copy_path) if lib.does_asset_exist(copy_path) else lib.duplicate_asset(texpaths['T_'+texture+'_N'],copy_path)
                t.compression_settings=u.TextureCompressionSettings.TC_NORMALMAP;t.srgb=False;lib.save_loaded_asset(t)
            n=node('TextureSample',-430,yy,texture=t,sampler_type=typ)
            con(uv,n,'Coordinates');return n
        tex=sample('B',u.MaterialSamplerType.SAMPLERTYPE_COLOR,260)
        # Keep the pigment legible on the embossed labels while retaining corrosion and grain.
        blended=node('LinearInterpolate',-160,40,const_alpha=.62)
        con(node('Constant3Vector',-410,-100,constant=u.LinearColor(.76,.76,.76,1)),blended,'A');con(tex,blended,'B','RGB')
        colour=op('Multiply',colour,blended,100,0)
        norm=sample('N',u.MaterialSamplerType.SAMPLERTYPE_NORMAL,540);prop(norm,'NORMAL','RGB')
        ormtex=lib.load_asset(texpaths['T_'+texture+'_ORM'])
        ormtype=u.MaterialSamplerType.SAMPLERTYPE_MASKS if ormtex.compression_settings==u.TextureCompressionSettings.TC_MASKS else (u.MaterialSamplerType.SAMPLERTYPE_COLOR if ormtex.srgb else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        orm=sample('ORM',ormtype,820)
        rough=node('LinearInterpolate',80,510,const_b=sheen,const_alpha=.55);con(orm,rough,'A','G');prop(rough,'ROUGHNESS')
    else:prop(const(-300,300,sheen),'ROUGHNESS')
    prop(colour,'BASE_COLOR');prop(const(120,650,metal),'METALLIC')
    if glow:prop(op('Multiply',colour,const(150,240,glow),400,120),'EMISSIVE_COLOR')
    lib.save_loaded_asset(mat)
    return mat
metal=surface('M_WeatheredBrass','MetalRust',.028,.63,.42)
paper=surface('M_PressedFibre','Cloth',.05,0,.87,.09)
salt=surface('M_SaltShell','Rock',.033,.09,.53)
glass=surface('M_LampEnamel','HeavyMetal',.035,.35,.22,.53)
timber=surface('M_SoakedTimber','Floor',.012,.03,.68)
for name in ['Letter','BlankLetter','Instrument','SaltShell','LampLever','LampGlass','NozzleTower','SodaShrine','GreyImprint','InkGear','SunriseRibbon','ObservationDeck']:
    mesh=lib.load_asset(base+'/Meshes/SM_TP_'+name)
    mat=paper if name in ('Letter','BlankLetter','PaperRay') else salt if name in ('SaltShell','GreyImprint','EchoBell','ProofCrab') else glass if name in ('LampGlass','SunriseRibbon','InkGear') else timber if name=='ObservationDeck' else metal
    mesh.set_material(0,mat);lib.save_loaded_asset(mesh)
assert level.load_level(base+'/Harbour')
for a in ed.get_all_level_actors():
    tags=set(map(str,a.tags))
    if 'WreckSource' in tags or tags&{'WaterColumn','Reef','Silt','Drift','Wreck'}:ed.destroy_actor(a)
rng=random.Random(107)
def spawn(cls,xyz,rot,label):
    a=ed.spawn_actor_from_class(cls,u.Vector(*xyz),rot);assert a,label
    a.set_actor_label(label);a.tags=['WreckSource'];a.set_folder_path('Tide Post/Underwater Ship');return a
cache={}
def asset(n):
    if n not in cache:cache[n]=lib.load_asset(assets[n])
    assert cache[n],n
    return cache[n]
def place(n,pos,rot,scale,label):
    a=spawn(u.StaticMeshActor,pos,rot,label);c=a.static_mesh_component;c.set_static_mesh(asset(n));a.set_actor_scale3d(u.Vector(*scale))
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return a
def fit(n,xyz,size,yaw=0,label=None):
    b=asset(n).get_bounding_box();d=b.max-b.min
    f=size/max(d.x,d.y,d.z,1)
    rx,ry=(b.min.x+b.max.x)*.5*f,(b.min.y+b.max.y)*.5*f
    theta=math.radians(yaw);dx=rx*math.cos(theta)-ry*math.sin(theta);dy=rx*math.sin(theta)+ry*math.cos(theta)
    pos=(xyz[0]-dx,xyz[1]-dy,xyz[2]-b.min.z*f)
    return place(n,pos,u.Rotator(yaw=yaw),(f,)*3,label or n)
items,_=json.loads(gzip.decompress((root/'Art/ShipLayout.json.gz').read_bytes()))
orientation=u.Rotator(yaw=-76).quaternion()
sf=1980/4997.95564
for idx,(n,t,q,s) in enumerate(items):
    dv=orientation.rotate_vector(u.Vector((t[0]+615.8297)*sf,(t[1]-63.4714)*sf,(t[2]-194.14453)*sf))
    rot=(orientation*u.Quat(*q)).rotator()
    place(n,(1550+dv.x,-920+dv.y,-165+dv.z),rot,[v*sf for v in s],f'Ship {idx:02} {n}')
floor=asset('SM_Ground');b=floor.get_bounding_box();d=b.max-b.min
a=place('SM_Ground',(0,0,-156),u.Rotator(),(14000/max(1,d.x),14000/max(1,d.y),.25),'Sandy seabed')
a.set_actor_location(u.Vector(0,0,-146-b.max.z*.25),False,False)
coral=['SM_Coral_Elkhorn','SM_Coral_Finger','SM_Coral_Pocillopora','SM_Coral_Tube']
for idx in range(53):
    x=rng.uniform(-750,2700);y=rng.uniform(-1900,1900)
    if -150<x<200 and abs(y)<300:continue
    radius=rng.uniform(50,230)
    fit(rng.choice(['SM_Rock01','SM_Rock02','SM_Rock03','SM_Rock04']),(x,y,-146),radius,rng.uniform(-180,180),'Shelf rock')
    if idx%2==0:
        fit(rng.choice(coral),(x+radius*.09,y,rng.uniform(-135,-116)+radius*.17),rng.uniform(30,105),rng.randrange(-180,180),'Reef growth')
for n,x,y,z,s,r in [
    ('SM_Rock03',412,-251,-145,241,37),('SM_Coral_Elkhorn',408,-256,-68,116,84),
    ('SM_Rock02',520,285,-145,253,48),('SM_Coral_Tube',500,289,-73,70,14),
    ('SM_Coral_Finger',514,315,-71,83,18),('SM_Anchor',745,-525,-143,245,122),
    ('SM_Starfish',61,-179,1.1,13,32),('SM_Crate',-18,-221,0,43,13),
    ('SM_Barrel',-77,193,0,63,77),('SM_Telescope01',-19,-228,40,29,-25),
    ('SM_Bottle02',220,298,1,19,42),('SM_Lantern01',68,193,1,34,-20)]:
    fit(n,(x,y,z),s,r)
for k in range(19):
    x=rng.uniform(800,1500);y=rng.uniform(-1000,700)
    fit('SM_Fish0'+str(k%2+1),(x,y,195+rng.uniform(0,80)+50*math.sin(y/500)),rng.uniform(9,19),-70+rng.uniform(-20,20),'Shoal')
sun=spawn(u.DirectionalLight,(0,0,650),u.Rotator(pitch=-53,yaw=33),'Filtered daylight')
c=sun.light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_intensity(4.1);c.set_light_color(u.LinearColor(.62,.9,1,1));c.set_cast_shadows(True)
fog=spawn(u.ExponentialHeightFog,(0,0,70),u.Rotator(),'Suspended marine sediment')
fc=fog.component;fc.set_fog_density(.052);fc.set_fog_height_falloff(.015);fc.set_fog_inscattering_color(u.LinearColor(.032,.158,.205,1));fc.set_start_distance(90)
def light(pos,lum,col,radius,label):
    a=spawn(u.PointLight,pos,u.Rotator(),label);c=a.point_light_component
    c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_intensity(lum*.38);c.set_attenuation_radius(radius);c.set_light_color(u.LinearColor(*col,1));c.set_cast_shadows(False)
light((76,24,220),1350,(1,.74,.46),550,'Brass instrument fill')
light((300,120,235),2400,(.30,.78,1),570,'Courier rim')
light((221,305,94),420,(1,.54,.26),235,'Shrine lantern')
light((1965,800,530),9000,(1,.68,.25),820,'Lighthouse lamp')
exec((root/'Tools/light_water.py').read_text('utf8'))
assert level.save_current_level()
u.log('TIDE_REAL_HARBOUR '+str(len(ed.get_all_level_actors())))



