"""Submit the isolated wildlife references to Tripo and resume their tasks after interruption."""
from pathlib import Path
import json,runpy
project=Path(__file__).resolve().parents[1]
art=project/'Art/Pelagic'
names=list(json.loads((art/'reference_prompts.json').read_text('utf-8-sig')))
if (art/'provenance.json').exists() and all((art/(name+'.glb')).exists() for name in names):
    if set(names)==set(json.loads((art/'provenance.json').read_text('utf8'))):
        raise SystemExit(0)
runpy.run_path(str(project/'Tools/tripo_relics.py'),init_globals={'art_root':art,'model_names':names,'triangle_budget':40000,
    'cache_root':project/'Saved/Work/Beta026/Tripo','manifest_name':'pelagic_jobs.json'})