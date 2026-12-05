from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();M=u.MaterialEditingLibrary
base='/Game/TidePost/Tripo'
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def ingest(p,dst,opts=None):
    L.make_directory(dst)
    task=u.AssetImportTask();task.filename=str(p);task.destination_path=dst;task.automated=True;task.save=True;task.replace_existing=True
    if opts:task.options=opts;task.factory=u.FbxFactory()
    tools.import_asset_tasks([task])
    return L.load_asset(dst+'/'+p.stem)
for d in sorted(globals().get('prepared_dir',root/'Art/Tripo/Prepared').iterdir()):
    if globals().get('only_species') and d.name not in only_species:continue
    name=d.name;dst=base+'/'+name;L.make_directory(dst)
    n='M_TP_'+name
    mat=L.load_asset(dst+'/'+n) if L.does_asset_exist(dst+'/'+n) else tools.create_asset(n,dst,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(mat);mat.set_editor_property('two_sided',name in ('EchoBell','PaperRay','ProofCrab','ScarletFan','ReefLionfish','CarnationCoral','LyretailAnthias'))
    for j,k in enumerate(('BC','ORM','N')):
        p=next(d.glob('*_'+k+'.*'));t=ingest(p,dst);assert t,p
        t.set_editor_property('max_texture_size',4096 if name in ('WatchLedger','DispatchBag','PocketCompass','WritingDesk','SaltAbbey') else 2048 if name in ('MailPacket','DispatchFolio','ScarletFan','TableCoral','CarnationCoral','BlueNudibranch','ReefLionfish','HumpbackWhale','GiantSquid','GiantReefOctopus','OceanGreenTurtle','BottlenoseDolphin') else 1024 if name!='Stamp' else 512)
        if k=='N':t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP);t.set_editor_property('flip_green_channel',True)
        elif k=='ORM':t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property('srgb',k=='BC');L.save_loaded_asset(t,False)
        nd=M.create_material_expression(mat,u.MaterialExpressionTextureSample,-420,-100+240*j);nd.texture=t
        nd.sampler_type={'BC':u.MaterialSamplerType.SAMPLERTYPE_COLOR,'N':u.MaterialSamplerType.SAMPLERTYPE_NORMAL,'ORM':u.MaterialSamplerType.SAMPLERTYPE_MASKS}[k]
        for out,prop in {'BC':[('RGB','BASE_COLOR')],'N':[('RGB','NORMAL')],'ORM':[('R','AMBIENT_OCCLUSION'),('G','ROUGHNESS'),('B','METALLIC')]}[k]:
            assert M.connect_material_property(nd,out,getattr(u.MaterialProperty,'MP_'+prop))
    L.save_loaded_asset(mat)
    ui=u.FbxImportUI();ui.automated_import_should_detect_type=False;ui.import_mesh=True;ui.import_as_skeletal=False;ui.import_materials=False;ui.import_textures=False;ui.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    # Keep each final mesh and its texture set together.
    mesh=ingest(next(d.glob('*.fbx')),dst,ui);assert mesh,name
    for i in range(len(mesh.static_materials)):mesh.set_material(i,mat)
    L.save_loaded_asset(mesh);u.log('TIDE_TRIPO '+name+' '+str(mesh.get_bounding_box()))



