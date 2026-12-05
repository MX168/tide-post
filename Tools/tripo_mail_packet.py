"""Submit missing maritime mail models to Tripo. The delivered GLBs work offline."""
from pathlib import Path
import json,runpy
r=Path(__file__).resolve().parents[1];art=r/'Art/Mailroom'
names=['MailPacket','DispatchFolio']
if all((art/(name+'.glb')).is_file() for name in names) and (art/'provenance.json').is_file():
    done=json.loads((art/'provenance.json').read_text('utf8'))
    if all(name in done for name in names):print('Both Tripo models are available locally.');raise SystemExit(0)
runpy.run_path(str(r/'Tools/tripo_relics.py'),init_globals={
    'art_root':art,'model_names':names,'triangle_budget':26000,
    'cache_root':r/'Saved/Work/Beta023','manifest_name':'mail_tripo_task.json'})
