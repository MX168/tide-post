"""Calibrate existing albedo and specular response; all moving species share scene lights."""
import unreal as u
from pathlib import Path
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
base='/Game/TidePost/'
entries=[]
for name in ('ProofCrab','EchoBell','ClockSnail','PaperRay','Cuttlefish','SeaTurtle'):
    organic=name in ('EchoBell','Cuttlefish','SeaTurtle')
    entries.append((base+'Tripo/'+name+'/M_TP_'+name,organic))
for name in ('M_ReefFish','M_ReefStarfish'):entries.append((base+'Life/'+name,True))
for n in ('Body','Mouth','Gear'):entries.append((base+'Fish/M_MS03_'+n,False))
def prop(m,ptype):return E.get_material_property_input_node(m,ptype)
for path,organic in entries:
    m=L.load_asset(path);assert m,path
    P=u.MaterialProperty
    old=prop(m,P.MP_BASE_COLOR)
    if old and old.get_editor_property('desc')=='Tide water response':continue
    assert old,path
    def make(kind,x,y,**kw):
        n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in kw.items():n.set_editor_property(k,v)
        return n
    colour=(.28,.47,.62) if organic else (.61,.77,.91)
    filt=make('VectorParameter',-280,-290,parameter_name='SubmergedResponse',default_value=u.LinearColor(*colour,1))
    mul=make('Multiply',-35,-100,desc='Tide water response')
    out=E.get_material_property_input_node_output_name(m,P.MP_BASE_COLOR)
    assert E.connect_material_expressions(old,out,mul,'A')
    assert E.connect_material_expressions(filt,'',mul,'B')
    assert E.connect_material_property(mul,'',P.MP_BASE_COLOR)
    if organic:
        rough=prop(m,P.MP_ROUGHNESS)
        pin=E.get_material_property_input_node_output_name(m,P.MP_ROUGHNESS)
        if rough:
            mx=make('Max',-25,430,const_b=.55)
            assert E.connect_material_expressions(rough,pin,mx,'A')
            assert E.connect_material_property(mx,'',P.MP_ROUGHNESS)
        spec=make('Constant',-30,640,r=.16)
        assert E.connect_material_property(spec,'',P.MP_SPECULAR)
        if path.endswith(('SeaTurtle','Cuttlefish','M_ReefFish','M_ReefStarfish')):
            assert E.connect_material_property(make('Constant',-30,770,r=0),'',P.MP_METALLIC)
    assert L.save_loaded_asset(m,False)
u.log('FAUNA_OPTICS_READY')
