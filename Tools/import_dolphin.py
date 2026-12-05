"""Import the authored PBR bottlenose mesh, skeleton and swim cycle into UE."""
from pathlib import Path
import runpy, unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
prepared=root/'Art/Dolphin/Prepared'
name='BottlenoseDolphin'
assert (prepared/name/('SM_TP_'+name+'.fbx')).is_file()
assert (root/'Art/Life'/name/('SK_'+name+'.fbx')).is_file()
runpy.run_path(str(root/'Tools/import_tripo.py'),init_globals={
    'prepared_dir':prepared,'only_species':[name]})
runpy.run_path(str(root/'Tools/import_reef_life.py'),init_globals={
    'only_species':[name]})
library=u.EditorAssetLibrary
folder='/Game/TidePost/Life/'+name
mesh=library.load_asset(folder+'/SK_'+name)
clip=library.load_asset(folder+'/AN_'+name)
binding=__import__('json').loads((root/'Art/Life/bindings.json').read_text(encoding='utf8'))[name]
assert mesh and clip and mesh.get_editor_property('skeleton')==clip.get_editor_property('skeleton')
assert binding['bones']>=8 and clip.get_play_length()>1.2
assert library.save_directory('/Game/TidePost/Tripo/'+name,only_if_is_dirty=False,recursive=True)
assert library.save_directory(folder,only_if_is_dirty=False,recursive=True)
u.log('TIDE_DOLPHIN_IMPORTED bones=%d cycle=%.3fs mesh=%s' % (
    binding['bones'],clip.get_play_length(),mesh.get_path_name()))
