"""Generate the isolated marine specimens using Tripo. Interrupted jobs use the work cache."""
from pathlib import Path
import json,runpy
r=Path(__file__).resolve().parents[1];art=r/'Art/ReefGarden'
names=['ScarletFan','CarnationCoral','TableCoral','ReefLionfish','LyretailAnthias','BlueNudibranch','SilverGlassfish','BlueGreenChromis','LongfinBannerfish','YellowtailScad','SpottedReefGoby']
if all((art/(n+'.glb')).is_file() for n in names) and (art/'provenance.json').is_file():
 if set(names)<=set(json.loads((art/'provenance.json').read_text('utf8'))):raise SystemExit(0)
runpy.run_path(str(r/'Tools/tripo_relics.py'),init_globals={'art_root':art,'model_names':names,'triangle_budget':26000,
 'cache_root':r/'Saved/Work/WaterBake','manifest_name':'reef_garden_jobs.json'})


