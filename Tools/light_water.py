# Executed from finish_harbour.py in the project editor.
probe='/Game/TidePost/Surfaces/T_SubmergedLight'
if not lib.does_asset_exist(probe):
    task=u.AssetImportTask();task.filename=str(root/'Art/T_SubmergedLight.hdr');task.destination_path=base+'/Surfaces';task.automated=True;task.save=True;tools.import_asset_tasks([task])
cube=lib.load_asset(probe);assert isinstance(cube,u.TextureCube),str(cube)
dst=base+'/Surfaces';name='M_SubmergedHorizon'
sky=lib.load_asset(dst+'/'+name) if lib.does_asset_exist(dst+'/'+name) else tools.create_asset(name,dst,u.Material,u.MaterialFactoryNew())
M.delete_all_material_expressions(sky);sky.set_editor_property('two_sided',True);sky.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
cam=M.create_material_expression(sky,u.MaterialExpressionCameraVectorWS,-800,0)
neg=M.create_material_expression(sky,u.MaterialExpressionMultiply,-580,0);neg.set_editor_property('const_b',-1);M.connect_material_expressions(cam,'',neg,'A')
tex=M.create_material_expression(sky,u.MaterialExpressionTextureSample,-350,0);tex.set_editor_property('texture',cube);tex.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
M.connect_material_expressions(neg,'',tex,'Coordinates')
wash=M.create_material_expression(sky,u.MaterialExpressionVectorParameter,-360,210);wash.set_editor_property('parameter_name','Wash');wash.set_editor_property('default_value',u.LinearColor(1,1,1,1))
mult=M.create_material_expression(sky,u.MaterialExpressionMultiply,-100,0);M.connect_material_expressions(tex,'RGB',mult,'A');M.connect_material_expressions(wash,'',mult,'B');M.connect_material_property(mult,'',u.MaterialProperty.MP_EMISSIVE_COLOR);lib.save_loaded_asset(sky)
dome=spawn(u.StaticMeshActor,(0,0,0),u.Rotator(),'Water column')
dc=dome.static_mesh_component;dc.set_static_mesh(lib.load_asset('/Engine/BasicShapes/Sphere'));dc.set_material(0,sky);dc.set_cast_shadow(False);dc.set_collision_enabled(u.CollisionEnabled.NO_COLLISION);dome.set_actor_scale3d(u.Vector(176,176,176));dome.tags=['WreckSource','TideSet']
amb=spawn(u.SkyLight,(0,0,650),u.Rotator(),'Submerged ambient reflections')
ac=amb.light_component;ac.set_mobility(u.ComponentMobility.MOVABLE);ac.set_editor_property('source_type',u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);ac.set_editor_property('cubemap',cube);ac.set_intensity(1.8);ac.set_cast_shadows(False)


