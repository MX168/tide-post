"""Construct the moving air-water interface, paired vortex filaments, and surface disturbance rings."""
from pathlib import Path
import json,math,re,unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;assets=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/TidePost/SeaFlow';L.make_directory(folder)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);editor=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
day=L.load_asset('/Game/TidePost/Optics/MPC_TideDaylight');moon=L.load_asset('/Game/TidePost/Optics/T_LunarAlbedo')
task=u.AssetImportTask();task.filename=str(r/'Art/Optics/T_WindRippleSlopes.png');task.destination_path=folder
task.automated=True;task.save=True;task.replace_existing=True;assets.import_asset_tasks([task])
tex=L.load_asset(folder+'/T_WindRippleSlopes');assert tex and moon
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS);tex.set_editor_property('srgb',False)
assert L.save_loaded_asset(tex,False)
probe=L.load_asset('/Game/TidePost/Optics/T_WaterReflection');assert isinstance(probe,u.TextureCube)
fc=folder+'/MPC_SeaFlow';flow=L.load_asset(fc) if L.does_asset_exist(fc) else assets.create_asset('MPC_SeaFlow',folder,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
if not flow.get_editor_property('vector_parameters'):
    vp=[]
    for key,col in [('LampPosition',(0,0,0,0)),('LampDirection',(1,0,0,0))]:
        q=u.CollectionVectorParameter();q.set_editor_property('parameter_name',key);q.set_editor_property('default_value',u.LinearColor(*col));vp.append(q)
    x=u.CollectionScalarParameter();x.set_editor_property('parameter_name','Reflection');x.set_editor_property('default_value',1.);flow.set_editor_property('scalar_parameters',[x]);flow.set_editor_property('vector_parameters',vp);assert L.save_loaded_asset(flow,False)
num=re.findall(r'TIDE_SWELL\(([^)]+)\)',(r/'Source/TidePost/TideSurfaceWaves.inl').read_text('utf8'))
waves=''
for i,row in enumerate(num):
    kx,ky,amp,omega,phase=[float(q) for q in row.split(',')]
    waves+=f'float p{i}=dot(P.xy,float2({kx},{ky}))-t*{omega}+{phase}; h+={amp}*sin(p{i}); dx+={amp*kx}*cos(p{i}); dy+={amp*ky}*cos(p{i});\n'
assert len(num)>=4
def material(name,blend):
    path=folder+'/'+name
    m=L.load_asset(path) if L.does_asset_exist(path) else assets.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    E.delete_all_material_expressions(m);m.set_editor_property('blend_mode',blend);m.set_editor_property('two_sided',True)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('used_with_instanced_static_meshes',True);return m
def node(m,kind,x,y,**kw):
    v=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for k,value in kw.items():v.set_editor_property(k,value)
    return v
def custom(m,label,code,refs,x,y,t):
    a=node(m,'Custom',x,y,code=code,description=label,output_type=getattr(u.CustomMaterialOutputType,'CMOT_'+t));pins=[]
    for k in refs:
        p=u.CustomInput();p.set_editor_property('input_name',k);pins.append(p)
    a.set_editor_property('inputs',pins)
    for k,v in refs.items():assert E.connect_material_expressions(v,'',a,k)
    return a
def output(m,nd,pin,port=''):assert E.connect_material_property(nd,port,getattr(u.MaterialProperty,'MP_'+pin))
def common(m):
    return {'P':node(m,'WorldPosition',-900,-350),'Clock':node(m,'Time',-900,-220),'OpticalClock':node(m,'CollectionParameter',-900,-100,collection=day,parameter_name='OpticalClock')}
def displace(m,ref):
    code='float t=OpticalClock>=0?OpticalClock:Clock;float h=0,dx=0,dy=0;\n'+waves+'return float3(0,0,h);'
    output(m,custom(m,'Travelling swell displacement',code,ref,-210,-420,'FLOAT3'),'WORLD_POSITION_OFFSET')
def split(m,source):
    for size,prop in [(True,'EMISSIVE_COLOR'),(False,'OPACITY')]:
        mask=node(m,'ComponentMask',100,0 if size else 150,r=size,g=size,b=size,a=not size)
        assert E.connect_material_expressions(source,'',mask,'Input');output(m,mask,prop)
surf=material('M_MovingSurface',u.BlendMode.BLEND_TRANSLUCENT);c=common(surf);displace(surf,c)
refs=dict(c,Eye=node(surf,'CameraPositionWS',-890,0),Waves=node(surf,'TextureObject',-890,140,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS),
    Probe=node(surf,'TextureObject',-890,260,texture=probe,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))
waterNormal=L.load_asset('/Game/UnderwaterShip/Textures/Environment/T_Water_N');assert waterNormal
refs['WaterNormal']=node(surf,'TextureObject',-1200,520,texture=waterNormal,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
abbey=L.load_asset('/Game/TidePost/OffshoreAbbey/T_AbbeyReflection');assert abbey
refs['Abbey']=node(surf,'TextureObject',-1200,650,texture=abbey,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
refs['MoonMap']=node(surf,'TextureObject',-1000,360,texture=moon,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR if moon.srgb else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
for i,(k,mp) in enumerate([('Downwelling',day),('Enabled',day),('LampPosition',flow),('LampDirection',flow),('Reflection',flow)]):
    refs['Tint' if k=='Downwelling' else k]=node(surf,'CollectionParameter',-900,440+140*i,collection=mp,parameter_name=k)
split(surf,custom(surf,'Snell window and reflected harbour',(r/'Art/Optics/SurfaceFlow.hlsl').read_text().replace('WAVE_SERIES',waves),refs,-235,50,'FLOAT4'))
assert L.save_loaded_asset(surf,False)
def trail_material(name,ring):
    m=material(name,u.BlendMode.BLEND_TRANSLUCENT);ref=common(m)
    if ring:displace(m,ref)
    v=node(m,'PerInstanceCustomData',-940,320,data_index=0,const_default_value=1.);it=node(m,'VertexInterpolator',-650,315);assert E.connect_material_expressions(v,'',it,'')
    vals={'UV':node(m,'TextureCoordinate',-760,42),'Energy':it,'P':ref['P'],'Eye':node(m,'CameraPositionWS',-760,163),'Tint':node(m,'CollectionParameter',-720,560,collection=day,parameter_name='Downwelling')}
    code='''float t=saturate(UV.x),crossfade=sin(saturate(UV.y)*3.14159265);float endfade=sin(t*3.14159265);
float3 view=normalize(Eye-P);float sparkle=.28+.72*pow(saturate(.72+.28*dot(view,normalize(float3(.28,-.59,.76)))),4.);
float broken=.32+.68*smoothstep(-.72,.23,sin(t*20.+P.y*.025)+.55*cos(t*39.+P.x*.027));
float filament=pow(crossfade,4.0);float alpha=saturate(Energy)*(.30*crossfade+.70*filament)*endfade*broken*GAIN;
return float4(Tint.rgb*(float3(.17,.42,.53)+sparkle*float3(.54,.77,.89)+filament*.13),alpha);'''
    m.set_editor_property('refraction_method',u.RefractionMode.RM_INDEX_OF_REFRACTION)
    output(m,node(m,'Constant',235,320,r=1.006 if ring else 1.009),'REFRACTION')
    split(m,custom(m,'Fragmented water highlights',code.replace('GAIN','.78' if ring else '.75'),vals,-220,30,'FLOAT4'));assert L.save_loaded_asset(m,False);return m
wake=trail_material('M_TailEddy',False);ring=trail_material('M_SurfaceWake',True)
def mesh(name,v,tri,uv,mat):
    dm=u.DynamicMesh();buf=u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*p) for p in v],triangles=[u.IntVector(*p) for p in tri],uv0=[u.Vector2D(*p) for p in uv])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf,0,False);path=folder+'/'+name
    if L.does_asset_exist(path):
        sm=L.load_asset(path);u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,sm,u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
    else:
        sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True,enable_collision=False))
    assert sm;sm.set_material(0,mat)
    if name=='SM_WaterInterface':sm.set_editor_property('positive_bounds_extension',u.Vector(2,2,35));sm.set_editor_property('negative_bounds_extension',u.Vector(2,2,35))
    assert L.save_loaded_asset(sm,False);return sm
