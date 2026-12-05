import json,unreal as u
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
files=L.list_assets('/Game/TidePost/Tripo',recursive=True,include_folder=False)
materials={};meshes={}
for path in files:
    asset=L.load_asset(path)
    if isinstance(asset,u.StaticMesh):
        slots=[asset.get_material(i) for i in range(len(asset.static_materials))]; assert all(slots),path
        meshes[asset.get_name()]={'lods':asset.get_num_lods(),'materials':[x.get_name() for x in slots]}
    if isinstance(asset,u.Material):
        materials[asset.get_name()]={key:bool(E.get_material_property_input_node(asset,prop)) for key,prop in [('base_color',u.MaterialProperty.MP_BASE_COLOR),('roughness',u.MaterialProperty.MP_ROUGHNESS),('normal',u.MaterialProperty.MP_NORMAL)]}
near=['WatchLedger','DispatchBag','PocketCompass','WritingDesk']
for name in near:assert meshes['SM_TP_'+name]['lods']==3 and all(materials['M_TP_'+name].values()),name
data={}
for name in ['DT_Dialogue','DT_Nights','DT_Words','DT_Records']:
    table=L.load_asset(('/Game/TidePost/' if name=='DT_Records' else '/Game/TidePost/Data/')+name)
    data[name]=len(u.DataTableFunctionLibrary.get_data_table_row_names(table))
st=L.load_asset('/Game/TidePost/Data/ST_Captions');keys=list(map(str,u.StringTableLibrary.get_keys_from_string_table(st.get_path_name())))
assert 'Rules' in keys and len(keys)>=10
ui={n:L.does_asset_exist('/Game/TidePost/UI/'+n) for n in ['W_CheckCard','W_NightGoal','W_ObserverPanel','BP_SpatialWindowManager']};assert all(ui.values())
report={'tripo_editor_assets':len(files),'materials':materials,'meshes':meshes,'tables':data,'caption_keys':keys,'ui':ui}
(r/'Docs/Beta02_Assets.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf-8');u.log('BETA_VISUAL_AUDIT_OK')
