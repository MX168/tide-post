"""Run against a scratch UE project containing the supplied UnderwaterShip directory under Content. Writes the lossless intermediate beside this project's other Art sources."""
import unreal as u, json, gzip
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Art'
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
level.load_level('/Game/UnderwaterShip/Levels/Sublevels/Ship')
items=[]
meshdata={}
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(u.StaticMeshComponent):
        m=c.static_mesh
        if not m: continue
        name=m.get_name()
        if not any(x in name for x in ['Hull','Floor_MainDeck','Mast0','BowSpirit','SteeringWheel','Rails_','Rudder','MastRope','BrokenFloor','Flag','MastNest','Wall_Officer','Floor_Officer','Bow0','Stairs0']): continue
        def vec(v): return [round(v.x,3),round(v.y,3),round(v.z,3)]
        trans=c.get_world_transform()
        items.append([name,vec(trans.translation),list(map(float,[trans.rotation.x,trans.rotation.y,trans.rotation.z,trans.rotation.w])),vec(trans.scale3d)])
        if name in meshdata: continue
        lod=m.get_num_lods()-1
        sections=[]
        for section in range(m.get_num_sections(lod)):
            v,ind,*rest=u.ProceduralMeshLibrary.get_section_from_static_mesh(m,lod,section)
            if v: sections.append([list(map(vec,v)),list(ind)])
        meshdata[name]=sections
(root/'ShipLayout.json.gz').write_bytes(gzip.compress(json.dumps([items,meshdata]).encode('utf8'),mtime=0))
u.log('TIDE_EXTRACT '+str((len(items),len(meshdata),sum(len(s[1])//3 for m in meshdata.values() for s in m))))

