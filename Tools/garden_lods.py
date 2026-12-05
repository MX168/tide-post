"""Build three native skeletal LODs while preserving the original skinned source LOD."""
from pathlib import Path
import json,unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));report={}
L=u.EditorAssetLibrary;ses=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
art=globals().get('species_art',r/'Art/ReefGarden')
for n in json.loads((art/'provenance.json').read_text('utf8')):
    if globals().get('only_species') and n not in only_species:continue
    sm=L.load_asset('/Game/TidePost/Life/'+n+'/SK_'+n);assert sm,n
    assert ses.regenerate_lod(sm,3,False,False),n
    assert L.save_loaded_asset(sm,False)
    counts=[ses.get_num_verts(sm,i) for i in range(3)]
    assert counts[0]>counts[1]>counts[2]>0,(n,counts)
    report[n]=counts
target=art/'mesh_lods.json'
existing=json.loads(target.read_text('utf8')) if target.is_file() else {}
existing.update(report);target.write_text(json.dumps(existing,indent=2),'utf8')
u.log('GARDEN_LODS '+str(report))
