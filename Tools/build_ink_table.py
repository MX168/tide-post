"""Import the editable wet-ink tuning row and verify story, token and guidance coverage."""
from pathlib import Path
import unreal as u,json
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;T=u.DataTableFunctionLibrary;folder='/Game/TidePost/Data';name='DT_Ink'
struct=u.TideInk.static_struct();f=u.DataTableFactory();f.struct=struct
table=L.load_asset(folder+'/'+name) if L.does_asset_exist(folder+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.DataTable,f)
assert T.fill_data_table_from_json_string(table,(root/'Art/InkSettings.json').read_text(encoding='utf8'),struct)
assert L.save_loaded_asset(table,False)
manuscript=L.load_asset('/Game/TidePost/DT_Records')
words=L.load_asset(folder+'/DT_Words');captions=L.load_asset(folder+'/ST_Captions')
ids=lambda t:sorted(str(k) for k in T.get_data_table_row_names(t))
keys=set(str(k) for k in u.StringTableLibrary.get_keys_from_string_table(captions.get_path_name()))
assert ids(words)==ids(manuscript) and len(ids(words))==16 and ids(table)==['Saltwater']
assert set(json.loads((root/'Art/RouteCaptions.json').read_text(encoding='utf8')))<=keys
u.log('TIDE_INK_TABLE_READY '+str({'records':len(ids(words)),'strings':len(keys),'ink':ids(table)}))
