"""Build the traversable starboard reef as an additive set of native Harbour actors (cm)."""
import json, math, random
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
paths = json.loads((root/'Art/EnvironmentPaths.json').read_text('utf8'))
folder = '/Game/TidePost/OuterReef'
lib, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib.make_directory(folder)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
before = list(actors.get_all_level_actors())
rng = random.Random(12022026)
pi, sin, cos, exp = math.pi, math.sin, math.cos, math.exp

def smooth(t):
    t = min(1., max(0., t))
    return t*t*(3-2*t)

def bed(x,y):
    banks = [(145,840,240,345,170),(870,860,195,290,204),(324,1435,220,190,192),
             (900,1600,250,180,126),(88,538,110,215,80),(1060,545,132,183,94)]
    z = 29 + sum(h*exp(-((x-a)/w)**2-((y-b)/d)**2) for a,b,w,d,h in banks)
    z += 10*sin(.014*x+.006*y)+7*sin(.017*y-.005*x)+4*sin(.03*x-.016*y)
    edge = smooth((y-330)/150)*smooth((2050-y)/185)*smooth((x+325)/200)*smooth((1550-x)/190)
    return -153+edge*z

def node(m,n,x,y,**props):
    a=edit.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y)
    for k,v in props.items(): a.set_editor_property(k,v)
    return a

def link(a,b,pin,channel=''):
    assert edit.connect_material_expressions(a,channel,b,pin)

def output(a,p,channel=''):
    assert edit.connect_material_property(a,channel,getattr(u.MaterialProperty,'MP_'+p))

def custom(m,expression,pins,t,x,y):
    a=node(m,'Custom',x,y,code=expression,output_type=getattr(u.CustomMaterialOutputType,'CMOT_'+t))
    inputs=[]
    for key in pins:
        pin=u.CustomInput();pin.set_editor_property('input_name',key);inputs.append(pin)
    a.set_editor_property('inputs',inputs)
    for key,v in pins.items():link(v,a,key)
    return a

def pigment(name,texture,rock=False):
    path=folder+'/'+name
    m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    bc=node(m,'TextureSample',-720,10,texture=lib.load_asset(texture+'B'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    uv=node(m,'TextureCoordinate',-990,25)
    link(uv,bc,'Coordinates')
    norm=lib.load_asset(texture+'N')
    if norm.compression_settings!=u.TextureCompressionSettings.TC_NORMALMAP:
        dest=folder+'/T_'+name[2:]+'_N'
        norm=lib.load_asset(dest) if lib.does_asset_exist(dest) else lib.duplicate_asset(texture+'N',dest)
        norm.compression_settings=u.TextureCompressionSettings.TC_NORMALMAP;norm.srgb=False;lib.save_loaded_asset(norm)
    n=node(m,'TextureSample',-600,370,texture=norm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    link(uv,n,'Coordinates');output(n,'NORMAL','RGB')
    wash=node(m,'VectorParameter',-730,-160,parameter_name='MineralTint',default_value=u.LinearColor(.34,.47,.45,1))
    pos=node(m,'WorldPosition',-820,-340)
    if rock:
        code='''float grain=dot(T.rgb,float3(.28,.56,.16));float f=P.z+.08*P.x+7*sin(P.y*.027)+3*sin(P.x*.048);float layers=smoothstep(.67,.97,sin(f*.20+.9*sin(f*.079)));float pits=.5+.5*sin(P.x*.071+P.z*.11)*sin(P.y*.082);float patina=smoothstep(.15,.75,sin(P.x*.019+P.z*.031)*cos(P.y*.023-P.z*.017));float3 mineral=lerp(Tint.rgb*float3(.90,.96,.88),float3(.22,.29,.21),patina);return (.029+.38*grain)*mineral*(.57+.55*layers+.10*pits);'''
    else:
        code='''float v=dot(T.rgb,float3(.28,.56,.16));float d=.5+.5*sin(P.x*.17+P.y*.07)*sin(P.z*.12-P.y*.13);return (.078+1.32*v+.17*T.rgb)*Tint.rgb*(.85+.22*d);'''
    surface=custom(m,code,{'T':bc,'P':pos,'Tint':wash},'FLOAT3',-70,30)
    output(surface,'BASE_COLOR')
    if rock:
        bounce=custom(m,'return C.rgb*float3(.028,.074,.105);',{'C':surface},'FLOAT3',155,-120)
        output(bounce,'EMISSIVE_COLOR')
    output(node(m,'Constant',-80,280,r=.83 if rock else .71),'ROUGHNESS')
    output(node(m,'Constant',-80,400,r=.2),'SPECULAR')
    assert lib.save_loaded_asset(m,False)
    return m

def instance(name,base,tint):
    path=folder+'/'+name
    mi=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,folder,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(mi,base)
    assert edit.set_material_instance_vector_parameter_value(mi,'MineralTint',u.LinearColor(*tint,1))
    assert lib.save_loaded_asset(mi,False)
    return mi

def native_mesh(name,v,tri,uv,mat):
    dm=u.DynamicMesh()
    buf=u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*p) for p in v],triangles=[u.IntVector(*p) for p in tri],uv0=[u.Vector2D(*p) for p in uv])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf,0,False)
    path=folder+'/'+name
    if lib.does_asset_exist(path):
        sm=lib.load_asset(path)
        u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,sm,u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
    else:
        opts=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True,enable_collision=True,collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,opts)
    assert sm,name
    sm.set_material(0,mat)
    body=sm.get_editor_property('body_setup')
    body.set_editor_property('double_sided_geometry',True)
    assert lib.save_loaded_asset(sm,False)
    return sm

