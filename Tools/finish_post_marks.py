"""Keep the pores and eye-spots painted by Tripo legible in blue ambient light."""
import unreal as u
L=u.EditorAssetLibrary
E=u.MaterialEditingLibrary
P=u.MaterialProperty
for name in ('BellLimpet','VeilSkate'):
    mat=L.load_asset('/Game/TidePost/Tripo/'+name+'/M_TP_'+name)
    old=E.get_material_property_input_node(mat,P.MP_EMISSIVE_COLOR)
    if old.get_editor_property('desc')=='Postal creature photophores':continue
    base=E.get_material_property_input_node(mat,P.MP_BASE_COLOR)
    tex=next(n for n in E.get_inputs_for_material_expression(mat,base) if isinstance(n,u.MaterialExpressionTextureSample))
    def node(kind,x,y,**props):
        n=E.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in props.items():n.set_editor_property(k,v)
        return n
    signal=node('ScalarParameter',-880,2840,parameter_name='Reply',default_value=.20)
    code=('float rim=smoothstep(.006,.060,C.r-C.b)*smoothstep(.018,.135,C.r);'
          'return C*float3(.18,.20,.21)+rim*float3(.43,.19,.044)*Reply;' if name=='BellLimpet' else
          'float spot=smoothstep(.12,.54,min(C.r,min(C.g,C.b)));'
          'return C*float3(.135,.185,.24)+spot*float3(.19,.40,.55)*(1.+.05*Reply);')
    pins=[]
    for key in ('C','Reply'):
        p=u.CustomInput();p.set_editor_property('input_name',key);pins.append(p)
    gain=node('Custom',-570,2710,description='Pigment and natural luminous markings',code=code,
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,inputs=pins)
    assert E.connect_material_expressions(tex,'RGB',gain,'C') and E.connect_material_expressions(signal,'',gain,'Reply')
    summed=node('Add',10,1960,desc='Postal creature photophores')
    assert E.connect_material_expressions(old,'',summed,'A') and E.connect_material_expressions(gain,'',summed,'B')
    assert E.connect_material_property(summed,'',P.MP_EMISSIVE_COLOR)
    assert L.save_loaded_asset(mat,False)
u.log('TIDE_POST_MARKINGS_READY')