"""Rebuild the salt abbey from the art-direction image with the original Tripo receipt."""
from pathlib import Path
import runpy
r=Path(__file__).resolve().parents[1]
runpy.run_path(str(r/'Tools/tripo_relics.py'),init_globals={'art_root':r/'Art/OffshoreAbbey','model_names':['SaltAbbey'],'triangle_budget':100000,'cache_root':r/'Saved/Work/Beta026/Tripo','manifest_name':'abbey_jobs.json'})