sand_path=folder+'/M_OuterSand'
sand=lib.load_asset(sand_path) if lib.does_asset_exist(sand_path) else lib.duplicate_asset('/Game/TidePost/Surfaces/M_SubmergedSand',sand_path)
source=edit.get_material_property_input_node(sand,u.MaterialProperty.MP_BASE_COLOR)
if source.get_editor_property('desc')!='Starboard sand pigment':
    colour=node(sand,'Constant3Vector',-120,-390,constant=u.LinearColor(.34,.43,.45,1))
    blend=node(sand,'Multiply',280,-80,desc='Starboard sand pigment')
    link(source,blend,'A');link(colour,blend,'B');output(blend,'BASE_COLOR');assert lib.save_loaded_asset(sand,False)
v=[];uv=[];tri=[]
nx,ny=76,70
for j in range(ny):
    for i in range(nx):
        x,y=-325+i*25,330+j*25
        v.append((x,y,bed(x,y)));uv.append((x/160,y/160))
        if i and j:
            a=j*nx+i
            tri.extend([(a-nx-1,a,a-nx),(a-nx-1,a-1,a)])
# The approach to the wreck has lower tidal bedforms. Feather them into the feet
# of the original rocks and ship pieces so the existing prop silhouettes survive.
protection=[]
for a in before:
    label=a.get_actor_label()
    if label.startswith(('Ship ','Shelf rock','Reef growth','SM_Rock','SM_Coral','SodaShrine','ObservationDeck')):
        center,ext=a.get_actor_bounds(False)
        protection.append((center.x,center.y,ext.x,ext.y))
hills=[(280,-510,135,240,66),(622,-95,122,228,85),(820,-480,177,132,64),(108,-112,160,79,38)]
idx=len(v);gx,gy=48,44
for j in range(gy):
    for i in range(gx):
        x=-120+25*i;y=-748+25*j
        flank=smooth((x+120)/96)*smooth((1055-x)/110)*smooth((y+748)/105)*smooth((327-y)/88)
        gap=min((math.hypot(max(0,abs(x-a)-w),max(0,abs(y-b)-d)) for a,b,w,d in protection),default=160)
        bumps=sum(h*exp(-((x-a)/w)**2-((y-b)/d)**2) for a,b,w,d,h in hills)
        z=-153+flank*smooth(gap/60)*(12+bumps+3.5*sin(.046*y+.021*x)+4*cos(.016*x-.019*y))
        v.append((x,y,z));uv.append((x/160,y/160))
        if i and j:
            k=idx+j*gx+i;tri.extend([(k-gx-1,k,k-gx),(k-gx-1,k-1,k)])
