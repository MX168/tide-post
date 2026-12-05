"""Create the two batched meshes and their water materials for Harbour."""
import unreal as u
L=u.EditorAssetLibrary
E=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/TidePost/Drift';L.make_directory(folder)
def material(name):
    path=folder+'/'+name
    m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    E.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    return m
def node(m,n,x,y,**kw):
    a=E.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y)
    for k,v in kw.items():a.set_editor_property(k,v)
    return a
def output(m,src,key,channel=''):
    assert E.connect_material_property(src,channel,getattr(u.MaterialProperty,'MP_'+key))
def shader(m,code,refs,t,y):
    a=node(m,'Custom',-140,y,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_'+t))
    pins=[]
    for k in refs:
        p=u.CustomInput();p.set_editor_property('input_name',k);pins.append(p)
    a.set_editor_property('inputs',pins)
    for k,v in refs.items():assert E.connect_material_expressions(v,'',a,k)
    return a
def mesh(name,dm,mat):
    path=folder+'/'+name
    if L.does_asset_exist(path):sm=L.load_asset(path)
    else:
        sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=False,enable_collision=False))
    assert sm
    sm.set_material(0,mat);assert L.save_loaded_asset(sm,False)
b=material('M_RisingAir')
b.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
b.set_editor_property('translucency_lighting_mode',next(getattr(u.TranslucencyLightingMode,k) for k in dir(u.TranslucencyLightingMode) if "SURFACE" in k and "PIXEL" in k))
b.set_editor_property('refraction_method',u.RefractionMode.RM_INDEX_OF_REFRACTION)
b.set_editor_property('refraction_depth_bias',.07)
normal=node(b,'PixelNormalWS',-600,-120);eye=node(b,'CameraVectorWS',-600,120)
refs={'N':normal,'V':eye}
glints=shader(b,'''float3 n=normalize(N),v=normalize(V);float3 r=reflect(-v,n);float f=pow(1.-saturate(dot(n,v)),2.4);float s=pow(saturate(dot(r,normalize(float3(-.25,-.39,.89)))),18.);float under=pow(saturate(dot(r,normalize(float3(.50,.32,-.80)))),24.);return f*float3(.16,.28,.37)+s*float3(1.20,1.40,1.52)+under*float3(.12,.19,.22);''',refs,'FLOAT3',-200)
opacity=shader(b,'''float f=pow(1.-saturate(dot(normalize(N),normalize(V))),2.3);float3 r=reflect(-normalize(V),normalize(N));float shine=pow(saturate(dot(r,normalize(float3(-.25,-.39,.89)))),18.);return saturate(.044+.51*f+.35*shine);''',refs,'FLOAT1',100)
output(b,glints,'EMISSIVE_COLOR');output(b,opacity,'OPACITY')
output(b,node(b,'Constant3Vector',-140,330,constant=u.LinearColor(.11,.19,.23,1)),'BASE_COLOR')
for i,(k,x) in enumerate([('REFRACTION',.92),('ROUGHNESS',.11),('SPECULAR',.48)]):output(b,node(b,'Constant',-130,490+i*95,r=x),k)
assert L.save_loaded_asset(b,False)
dm=u.DynamicMesh()
u.GeometryScript_Primitives.append_sphere_lat_long(dm,u.GeometryScriptPrimitiveOptions(),u.Transform(),50.,12,16)
mesh('SM_AirLens',dm,b)
f=material('M_CurrentFlake');f.set_editor_property('two_sided',True)
rand=node(f,'PerInstanceRandom',-720,20)
tone=shader(f,'return lerp(float3(.31,.40,.43),float3(.68,.73,.72),R);',{'R':rand},'FLOAT3',0)
output(f,tone,'BASE_COLOR');output(f,node(f,'Constant',-180,180,r=.88),'ROUGHNESS')
output(f,node(f,'Constant',-180,290,r=.14),'SPECULAR')
output(f,node(f,'Constant3Vector',-180,390,constant=u.LinearColor(.014,.021,.025,1)),'EMISSIVE_COLOR')
assert L.save_loaded_asset(f,False)
# Slight central fold and an uneven six-sided outline keep slivers from reading as square sprites.
vertices=[(0,0,6),(-48,-6,0),(-22,-32,1),(19,-26,-2),(49,-7,0),(24,25,-3),(-29,29,1)]
v=[u.Vector(*x) for x in vertices]
tri=[u.IntVector(0,k,1+k%6) for k in range(1,7)]
uv=[u.Vector2D(.5+x/100,.5+y/100) for x,y,z in vertices]
norms=[u.Vector(0,0,1) for _ in vertices]
dm=u.DynamicMesh()
u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,u.GeometryScriptSimpleMeshBuffers(vertices=v,triangles=tri,uv0=uv,normals=norms),0,False)
mesh('SM_CurrentFlake',dm,f)
u.log('TIDE_DRIFT_ASSETS_READY')
