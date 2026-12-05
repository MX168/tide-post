"""Measure animated geometry against its reference pose before cooking kinematic colliders."""
from pathlib import Path
import bpy
import json,sys,numpy as np
root=Path(sys.argv[sys.argv.index('--')+1])
rows={}
def coords(obj):
    a=np.empty(len(obj.data.vertices)*3,dtype=np.float32)
    obj.data.vertices.foreach_get('co',a)
    world=np.asarray(obj.matrix_world)
    return a.reshape(-1,3)@world[:3,:3].T+world[:3,3]
files=sorted((root/'Art/Life').glob('*/*.blend'))
files=[f for f in files if f.stem not in ('ScarletFan','CarnationCoral','TableCoral') and f.parent.name==f.stem]
files = [(root/'Art/OuterSea'/f.parent.name/f.name) if f.stem in ('EchoBell','MoonJelly') else f for f in files]
for f in files+[root/'Art/Fish/SK_MS03.fbx']:
    name=f.stem.removeprefix('SK_')
    if f.suffix=='.blend':
        bpy.ops.wm.open_mainfile(filepath=str(f))
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=str(f),use_anim=True)
    rigs=[v for v in bpy.context.scene.objects if v.type=='ARMATURE']
    if not rigs: continue
    rig=rigs[0]
    meshes=[v for v in bpy.context.scene.objects if v.type=='MESH' and v.find_armature()==rig]
    if not meshes: continue
    rest=np.concatenate([coords(o) for o in meshes])
    lo,hi=rest.min(0),rest.max(0);mid=(lo+hi)*.5;extent=np.maximum((hi-lo)*.5,1e-5)
    largest=extent.copy();clips=[]
    actions=[a for a in bpy.data.actions if a.name.startswith('AN_'+name)] if name!='MS03' else [rig.animation_data.action] if rig.animation_data else []
    if not actions and rig.animation_data and rig.animation_data.action:actions=[rig.animation_data.action]
    for action in filter(None,actions):
        rig.animation_data_create().action=action;beg,end=action.frame_range
        steps=max(2,int(end-beg)+1)
        for time in np.linspace(beg,end,steps):
            bpy.context.scene.frame_set(int(time),subframe=float(time%1));graph=bpy.context.evaluated_depsgraph_get()
            for ob in meshes:
                a=coords(ob.evaluated_get(graph))
                largest=np.maximum(largest,np.maximum(mid-a.min(0),a.max(0)-mid))
        clips.append({'clip':action.name,'frames':steps})
    rows[name]={'coverage':np.round(largest/extent,4).tolist(),'clips':clips}
(root/'Art/OuterSea/AnimalEnvelopes.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),'utf8')

# Replace only our own section so unrelated game configuration survives a rebuild.
import re
cfg=root/'Config/DefaultGame.ini'
text=cfg.read_text('utf8')
section='[TidePost.AnimalEnvelopes]'+chr(10)
for name,row in sorted(rows.items()):
    assert row['clips'],name
    section+=name+'=(X=%.5f,Y=%.5f,Z=%.5f)'%tuple(row['coverage'])+chr(10)
pattern=r'(?ms)^\[TidePost\.AnimalEnvelopes\][^\[]*'
text,count=re.subn(pattern,lambda m:section+chr(10),text,count=1)
cfg.write_text(text if count else text.rstrip()+chr(10)*2+section,'utf8')
