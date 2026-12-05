"""Run in the UE editor on the TidePost project. Import cinematic plates, sound, editable manuscript and spatial UI."""
from pathlib import Path
import csv,io,json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary; tools=u.AssetToolsHelpers.get_asset_tools()
def ingest(path,folder):
    task=u.AssetImportTask();task.filename=str(path);task.destination_path=folder;task.automated=True;task.replace_existing=True;task.save=True
    tools.import_asset_tasks([task]);assert task.imported_object_paths,path
    return L.load_asset(task.imported_object_paths[0])
for path in []:
    tex=ingest(path,'/Game/TidePost/Cinema');tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI);tex.set_editor_property('never_stream',True);L.save_loaded_asset(tex,False)
for name in ('Receive','Warning','Farewell','Panel','Film0','Film1','Film2'):
    snd=ingest(root/'Art'/('S_TP_'+name+'.wav'),'/Game/TidePost/Audio');assert snd.duration>0
rows=json.loads((root/'Art/Stories.json').read_text(encoding='utf-8-sig'))
dir='/Game/TidePost/Data'
def asset(folder,name,cls,fac):
    return L.load_asset(folder+'/'+name) if L.does_asset_exist(folder+'/'+name) else tools.create_asset(name,folder,cls,fac)
def table(name,structure,records):
    fac=u.DataTableFactory();fac.struct=structure
    dt=asset(dir,'DT_'+name,u.DataTable,fac)
    assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(dt,json.dumps(records,ensure_ascii=False),structure)
    assert L.save_loaded_asset(dt,False)
    assert len(u.DataTableFunctionLibrary.get_data_table_row_names(dt))==len(records)
lines={'Rules':'柔光看字   ·   强光会褪墨\n绿环长按   ·   等纸页落下\n红环松手   ·   留住字迹','Receive':'对准测试页，长按左键或右扳机。听到软木轻响，就接住了。','Regret':'轻按握把或鼠标右键，红环一亮就松开。','Safe':'及时松开了。纸页安然无恙。','Light':'光越强，纸上的字褪得越快。轻点 L 试灯，测试页会恢复。','Accepted':'接住了。可以松手，再试一次。','Feed':'把灯对准观测台前的齿轮浮游，长按三秒。','Print':'MS-03 吃下浮游。纸在腹舱里一行行展开。','Stamp':'信写好了。靠近信件，对准它按 E 或右 A 盖章。','Air':'气泡将尽。松开方向休息，或游到微光浮游群补给。'}
lines.update(json.loads((root/'Art/RouteCaptions.json').read_text(encoding='utf8')))
table('Dialogue',u.TideDialogue.static_struct(),[{'Name':k,'CaptionKey':k} for k in lines])
table('Nights',u.TideNight.static_struct(),[{'Name':str(i+1),'Title':n,'FirstRecord':b,'RecordCount':c,'ObservationSeconds':210,'PrintSeconds':210,'Storm':i==3} for i,(n,b,c) in enumerate(zip(['上岸','红笔','钟声','暴潮','信送达'],[0,3,7,11,0],[3,4,4,5,0]))])
table('Words',u.TideWord.static_struct(),[{'Name':r['Name'],'Word':r['Word']} for r in rows])
st=asset(dir,'ST_Captions',u.StringTable,u.StringTableFactory())
ss=io.StringIO();wr=csv.writer(ss);wr.writerow(['Key','SourceString']);wr.writerows(lines.items())
assert u.StringTableLibrary.import_table_from_csv_string(st.get_path_name(),ss.getvalue());assert L.save_loaded_asset(st,False)
for name in ['W_ObserverPanel','W_CheckCard','W_NightGoal','BP_SpatialWindowManager']:
    manager=name.startswith('BP')
    fac=u.BlueprintFactory() if manager else u.WidgetBlueprintFactory()
    fac.set_editor_property('parent_class',u.SpatialWindowManager if manager else u.TidePanel)
    bp=asset('/Game/TidePost/UI',name,u.Blueprint if manager else u.WidgetBlueprint,fac)
    assert bp and L.save_loaded_asset(bp,False),name
u.log('BETA_EDITION_READY')
