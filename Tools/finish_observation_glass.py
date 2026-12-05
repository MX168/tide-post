"""Give the near-eye observation glass its own calibrated transfer and limit water grading to submerged views."""
from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
m=L.load_asset('/Game/TidePost/OffshoreAbbey/M_ObservationGlass');E.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True);m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('disable_depth_test',True);m.set_editor_property('allow_translucent_custom_depth_writes',True)
m.set_editor_property('translucency_pass',u.MaterialTranslucencyPass.MTP_AFTER_DOF)
tex=E.create_material_expression(m,u.MaterialExpressionTextureSampleParameter2D,-650,0);tex.set_editor_property('parameter_name','SlateUI');tex.set_editor_property('texture',L.load_asset('/Engine/EngineResources/DefaultTexture'))
custom=E.create_material_expression(m,u.MaterialExpressionCustom,-230,0);custom.set_editor_property('description','Etched luminous ink');custom.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property('code','float ink=smoothstep(.10,.61,dot(C,float3(.22,.67,.11)));return lerp(float3(.010,.024,.032),float3(.95,1.09,1.03),ink);')
pin=u.CustomInput();pin.set_editor_property('input_name','C');custom.set_editor_property('inputs',[pin]);E.connect_material_expressions(tex,'RGB',custom,'C');E.connect_material_property(custom,'',u.MaterialProperty.MP_EMISSIVE_COLOR);E.connect_material_property(tex,'A',u.MaterialProperty.MP_OPACITY)
assert L.save_loaded_asset(m,False)
m=L.load_asset('/Game/TidePost/Optics/M_DeepWater');shader=E.get_material_property_input_node(m,u.MaterialProperty.MP_EMISSIVE_COLOR)
shader.set_editor_property('code',(r/'Art/Optics/DeepWater.hlsl').read_text('utf8'));pins=list(shader.get_editor_property('inputs'))
if not any(str(p.get_editor_property('input_name'))=='EyePosition' for p in pins):
 p=u.CustomInput();p.set_editor_property('input_name','EyePosition');pins.append(p);shader.set_editor_property('inputs',pins)
 camera=E.create_material_expression(m,u.MaterialExpressionCameraPositionWS,-680,990);assert E.connect_material_expressions(camera,'',shader,'EyePosition')
assert L.save_loaded_asset(m,False)
u.log('TIDE_GLASS_READABLE')