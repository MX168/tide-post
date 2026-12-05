"""Submit or resume both postal-route creatures with the project's Tripo image workflow."""
from pathlib import Path
import runpy

project=Path(__file__).resolve().parents[1]
art=project/'Art/PostRoute'
names=['BellLimpet','VeilSkate']
if __name__=='__main__':
    manifest=art/'provenance.json'
    if not (manifest.is_file() and all((art/(n+'.glb')).is_file() for n in names)):
        runpy.run_path(str(project/'Tools/tripo_relics.py'),init_globals={
            'art_root':art,'model_names':names,'triangle_budget':27000,
            'cache_root':project/'Saved/Work/Beta029/Tripo','manifest_name':'post_route_tasks.json'})
