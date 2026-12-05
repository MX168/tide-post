"""Shape a dark far wall, cold fringe light and the red/violet foreground at the sounding cove."""
import unreal as u
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;A=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/TidePost/OffshoreAbbey';level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
name='M_AbyssTrace';m=L.load_asset(folder+'/'+name) if L.does_asset_exist(folder+'/'+name) else A.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
E.delete_all_material_expressions(m);m.set_editor_property('used_with_skeletal_mesh',True)
bc=E.create_material_expression(m,u.MaterialExpressionConstant3Vector,-277,0);bc.constant=u.LinearColor(.014,.032,.042,1);E.connect_material_property(bc,'',u.MaterialProperty.MP_BASE_COLOR)
rough=E.create_material_expression(m,u.MaterialExpressionConstant,-270,200);rough.r=.71;E.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
assert L.save_loaded_asset(m,False)
src='/Game/TidePost/Tripo/TableCoral/M_TP_TableCoral';dst=folder+'/M_VioletPlateCoral'
coral=L.load_asset(dst) if L.does_asset_exist(dst) else L.duplicate_asset(src,dst)
node=E.get_material_property_input_node(coral,u.MaterialProperty.MP_BASE_COLOR)
if node.get_editor_property('desc')!='Violet colony pigment':
 col=E.create_material_expression(coral,u.MaterialExpressionConstant3Vector,-300,-300);col.constant=u.LinearColor(.71,.56,1.43,1)
 mul=E.create_material_expression(coral,u.MaterialExpressionMultiply,110,10);mul.set_editor_property('desc','Violet colony pigment')
 E.connect_material_expressions(node,E.get_material_property_input_node_output_name(coral,u.MaterialProperty.MP_BASE_COLOR),mul,'A');E.connect_material_expressions(col,'',mul,'B');E.connect_material_property(mul,'',u.MaterialProperty.MP_BASE_COLOR)
 assert L.save_loaded_asset(coral,False)
existing={a.get_actor_label():a for a in actors.get_all_level_actors()}
for label in ('Coral beside the old sounding line 2','Coral beside the old sounding line 4'):
 if label in existing:existing[label].static_mesh_component.set_material(0,coral)
for label,loc,rot,flux,cutoff in [('Den reflected daylight',(910,1210,470),(-73,24),4200,805),('Cold rim of the sounding hollow',(1500,1400,640),(-56,50),8500,1350)]:
 obj=existing.get(label) or actors.spawn_actor_from_class(u.SpotLight,u.Vector(*loc),u.Rotator())
 obj.set_actor_label(label);obj.set_folder_path('Tide Post/Outer Sound');obj.tags=['TideOffshoreAbbey'];obj.set_actor_rotation(u.Rotator(pitch=rot[0],yaw=rot[1]),True)
 c=obj.spot_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_intensity(flux);c.set_attenuation_radius(cutoff);c.set_inner_cone_angle(19);c.set_outer_cone_angle(40);c.set_cast_shadows(False);c.set_light_color(u.LinearColor(.54,.79,.9,1))
assert level.save_current_level()
u.log('SOUNDING_COVE_READY')