def axis(lo,hi):
    coords=[lo];a=lo
    while a<hi:
        step=46 if abs(a)<2000 else 83 if abs(a)<3000 else 158
        a=min(hi,a+step);coords.append(a)
    return coords
xs=axis(-5200,5200);ys=axis(-4850,4850);v=[];uv=[];tri=[]
for j,y in enumerate(ys):
    for i,x in enumerate(xs):
        v.append((x,y,0));uv.append((x/400,y/400))
        if i and j:
            k=len(v)-1;n=len(xs);tri.extend([(k-n-1,k,k-n),(k-n-1,k-1,k)])
water=mesh('SM_WaterInterface',v,tri,uv,surf);surface_tris=len(tri)
for isring in [False,True]:
    v=[];tri=[];uv=[]
    for side in [-1,1]:
        start=len(v);segments=38 if isring else 23
        for j in range(segments+1):
            t=j/segments;phase=(.17+t*.81)*math.pi+(0 if side>0 else math.pi)
            for b in [0,.5,1]:
                across=b-.5
                if isring:
                    radius=50+across*7+1.6*math.sin(4*phase)+.8*math.sin(9*phase)
                    v.append((radius*math.cos(phase),radius*.84*math.sin(phase),0))
                else:
                    a=1.15+4.7*t
                    v.append((-100*t,side*(3.1+15*t+3.4*math.sin(a)+across*5),6*t*math.sin(a+side*.45)+across*(4.8+2*t)*math.cos(a)))
                uv.append((t,b))
            if j:
                k=start+j*3
                for b in (0,1):tri.extend([(k+b-3,k+b+1,k+b),(k+b-3,k+b-2,k+b+1)])
    mesh('SM_SurfaceWake' if isring else 'SM_TailEddy',v,tri,uv,ring if isring else wake)
