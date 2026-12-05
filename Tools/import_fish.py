from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
base='/Game/TidePost/Fish'
lib=u.EditorAssetLibrary
lib.make_directory(base)
tools=u.AssetToolsHelpers.get_asset_tools()
def import_file(src,opts=None):
    task=u.AssetImportTask()
    task.filename=str(src);task.destination_path=base;task.automated=True;task.save=True;task.replace_existing=True
    if opts:
        task.options=opts;task.factory=u.FbxFactory()
    tools.import_asset_tasks([task])
    u.log('TIDE_IMPORT '+str(task.imported_object_paths))
    return [lib.load_asset(p) for p in task.imported_object_paths]
src=root/'Art/Fish'
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
if not lib.does_asset_exist(base+'/SK_MS03'):
    ui=u.FbxImportUI()
    ui.automated_import_should_detect_type=False;ui.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
    ui.import_as_skeletal=True;ui.import_mesh=True;ui.import_animations=True;ui.import_materials=False;ui.import_textures=False
    import_file(src/'SK_MS03.fbx',ui)
    assert lib.save_directory(base,only_if_is_dirty=False,recursive=True)
mesh=lib.load_asset(base+'/SK_MS03')
assert isinstance(mesh,u.SkeletalMesh),str(lib.list_assets(base))
tex={}
for k in ('basecolor','normal','rm'):
    p=next(src.glob('*_'+k+'.*'))
    t=lib.load_asset(base+'/'+p.stem) if lib.does_asset_exist(base+'/'+p.stem) else import_file(p)[0]
    t.set_editor_property('max_texture_size',2048)
    if k=='normal':
        t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property('flip_green_channel',True)
    if k=='rm':t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    t.set_editor_property('srgb',k=='basecolor');lib.save_loaded_asset(t);tex[k]=t
M=u.MaterialEditingLibrary
for index,slot in enumerate(mesh.materials):
    orig=str(slot.material_slot_name).lower()
    kind='Gear' if 'gear' in orig else 'Mouth' if 'mouth' in orig else 'Body'
    n='M_MS03_'+kind
    mat=lib.load_asset(base+'/'+n) if lib.does_asset_exist(base+'/'+n) else tools.create_asset(n,base,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('used_with_skeletal_mesh',True)
    M.delete_all_material_expressions(mat)
    def node(cls,x,y,**props):
        nd=M.create_material_expression(mat,getattr(u,'MaterialExpression'+cls),x,y)
        for key,val in props.items():nd.set_editor_property(key,val)
        return nd
    def prop(nd,out,key):assert M.connect_material_property(nd,out,getattr(u.MaterialProperty,'MP_'+key))
    if kind=='Body':
        for j,k in enumerate(tex):
            nd=node('TextureSample',-500,j*240,texture=tex[k])
            if k=='basecolor':prop(nd,'RGB','BASE_COLOR')
            if k=='normal':
                nd.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                prop(nd,'RGB','NORMAL')
            if k=='rm':
                nd.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
                prop(nd,'G','ROUGHNESS');prop(nd,'B','METALLIC')
    else:
        colour=(.28,.18,.075) if kind=='Gear' else (.033,.008,.012)
        prop(node('Constant3Vector',-450,0,constant=u.LinearColor(*colour,1)),'','BASE_COLOR')
        prop(node('Constant',-450,160,r=.78 if kind=='Gear' else .05),'','METALLIC')
        prop(node('Constant',-450,270,r=.36 if kind=='Gear' else .54),'','ROUGHNESS')
    lib.save_loaded_asset(mat)
    mats=list(mesh.materials);copy=mats[index].copy();copy.material_interface=mat;mats[index]=copy;mesh.set_editor_property('materials',mats)
    u.log('TIDE_SLOT '+orig+' '+kind)
assert lib.save_loaded_asset(mesh,False)
for p in lib.list_assets(base):
    o=lib.load_asset(p)
    if isinstance(o,u.AnimSequence):
        u.log('TIDE_SWIM '+p+' '+str(o.get_play_length()))
        if o.get_name()!='AN_MS03_Swim':assert lib.rename_asset(p,base+'/AN_MS03_Swim')
u.log('TIDE_FISH_BOUNDS '+str(mesh.get_bounds()))




