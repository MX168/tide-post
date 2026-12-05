from pathlib import Path
import json, unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary
E=u.MaterialEditingLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/TidePost/Life'
L.make_directory(folder)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def reef_material(kind):
    path=folder+'/M_Reef'+kind
    mat=L.load_asset(path) if L.does_asset_exist(path) else assets.create_asset('M_Reef'+kind,folder,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('used_with_skeletal_mesh',True)
    E.delete_all_material_expressions(mat)
    for i,(suffix,sampler,pins) in enumerate([('B','COLOR',[('RGB','BASE_COLOR')]),('N','NORMAL',[('RGB','NORMAL')]),('ORM','MASKS',[('G','ROUGHNESS'),('B','METALLIC')])]):
        tex=L.load_asset('/Game/UnderwaterShip/Textures/Creatures/T_'+kind+'_'+suffix)
        node=E.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*220)
        node.set_editor_property('texture',tex)
        node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+(('COLOR' if tex.srgb else 'LINEAR_COLOR') if suffix=='ORM' and tex.compression_settings!=u.TextureCompressionSettings.TC_MASKS else sampler)))
        for channel,pin in pins:assert E.connect_material_property(node,channel,getattr(u.MaterialProperty,'MP_'+pin))
    assert L.save_loaded_asset(mat,False)
    return mat
selected=globals().get('only_species',[])
mat=reef_material('Fish') if not selected or any(s.startswith('Shoal') for s in selected) else None
star=reef_material('Starfish') if not selected or 'Starfish' in selected else None
for name in json.loads((root/'Art/Life/bindings.json').read_text()):
    if globals().get('only_species') and name not in only_species:continue
    dest=folder+'/'+name
    L.make_directory(dest)
    if globals().get('refresh_meshes') or not L.does_asset_exist(dest+'/SK_'+name):
        opts=u.FbxImportUI()
        opts.automated_import_should_detect_type=False
        opts.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
        opts.import_as_skeletal=True;opts.import_mesh=True;opts.import_animations=True
        if L.does_asset_exist(dest+'/SK_'+name):opts.skeleton=L.load_asset(dest+'/SK_'+name).skeleton
        opts.import_materials=False;opts.import_textures=False;opts.create_physics_asset=False
        task=u.AssetImportTask()
        task.filename=str(root/'Art/Life'/name/('SK_'+name+'.fbx'))
        task.destination_path=dest;task.automated=True;task.save=True
        task.options=opts;task.factory=u.FbxFactory();task.replace_existing=True
        assets.import_asset_tasks([task])
    mesh=L.load_asset(dest+'/SK_'+name)
    surf=mat if name.startswith('Shoal') or name=='Starfish' else L.load_asset('/Game/TidePost/Tripo/'+name+'/M_TP_'+name)
    if name=='Starfish':surf=star
    surf.set_editor_property('used_with_skeletal_mesh',True)
    assert L.save_loaded_asset(surf,False)
    slots=list(mesh.materials)
    for i,s in enumerate(slots):
        s=s.copy();s.material_interface=surf;slots[i]=s
    mesh.set_editor_property('materials',slots)
    assert L.save_loaded_asset(mesh,False)
    for p in L.list_assets(dest):
        anim=L.load_asset(p)
        if isinstance(anim,u.AnimSequence) and anim.get_name() not in ('AN_'+name,'AN_'+name+'_Touch'):
            if L.does_asset_exist(dest+'/AN_'+name):
                # The idle cycle was already imported with this skeleton.
                continue
            assert L.rename_asset(p,dest+'/AN_'+name)
    touch='AN_'+name+'_Touch'
    f=root/'Art/Life'/name/(touch+'.fbx')
    if f.exists() and not L.does_asset_exist(dest+'/'+touch):
        opts=u.FbxImportUI();opts.automated_import_should_detect_type=False
        opts.mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION;opts.import_as_skeletal=False
        opts.import_mesh=False;opts.import_animations=True;opts.skeleton=mesh.skeleton
        task=u.AssetImportTask();task.filename=str(f);task.destination_path=dest;task.destination_name=touch
        task.automated=True;task.save=True;task.options=opts;task.factory=u.FbxFactory();assets.import_asset_tasks([task])
        found=[L.load_asset(p) for p in task.imported_object_paths];clip=next(a for a in found if isinstance(a,u.AnimSequence))
        if clip.get_name()!=touch:assert L.rename_asset(clip.get_path_name(),dest+'/'+touch)
    assert L.save_directory(dest,only_if_is_dirty=False,recursive=True)
u.log('REEF_IMPORT_COMPLETE')
