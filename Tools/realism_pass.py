from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
for p in (r/'Art/FieldNotes').glob('*.png'):
 dest='/Game/TidePost/Impressions' if 'Memory' in p.stem else '/Game/TidePost/UI'
 t=u.AssetImportTask();t.filename=str(p);t.destination_path=dest;t.automated=True;t.replace_existing=True;t.save=True;tools.import_asset_tasks([t]);assert t.imported_object_paths,p
for name in ['ProofCrab','EchoBell','ClockSnail','PaperRay','Cuttlefish','SeaTurtle','Stamp','DispatchBag','PocketCompass','WatchLedger','WritingDesk']:
 path='/Game/TidePost/Tripo/'+name+'/M_TP_'+name;m=L.load_asset(path);assert m,path;pr=u.MaterialProperty.MP_ROUGHNESS
 old=E.get_material_property_input_node(m,pr)
 if old and old.get_editor_property('desc')!='Wet surface finish':
  ch=E.get_material_property_input_node_output_name(m,pr)
  n=E.create_material_expression(m,u.MaterialExpressionClamp,80,400);n.set_editor_property('min_default',.42 if name=='PaperRay' else .25 if name=='ClockSnail' else .33);n.set_editor_property('max_default',.89);n.set_editor_property('desc','Wet surface finish')
  assert E.connect_material_expressions(old,ch,n,'Input') and E.connect_material_property(n,'',pr)
  if name=='EchoBell':
   m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SUBSURFACE);sub=E.create_material_expression(m,u.MaterialExpressionConstant3Vector,80,600);sub.constant=u.LinearColor(.16,.32,.36,1);E.connect_material_property(sub,'',u.MaterialProperty.MP_SUBSURFACE_COLOR)
  assert L.save_loaded_asset(m,False)
for name in ['impression_materials.py','import_records.py','build_beta_assets.py']:
 exec(compile((r/'Tools'/name).read_text(encoding='utf-8-sig'),name,'exec'),{'__name__':'__main__'})
u.log('TIDE_FIELD_ART_READY')