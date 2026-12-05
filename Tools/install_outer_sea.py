"""Author the two skinned jelly surfaces and place the fixed, depth-tested offshore flank."""
from pathlib import Path
import os
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art=project/'Art/OuterSea'
folder='/Game/TidePost/OuterSea'
assets=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
prop=u.MaterialProperty
lib.make_directory(folder)

def import_asset(path, mesh=False):
    task=u.AssetImportTask()
    task.filename=str(path);task.destination_path=folder;task.automated=True;task.save=True;task.replace_existing=True
    if mesh:
        u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
        options=u.FbxImportUI();options.automated_import_should_detect_type=False
        options.import_as_skeletal=False;options.import_mesh=True;options.import_materials=False;options.import_textures=False
        options.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.auto_generate_collision=False
        task.options=options;task.factory=u.FbxFactory()
    assets.import_asset_tasks([task])
    obj=lib.load_asset(folder+'/'+path.stem)
    assert obj,path
    return obj

def material(name,unlit=False):
    path=folder+'/'+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True);mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT if unlit else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    if not unlit:
        mat.set_editor_property('used_with_skeletal_mesh',True)
        mat.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    return mat

def node(m,name,x,y,**props):
    n=edit.create_material_expression(m,getattr(u,'MaterialExpression'+name),x,y)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n

def expr(m,label,code,inputs,dimension,y):
    n=node(m,'Custom',-240,y,description=label,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+dimension))
    pins=[]
    for name in inputs:
        p=u.CustomInput();p.set_editor_property('input_name',name);pins.append(p)
    n.set_editor_property('inputs',pins)
    for name,(src,pin) in inputs.items(): assert edit.connect_material_expressions(src,pin,n,name)
    return n

def connect(m,output,channel,pin=''):
    assert edit.connect_material_property(output,pin,getattr(prop,'MP_'+channel))

def sample(m,tex,kind,y):
    assert tex
    return node(m,'TextureSample',-650,y,texture=tex,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))

def save(obj):
    assert lib.save_loaded_asset(obj,False),obj

def skeletal_jelly(species):
    target='/Game/TidePost/Life/'+species
    name='SK_'+species
    previous=lib.load_asset(target+'/'+name)
    skeleton=previous.skeleton
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    task=u.AssetImportTask()
    task.filename=str(art/species/(name+'.fbx'));task.destination_path=target;task.destination_name=name
    task.automated=True;task.save=True;task.replace_existing=True;task.replace_existing_settings=True
    options=u.FbxImportUI()
    options.automated_import_should_detect_type=False
    options.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
    options.import_as_skeletal=True;options.import_mesh=True;options.skeleton=skeleton
    options.import_animations=False;options.import_materials=False;options.import_textures=False
    options.create_physics_asset=False

    task.options=options;task.factory=u.FbxFactory()
    assets.import_asset_tasks([task])
    mesh=lib.load_asset(target+'/'+name)
    assert mesh.skeleton==skeleton and task.imported_object_paths,(species,task.imported_object_paths)
    ses=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    assert ses.regenerate_lod(mesh,3,False,True)
    counts=[ses.get_num_verts(mesh,i) for i in range(3)]
    assert counts[0]>counts[1]>counts[2]>0,(species,counts)
    u.log('JELLY_MESH '+species+' '+str(counts)+' '+mesh.skeleton.get_path_name())
    return mesh

def tissue_texture(species,kind):
    tex=import_asset(art/('T_'+species+'_'+kind+'.png'))
    mode={'Albedo':'TC_DEFAULT','FineNormal':'TC_NORMALMAP','RoughnessAO':'TC_MASKS','Tissue':'TC_MASKS'}[kind]
    tex.set_editor_property('compression_settings',getattr(u.TextureCompressionSettings,mode))
    tex.set_editor_property('srgb',kind=='Albedo')
    tex.set_editor_property('max_texture_size',1024)
    save(tex)
    return tex

