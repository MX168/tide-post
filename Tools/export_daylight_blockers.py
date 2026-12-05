"""Dump low-LOD triangles used by the optical depth atlas. The source level remains unmodified."""
import array,gzip,json,unreal as u
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));work=r/'Saved/Work/WaterBake';work.mkdir(parents=True,exist_ok=True)
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
verts=array.array('f');groups=[];cache={}
for a in actors.get_all_level_actors():
 if not isinstance(a,u.StaticMeshActor):continue
 n=a.get_actor_label()
 asset=a.static_mesh_component.static_mesh
 if not asset:continue
 ship=n.startswith('Ship ') and 'Rope' not in n and 'Flag' not in n
 bedding=n.startswith(('NQ Mail boards','NQ Hold boards','NQ Dead letter pigeonholes','NQ Salvaged','NQ Locker for','NQ Mail desk','NQ Chart desk'))
 reef=n.startswith(('Outer Reef limestone arch','Reef rubble','Shelf rock','Outer Reef sand channels')) or n=='ObservationDeck' or a.actor_has_tag('GardenSubstrate')
 if not (ship or bedding or reef):continue
 t=a.static_mesh_component.get_world_transform();key=asset.get_path_name()
 if key not in cache:
  lod=max(0,asset.get_num_lods()-1);sections=[]
  for k in range(asset.get_num_sections(lod)):
   v,indices,*_=u.ProceduralMeshLibrary.get_section_from_static_mesh(asset,lod,k)
   sections.append((v,indices))
  cache[key]=sections
 count=0
 for v,indices in cache[key]:
  pts=[]
  for vertex in v:
   q=t.transform_location(vertex);pts.append((q.x,q.y,q.z))
  for idx in indices:verts.extend(pts[idx])
  count+=len(indices)//3
 groups.append((n,count))
with gzip.open(work/'blockers.f32.gz','wb') as f:f.write(verts.tobytes())
(work/'blockers.json').write_text(json.dumps(groups,indent=1),'utf8')
u.log('WATER_BLOCKERS '+str(len(groups))+' '+str(len(verts)//9))