bottom=native_mesh('SM_SandChannels',v,tri,uv,sand)
rock=pigment('M_LaminatedLimestone','/Game/UnderwaterShip/Textures/Environment/T_Rock_',True)
v=[];uv=[];tri=[]
span,section=54,32
for i in range(span+1):
    a=pi*i/span;h=sin(a);side=cos(a)
    cx=246*side+12*sin(2*a)-17*h*h
    cy=24*sin(2*a+.5)+13*cos(3*a)
    cz=-190+465*max(0,h)**.88+12*sin(3*a-.6)
    for j in range(section+1):
        b=2*pi*j/section
        bulge=1+.11*sin(3*b+6*a)+.062*cos(5*b-3*a)+.039*sin(9*b+15*a)+.045*sin(19*a+cos(b))
        r=(69+36*(1-h)+16*sin(a*2+.4))*bulge
        depth=(92+39*(1-h)+10*cos(a*3))*bulge
        outer=max(0.,cos(b)); cap=outer**2
        ledges=cap*(23*sin(a*4.3+.5)+13*cos(a*9.2)+8*sin(a*15.))
        spur=cap*(46*exp(-((a-2.05)/.49)**2)+24*exp(-((a-.95)/.24)**2))
        v.append((cx+side*(r*cos(b)+spur)+ledges*.26,cy+depth*sin(b)+ledges*.45,cz+h*(r*cos(b)+spur)+ledges))
        uv.append((i/span*7,j/section*3.4))
        if i and j:
            k=i*(section+1)+j;q=section+1
            tri.extend([(k-q-1,k-1,k),(k-q-1,k,k-q)])
# Stratified buttresses tie the arch into the two banks. Their ledges share the arch collision mesh.
for bx,by,bz,rx,ry,height,twist in [(-323,2,-155,183,153,275,.8),(334,64,-150,211,169,228,2.2),(-425,105,-153,122,124,160,1.7),(432,-64,-152,151,113,146,3.9)]:
    idx=len(v);segments=46
    for j,(zfrac,rad) in enumerate([(0,.88),(.15,1),(.36,.84),(.39,.92),(.57,.75),(.62,.79),(.76,.57),(.84,.52),(.96,.23),(1,.003)]):
        for i in range(segments+1):
            a=2*pi*i/segments
            edge=(1+.10*sin(3*a+twist)+.055*cos(7*a-twist)+.035*sin(11*a+.6*j))*rad
            x=bx+rx*cos(a)*edge+zfrac*22*sin(twist)
            y=by+ry*sin(a)*edge+zfrac*18*cos(twist)
            z=bz+height*zfrac+rad*(9*sin(a+twist)+6*sin(3*a+.24*j))
            v.append((x,y,z));uv.append((i/segments*5,zfrac*2.8))
            if i and j:
                k=idx+j*(segments+1)+i;q=segments+1
                tri.extend([(k-q-1,k,k-q),(k-q-1,k-1,k)])
arch=native_mesh('SM_ErodedReefArch',v,tri,uv,rock)
species=[('Elkhorn','ElkhornCoral_',[(.95,.43,.22),(.59,.27,.33)]),
         ('Pocillopora','PocilloporaCoral_',[(.82,.24,.37),(.56,.35,.64)]),
         ('Finger','FingerCoral__',[(.27,.67,.53),(.73,.56,.21)]),
         ('Tube','TubeCoral_',[(.95,.52,.20),(.47,.30,.66)])]
mats={}
for label,tex,colors in species:
    m=pigment('M_Reef'+label,'/Game/UnderwaterShip/Textures/Coral/T_'+tex)
    mats[label]=[instance('MI_'+label+str(j+1),m,color) for j,color in enumerate(colors)]
# Earlier level actors stay in place. Rebuilding replaces only this generator's additive layer.
for a in before:
    if 'TideOuterReef' in list(map(str,a.tags)):actors.destroy_actor(a)

def actor(cls,label,p,rot=u.Rotator()):
    a=actors.spawn_actor_from_class(cls,u.Vector(*p),rot)
    a.tags=['TideOuterReef'];a.set_actor_label(label);a.set_folder_path('Tide Post/Outer Reef')
    return a

def geometry(label,mesh,p,solid=False,yaw=0):
    a=actor(u.StaticMeshActor,label,p,u.Rotator(yaw=yaw));c=a.static_mesh_component;c.set_static_mesh(mesh)
    c.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY if solid else u.CollisionEnabled.NO_COLLISION)
    if solid:c.set_collision_profile_name('TideReefSolid')
    return a

