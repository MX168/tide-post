from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));L=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
files=sorted((r/'Art/Cinema/Screen').glob('T_Cine*.jpg'));assert len(files)==45
for p in files:
 t=u.AssetImportTask();t.filename=str(p);t.destination_path='/Game/TidePost/Cinema/Screen';t.automated=True;t.replace_existing=True;t.save=True;tools.import_asset_tasks([t]);tex=L.load_asset(t.imported_object_paths[0])
 tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS);tex.set_editor_property('never_stream',True);L.save_loaded_asset(tex,False)
u.log('TIDE_PROJECTOR_READY')