actor=next((a for a in editor.get_all_level_actors() if a.actor_has_tag('TideLiveSurface')),None)
if not actor:actor=editor.spawn_actor_from_class(u.StaticMeshActor,u.Vector(830,-130,1510),u.Rotator())
actor.set_actor_label('Moving sea surface');actor.tags=['TideLiveSurface'];actor.set_folder_path('Tide Post/Reef light')
comp=actor.static_mesh_component;comp.set_static_mesh(water);comp.set_collision_profile_name('NoCollision');comp.set_cast_shadow(False);comp.set_editor_property('translucency_sort_priority',-4)
for path in L.list_assets('/Game/TidePost',recursive=True,include_folder=False):
    if not path.endswith('.M_SubmergedHorizon'):continue
    dome=L.load_asset(path);add=E.get_material_property_input_node(dome,u.MaterialProperty.MP_EMISSIVE_COLOR)
    for nd in E.get_inputs_for_material_expression(dome,add):
        if isinstance(nd,u.MaterialExpressionCustom) and nd.get_editor_property('description')=='Under-surface wave crests':
            nd.set_editor_property('code',(r/'Art/Optics/WaveSurface.hlsl').read_text('utf8'));assert L.save_loaded_asset(dome,False)
assert level.save_current_level()
(r/'Art/Optics/surface_geometry.json').write_text(json.dumps({'triangles':surface_tris,'vertices':len(xs)*len(ys),'mean_height_cm':1510,'wave_modes':len(num),'width_cm':xs[-1]-xs[0],'length_cm':ys[-1]-ys[0]},indent=2),'utf8')
u.log('TIDE_LIVE_SURFACE '+str(surface_tris))
