"""Create the in-water wayfinding material, tactile markings, and controlled wet ledger surface."""
import unreal as u, csv,io,json,runpy
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
dst='/Game/TidePost/Wayfinding';L.make_directory(dst)
def mat(name,directory=dst):
    m=L.load_asset(directory+'/'+name) if L.does_asset_exist(directory+'/'+name) else tools.create_asset(name,directory,u.Material,u.MaterialFactoryNew())
    assert m;E.delete_all_material_expressions(m);return m
def node(m,cls,x,y,**kw):
    n=E.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
    for k,v in kw.items():n.set_editor_property(k,v)
    return n
def custom(m,src,inputs,scalar=False):
    n=node(m,'Custom',10,160,code=src,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins=[]
    for k in inputs:
        pin=u.CustomInput();pin.set_editor_property('input_name',k);pins.append(pin)
    n.set_editor_property('inputs',pins)
    for k,(nd,pin) in inputs.items():assert E.connect_material_expressions(nd,pin,n,k)
    return n
def prop(m,n,p,pin=''):assert E.connect_material_property(n,pin,getattr(u.MaterialProperty,'MP_'+p))
def save(m):assert L.save_loaded_asset(m,False)
m=mat('M_WakeLight');m.set_editor_property('used_with_instanced_static_meshes',True);m.set_editor_property('two_sided',True);m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
uv=node(m,'TextureCoordinate',-540,0)
color=node(m,'VectorParameter',-540,150,parameter_name='Glow',default_value=u.LinearColor(.19,1.25,1.7,1))
# Soft halo around two lobes and a fine core. Depth testing stays enabled against the ship.
s=custom(m,'float2 p=(U-.5)*2.;float r=dot(p,p);float a=exp(-r*9.);float core=exp(-r*58.);float2 q=p-float2(.21,.20);float l=exp(-dot(q,q)*110.);return C.rgb*(.25*a+1.7*core+.58*l);',{'U':(uv,''),'C':(color,'')})
prop(m,s,'EMISSIVE_COLOR');prop(m,node(m,'Constant',0,400,r=1),'OPACITY');save(m)
for name in ('Compass','Bottle','Letter'):
    path=root/'Art/Inscriptions'/('T_Inscribed'+name+'.png');t=u.AssetImportTask();t.filename=str(path);t.destination_path=dst;t.automated=True;t.replace_existing=True;t.save=True;tools.import_asset_tasks([t])
    tex=L.load_asset(dst+'/'+path.stem);assert tex
    m=mat('M_Inscribed'+name);m.set_editor_property('two_sided',True)
    if name=='Compass':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        coords=node(m,'TextureCoordinate',-550,400)
        prop(m,custom(m,'return .486-length(U-.5);',{'U':(coords,'')},True),'OPACITY_MASK')
        m.set_editor_property('opacity_mask_clip_value',.01)
    sample=node(m,'TextureSample',-410,50,texture=tex);prop(m,sample,'BASE_COLOR','RGB')
    prop(m,node(m,'Constant',-100,220,r=.63 if name=='Compass' else .95),'ROUGHNESS')
    prop(m,node(m,'Constant',-100,340,r=.49 if name=='Compass' else .0),'METALLIC')
    fill=node(m,'Multiply',-80,-170,const_b=.18);E.connect_material_expressions(sample,'RGB',fill,'A');prop(m,fill,'EMISSIVE_COLOR');save(m)
folder='/Game/TidePost/Tripo/WatchLedger'
# Preserve the scanned book's original colour, normals and ORM on the cover and binding.
m=mat('M_LedgerRead');bc=node(m,'TextureSample',-700,0,texture=L.load_asset(folder+'/T_WatchLedger_BC'))
orm=node(m,'TextureSample',-700,210,texture=L.load_asset(folder+'/T_WatchLedger_ORM'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
n=node(m,'TextureSample',-700,460,texture=L.load_asset(folder+'/T_WatchLedger_N'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
up=node(m,'VertexNormalWS',-700,630);light=node(m,'ScalarParameter',-700,780,parameter_name='PaperLight',default_value=.3)
mask=custom(m,'return smoothstep(.10,.60,V.z);',{'V':(up,'')},True)
a={'C':(bc,'RGB'),'P':(mask,''),'L':(light,'')}
prop(m,custom(m,'return C*(1.-P);',{'C':a['C'],'P':a['P']}),'BASE_COLOR')
prop(m,custom(m,'return P*(.008+saturate(C)*lerp(float3(.15,.19,.20),float3(.42,.37,.28),L));',a),'EMISSIVE_COLOR')
for channel,p,body in [('G','ROUGHNESS','lerp(O,.98,P)'),('B','METALLIC','O*(1.-P)')]:
    prop(m,custom(m,'return '+body+';',{'P':(mask,''),'O':(orm,channel)},True),p)
prop(m,custom(m,'return .36*(1.-P);',{'P':(mask,'')},True),'SPECULAR');prop(m,n,'NORMAL','RGB');prop(m,orm,'AMBIENT_OCCLUSION','R');save(m)
runpy.run_path(str(root/'Tools/import_records.py'))
st=L.load_asset('/Game/TidePost/Data/ST_Captions');assert st
keys=u.StringTableLibrary.get_keys_from_string_table(st.get_path_name())
lines={str(k):u.StringTableLibrary.get_table_entry_source_string(st.get_path_name(),k) for k in keys}
lines.update(json.loads((root/'Art/RouteCaptions.json').read_text(encoding='utf8')))
stream=io.StringIO();writer=csv.writer(stream);writer.writerow(['Key','SourceString']);writer.writerows(lines.items())
assert u.StringTableLibrary.import_table_from_csv_string(st.get_path_name(),stream.getvalue());assert L.save_loaded_asset(st,False)
u.log('TIDE_ROUTE_ART_READY '+str(len(lines)))