geometry('Outer Reef sand channels',bottom,(0,0,0),True)
geometry('Outer Reef limestone arch',arch,(520,995,0),True)
def fit(label,key,x,y,z,size,yaw,mat=None):
    mesh=lib.load_asset(paths[key]);bb=mesh.get_bounding_box()
    d=bb.max-bb.min;s=size/max(d.x,d.y,d.z)
    m=(bb.min+bb.max)*.5;r=math.radians(yaw)
    a=geometry(label,mesh,(x-s*(m.x*cos(r)-m.y*sin(r)),y-s*(m.x*sin(r)+m.y*cos(r)),z-s*bb.min.z),False,yaw)
    a.set_actor_scale3d(u.Vector(s,s,s))
    if mat:a.static_mesh_component.set_material(0,mat)

sites=[(225,548),(696,620),(117,771),(852,816),(240,946),(808,1040),
       (238,1180),(780,1230),(380,1430),(919,1515),(573,1650)]
for k,(x,y) in enumerate(sites):
    for j in range(9):
        a=rng.uniform(-pi,pi);r=0 if not j else rng.uniform(24,96)
        xx=x+r*cos(a);yy=y+r*sin(a)
        g=(k+(j//3 if j%3==0 else 0))%4
        label=species[g][0];h=rng.uniform(62,101) if j<2 else rng.uniform(21,63)
        fit(f'Reef colony {k+1:02}.{j+1:02} {label}','SM_Coral_'+label,xx,yy,bed(xx,yy)-2,h,rng.uniform(-180,180),mats[label][(k+j//4)%2])
    for j in range(2):
        xx=x+rng.uniform(-95,95);yy=y+rng.uniform(-90,90)
        fit(f'Reef rubble {k+1:02}.{j+1}',f'SM_Rock{rng.choice([1,2,3,4]):02}',xx,yy,bed(xx,yy)-9,rng.uniform(26,80),rng.uniform(-180,180))
# Attach small colonies to the real upper envelope of the limestone, including its stepped flanks.
def top_at(x,y):
    hits=[]
    for ai,bi,ci in tri:
        a,b,c=v[ai],v[bi],v[ci]
        det=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(det)<1.e-6:continue
        w=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/det
        t=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/det
        if w>=0 and t>=0 and w+t<=1:hits.append(w*a[2]+t*b[2]+(1-w-t)*c[2])
    return max(hits) if hits else None
perches=[(-385,-26,32,1),(-354,-12,53,0),(-331,-23,34,1),(-275,-13,44,0),
         (-204,10,35,2),(-178,18,28,0),(-76,41,53,0),(-44,37,26,2),
         (88,29,24,0),(109,24,32,1),(253,52,42,2),(312,-20,46,0),(347,-34,39,1),(375,-23,28,2)]
for j,(x,y,size,kind) in enumerate(perches):
    z=top_at(x,y);assert z is not None,(x,y)
    label=species[kind][0]
    fit(f'Outer arch coral {j+1:02} {label}','SM_Coral_'+label,520+x,995+y,z-2,size,rng.randrange(-140,140),mats[label][j%2])
# Illuminated opening, with the same refracted light function as the wreck.
lamp=actor(u.SpotLight,'Outer Reef surface caustics',(440,725,700),u.Rotator(pitch=-67,yaw=85))
light=lamp.spot_light_component;light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_editor_property('intensity_units',u.LightUnits.LUMENS);light.set_intensity(1400)
light.set_light_color(u.LinearColor(.70,.85,1,1));light.set_inner_cone_angle(27);light.set_outer_cone_angle(51)
light.set_attenuation_radius(1620);light.set_cast_shadows(True)
light.set_light_function_material(lib.load_asset(paths['MI_Caustics']))
fill=actor(u.SpotLight,'Outer Reef reflected skylight',(145,520,266),u.Rotator(pitch=-17,yaw=51))
c=fill.spot_light_component;c.set_mobility(u.ComponentMobility.MOVABLE)
c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_intensity(640)
c.set_light_color(u.LinearColor(.44,.67,.85,1));c.set_inner_cone_angle(29);c.set_outer_cone_angle(53);c.set_attenuation_radius(1120);c.set_cast_shadows(False)
assert level.save_current_level()
u.log('TIDE_OUTER_REEF_READY 11 coral gardens, 99 colonies and 14 arch corals, 22 rubble, arch, relief and light')