for species in (() if os.getenv('TIDE_ONLY_FAR_EYE') else ('EchoBell','MoonJelly')):
    sk=skeletal_jelly(species)
    m=material('M_'+species+'_Membrane')
    bc=sample(m,tissue_texture(species,'Albedo'),'COLOR',-430)
    normal=sample(m,tissue_texture(species,'FineNormal'),'NORMAL',-215)
    orm=sample(m,tissue_texture(species,'RoughnessAO'),'MASKS',0)
    tissue_s=sample(m,tissue_texture(species,'Tissue'),'MASKS',200)
    rim=node(m,'Fresnel',-660,440,exponent=2.8,base_reflect_fraction=.015)
    palette='float3(.45,.18,.080)' if species=='EchoBell' else 'float3(.38,.16,.35)'
    pigment=expr(m,'Light transmitted through pigmented tissue',
        'float3 gel=pow(max(Alb,0.),.87); return lerp(gel,'+palette+',.22*T.b);',
        {'Alb':(bc,'RGB'),'T':(tissue_s,'RGB')},'3',-360)
    connect(m,pigment,'BASE_COLOR');connect(m,normal,'NORMAL','RGB')
    rough=expr(m,'Wet tissue roughness','return .21+.50*O.g;',{'O':(orm,'RGB')},'1',-120)
    connect(m,rough,'ROUGHNESS')
    spec=node(m,'Constant',-245,-25,r=.12)
    connect(m,spec,'SPECULAR')
    opacity=expr(m,'Thin bell and denser radial organs','return saturate(.10+.42*T.g+.13*R+.09*T.r+.30*T.b);',{'T':(tissue_s,'RGB'),'R':(rim,'')},'1',120)
    connect(m,opacity,'OPACITY')
    glow=expr(m,'Filtered fill through the membrane','return C*(.15+.24*T.g+.26*T.b)+float3(.022,.055,.068)*(R*.54+T.r*.47);',{'C':(pigment,''),'T':(tissue_s,'RGB'),'R':(rim,'')},'3',320)
    connect(m,glow,'EMISSIVE_COLOR');save(m)
    slots=list(sk.materials)
    for i,slot in enumerate(slots):
        v=slot.copy();v.material_interface=m;slots[i]=v
    sk.set_editor_property('materials',slots);save(sk)

flank=import_asset(art/'SM_AbyssFlank.fbx',True)
tex=import_asset(art/'T_AbyssFlank.png');tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP);tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
tex.set_editor_property('max_texture_size',2048);save(tex)
m=material('M_DistantAbyssEye',True)
uv=node(m,'TextureCoordinate',-650,-150)
bc=sample(m,tex,'COLOR',-460)
# The iris retains its fine detail. Only the skin surrounding the lids samples a coarse mip.
soft=node(m,'TextureSample',-660,-640,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR,
          mip_value_mode=u.TextureMipValueMode.TMVM_MIP_LEVEL,const_mip_value=6)
vis=node(m,'ScalarParameter',-650,100,parameter_name='TideVisibility',default_value=0.)
spread=expr(m,'Optical distance from the eyelids',
    'return length((UV-float2(.500,.507))/float2(.359,.237));',{'UV':(uv,'')},'1',-520)
colour=expr(m,'Visible iris and defocused peripheral hide',
    'float blur=smoothstep(.39,.89,D); float3 skin=sqrt(max(lerp(Alb,Soft,blur),0.)); '
    'float grain=dot(skin,float3(.22,.60,.18)); '
    'return float3(.0024,.009,.017)+skin*float3(.18,.30,.41)+grain*grain*float3(.074,.13,.17);',
    {'Alb':(bc,'RGB'),'Soft':(soft,'RGB'),'D':(spread,'')},'3',-230)
connect(m,colour,'EMISSIVE_COLOR')
fade=expr(m,'Eyelids fading into open water',
    'float soft=1.-smoothstep(.42,1.06,D); return saturate(V*soft*soft*(.84+.16*soft));',
    {'D':(spread,''),'V':(vis,'')},'1',30)
connect(m,fade,'OPACITY');save(m)
flank.set_material(0,m);save(flank)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
for a in actors.get_all_level_actors():
    tag=a.get_actor_label()+' '+a.get_class().get_name()
    if any(x in tag.lower() for x in ('jelly','medus','fish','octopus','whale','squid','crab')): u.log('PELAGIC_ACTOR '+tag)
items=[a for a in actors.get_all_level_actors() if a.actor_has_tag('DistantAbyssEye')]
assert len(items)<=1
actor=items[0] if items else actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(5180,640,850),u.Rotator())
actor.set_actor_label('Abyssal eye beyond the outer reef');actor.set_folder_path('Tide Post/Outer Sound')
actor.tags=['DistantAbyssEye']
actor.set_actor_location_and_rotation(u.Vector(5180,640,850),u.Rotator(yaw=7),False,True)
actor.set_actor_scale3d(u.Vector(1,1.18,1.18))
comp=actor.static_mesh_component;comp.set_static_mesh(flank);comp.set_material(0,m)
comp.set_collision_profile_name('NoCollision');comp.set_cast_shadow(False);comp.set_editor_property('translucency_sort_priority',-5)
assert level.save_current_level()
u.log('TIDE_OUTER_SEA_READY '+str(flank.get_bounding_box()))
