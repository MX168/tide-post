"""Import the prepared reef species, including optional contact clips, using the normal UE pipeline."""
from pathlib import Path
import runpy,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
prepared=root/'Art/ReefGarden/Prepared'
chosen=globals().get('garden_selection') or sorted(d.name for d in prepared.iterdir() if d.is_dir())
runpy.run_path(str(root/'Tools/import_tripo.py'),init_globals={'prepared_dir':prepared,'only_species':chosen})
runpy.run_path(str(root/'Tools/import_reef_life.py'),init_globals={'only_species':chosen})
u.log('GARDEN_IMPORT_COMPLETE '+str(chosen))
