"""Water-filtered diffuse reflectance and a broad wet highlight for the reef PBR surfaces."""
import json,unreal as u
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;P=u.MaterialProperty
for n in globals().get('only_species',json.loads((r/'Art/ReefGarden/provenance.json').read_text('utf8'))):
    m=L.load_asset('/Game/TidePost/Tripo/'+n+'/M_TP_'+n)
    bc=E.get_material_property_input_node(m,P.MP_BASE_COLOR)
    if bc.get_editor_property('desc')=='Submerged biological pigment':continue
    rooted=n in ('ScarletFan','CarnationCoral','TableCoral')
    pigment=(.50,.55,.62) if rooted else (.38,.49,.57) if n=='BlueNudibranch' else (.34,.48,.54)
    def node(kind,x,y,**props):
        a=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in props.items():a.set_editor_property(k,v)
        return a
    raw=E.get_material_property_input_node_output_name(m,P.MP_BASE_COLOR)
    colour=node('Multiply',-130,-20,desc='Submerged biological pigment')
    tint=node('Constant3Vector',-525,-330,constant=u.LinearColor(*pigment,1))
    assert E.connect_material_expressions(bc,raw,colour,'A') and E.connect_material_expressions(tint,'',colour,'B')
    assert E.connect_material_property(colour,'',P.MP_BASE_COLOR)
    summed=E.get_material_property_input_node(m,P.MP_EMISSIVE_COLOR)
    if summed:
        for inp in E.get_inputs_for_material_expression(m,summed):
            if isinstance(inp,u.MaterialExpressionCustom) and inp.get_editor_property('description')=='Refraction and participating water':
                assert E.connect_material_expressions(colour,'',inp,'Pigment')
    orm=E.get_material_property_input_node(m,P.MP_ROUGHNESS)
    rough=node('LinearInterpolate',-110,295,const_a=.35 if rooted else .27,const_b=.88 if rooted else .85)
    assert E.connect_material_expressions(orm,'G',rough,'Alpha') and E.connect_material_property(rough,'',P.MP_ROUGHNESS)
    metal=node('Multiply',-90,450,const_b=.08 if n!='SilverGlassfish' else .22)
    assert E.connect_material_expressions(orm,'B',metal,'A') and E.connect_material_property(metal,'',P.MP_METALLIC)
    spec=node('Constant',-90,590,r=.20 if rooted else .25)
    assert E.connect_material_property(spec,'',P.MP_SPECULAR)
    assert L.save_loaded_asset(m,False)
u.log('REEF_SURFACES_FINISHED')
