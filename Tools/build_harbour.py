"""Run through UnrealEditor-Cmd -run=pythonscript. Bake interchange sources into UE assets."""
from pathlib import Path
import unreal as u, struct,json
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
base='/Game/TidePost'
lib=u.EditorAssetLibrary
lib.make_directory(base+'/Meshes');lib.make_directory(base+'/Audio')
tools=u.AssetToolsHelpers.get_asset_tools()
M=u.MaterialEditingLibrary
matpath=base+'/M_PaperWash'
mat=lib.load_asset(matpath) if lib.does_asset_exist(matpath) else tools.create_asset('M_PaperWash',base,u.Material,u.MaterialFactoryNew())
M.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
def node(kind,x,y,**props):
    n=M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def link(src,dst,pin,out=''):
    assert M.connect_material_expressions(src,out,dst,pin),(src,dst,pin)
def op(kind,a,b,x,y):
    v=node(kind,x,y);link(a,v,'A');link(b,v,'B');return v
col=node('VertexColor',-950,0)
phase=node('VectorParameter',-950,170,parameter_name='Wash',default_value=u.LinearColor(1,1,1,1))
paint=op('Multiply',col,phase,-690,0)
# The same master carries paper grain at arm's length and the tide colour into the skyline.
uv=node('WorldPosition',-1200,600);fac=node('Constant',-1200,720,r=.145)
scaled=op('Multiply',uv,fac,-980,600)
dot=op('DotProduct',scaled,node('Constant3Vector',-980,750,constant=u.LinearColor(.73,1.31,1.87,1)),-750,600)
grain=node('Sine',-570,600);link(dot,grain,'Input')
grain=op('Add',op('Multiply',grain,node('Constant',-540,710,r=.035),-360,580),node('Constant',-360,740,r=.97),-180,580)
paint=op('Multiply',paint,grain,-170,0)
fres=node('Fresnel',-650,310,exponent=5.5)
rim=op('Multiply',fres,node('ScalarParameter',-650,430,parameter_name='Edge',default_value=.075),-400,300)
last=op('Add',paint,rim,50,0)
M.connect_material_property(last,'',u.MaterialProperty.MP_EMISSIVE_COLOR);lib.save_loaded_asset(mat)
for path in sorted((root/'Art').glob('*.glb')):
    name=path.stem;target=base+'/Meshes/'+name
    if lib.does_asset_exist(target):continue
    data=path.read_bytes();n=struct.unpack_from('<I',data,12)[0];desc=json.loads(data[20:20+n]);buf=data[28+n:]
    pos,colors=desc['bufferViews'];v=[u.Vector(-z*100,x*100,y*100) for x,y,z in struct.iter_unpack('<fff',buf[:pos['byteLength']])]
    cs=[u.LinearColor(r/255,g/255,b/255,1) for r,g,b,a in struct.iter_unpack('BBBB',buf[colors['byteOffset']:])]
    indices=[u.IntVector(i,i+1,i+2) for i in range(0,len(v),3)]
    b=u.GeometryScriptSimpleMeshBuffers(vertices=v,uv0=[u.Vector2D(0,0),u.Vector2D(1,0),u.Vector2D(0,1)]*(len(v)//3),vertex_colors=cs,triangles=indices)
    dm=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,b,0,False)
    opt=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_collision=False)
    mesh,out=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,target,opt)
    assert mesh, target
    mesh.set_material(0,mat);lib.save_loaded_asset(mesh);u.log('TIDE_MODEL '+name)
exec((root/'Tools'/'build_input.py').read_text(encoding='utf8'),{})
dtpath='/Game/TidePost/DT_Records'
dt=lib.load_asset(dtpath) if lib.does_asset_exist(dtpath) else None
if not dt:
    factory=u.DataTableFactory();factory.struct=u.load_object(None,'/Script/TidePost.TideStory')
    dt=tools.create_asset('DT_Records',base,u.DataTable,factory)
assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(dt,(root/'Art'/'Stories.json').read_text(encoding='utf8'))
lib.save_loaded_asset(dt)
for src in (root/'Art').glob('*.wav'):
    if lib.does_asset_exist(base+'/Audio/'+src.stem):continue
    task=u.AssetImportTask();task.filename=str(src);task.destination_path=base+'/Audio';task.automated=True;task.save=True;tools.import_asset_tasks([task])
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
map_path=base+'/Harbour'
if lib.does_asset_exist(map_path):level.load_level(map_path)
else:assert level.new_level(map_path)
for a in actors.get_all_level_actors():
    if 'TideSet' in [str(x) for x in a.tags]:actors.destroy_actor(a)
def spawn(cls,at,yaw):
    return actors.spawn_actor_from_class(cls,u.Vector(*at),u.Rotator(yaw=yaw))
def place(name,at=(0,0,0),yaw=0,scale=1):
    obj=lib.load_asset(base+'/Meshes/SM_TP_'+name);assert obj,name
    a=spawn(u.StaticMeshActor,at,yaw);a.static_mesh_component.set_editor_property('static_mesh',obj)
    a.set_actor_scale3d(u.Vector(scale,scale,scale));a.set_actor_label(name);a.tags=['TideSet',name]
    a.static_mesh_component.set_cast_shadow(False)
    a.set_folder_path('Tide Post/Harbour');return a
for name in ['WaterColumn','Silt','Reef','Drift','ObservationDeck']:place(name)
place('NozzleTower',(2000,810,-140),-10,1.13)
place('SodaShrine',(235,320,-12),-32,.95)
place('Wreck',(1540,-850,-183),8,1)
start=spawn(u.PlayerStart,(0,0,5),0);start.tags=['TideSet']
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(u.Vector(0,0,121),u.Rotator(pitch=1,yaw=0))
assert level.save_current_level()
u.log('TIDE_HARBOUR_READY')







