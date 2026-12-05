from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));a=r/'Art/OffshoreAbbey/Dice';folder='/Game/TidePost/OffshoreAbbey'
L=u.EditorAssetLibrary;A=u.AssetToolsHelpers.get_asset_tools();E=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
for p in [a/'SM_PercentileDie.fbx',a/'T_DieTens.png',a/'T_DieUnits.png']:
 t=u.AssetImportTask();t.filename=str(p);t.destination_path=folder;t.automated=True;t.save=True;t.replace_existing=True
 if p.suffix=='.fbx':
  o=u.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.import_mesh=True;o.import_textures=False;o.import_materials=False;o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;t.options=o;t.factory=u.FbxFactory()
 A.import_asset_tasks([t]);assert L.does_asset_exist(folder+'/'+p.stem)
for end in ('Tens','Units'):
 n='M_Die'+end;path=folder+'/'+n;m=L.load_asset(path) if L.does_asset_exist(path) else A.create_asset(n,folder,u.Material,u.MaterialFactoryNew())
 E.delete_all_material_expressions(m);m.set_editor_property('two_sided',True)
 tex=E.create_material_expression(m,u.MaterialExpressionTextureSample,-650,-35);tex.texture=L.load_asset(folder+'/T_Die'+end)
 assert E.connect_material_property(tex,'RGB',u.MaterialProperty.MP_BASE_COLOR)
 # A small self-lit contribution keeps engraved numerals visible in the pilot's low light.
 fill=E.create_material_expression(m,u.MaterialExpressionMultiply,-180,160);fill.set_editor_property('const_b',.21);E.connect_material_expressions(tex,'RGB',fill,'A');E.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 for value,slot in [(.47,'MP_ROUGHNESS'),(.21,'MP_METALLIC')]:
  c=E.create_material_expression(m,u.MaterialExpressionConstant,-380,300);c.r=value;E.connect_material_property(c,'',getattr(u.MaterialProperty,slot))
 assert L.save_loaded_asset(m,False)
u.log('TIDE_D100_READY')