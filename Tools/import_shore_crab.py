"""Import the centimetre FBX and a lit, vertex-pigmented shell into UE."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
lib=u.EditorAssetLibrary;edit=u.MaterialEditingLibrary;at=u.AssetToolsHelpers.get_asset_tools()
dest='/Game/TidePost/Life/ShoreCrab';lib.make_directory(dest)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
disk=root/'Content/TidePost/Life/ShoreCrab'
fbx=root/'Art/Life/ShoreCrab/SK_ShoreCrab.fbx'
full=all((disk/(name+'.uasset')).exists() for name in ('SK_ShoreCrab','SK_ShoreCrab_Skeleton','AN_ShoreCrab'))
if not full or fbx.stat().st_mtime>(disk/'SK_ShoreCrab.uasset').stat().st_mtime:
    opts=u.FbxImportUI();opts.automated_import_should_detect_type=False;opts.import_as_skeletal=True
    opts.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
    opts.import_mesh=True;opts.import_animations=True;opts.import_materials=False;opts.import_textures=False;opts.create_physics_asset=False
    if full:
        opts.skeleton=lib.load_asset(dest+'/SK_ShoreCrab_Skeleton')
        opts.import_animations=False
    opts.skeletal_mesh_import_data.vertex_color_import_option=u.VertexColorImportOption.REPLACE
    task=u.AssetImportTask();task.filename=str(root/'Art/Life/ShoreCrab/SK_ShoreCrab.fbx');task.destination_path=dest
    task.replace_existing=True;task.automated=True;task.save=True;task.options=opts;task.factory=u.FbxFactory();at.import_asset_tasks([task])
    for suffix in (() if full else ('_Skeleton','_Anim')):
        generated=lib.load_asset(dest+'/SK_ShoreCrab'+suffix)
        assert generated and lib.save_loaded_asset(generated,False),suffix
mesh=lib.load_asset(dest+'/SK_ShoreCrab');assert mesh
path=dest+'/M_ShoreCrab'
mat=lib.load_asset(path) if lib.does_asset_exist(path) else at.create_asset('M_ShoreCrab',dest,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat);mat.set_editor_property('used_with_skeletal_mesh',True)
rg=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-640,0)
blue=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-640,170);blue.coordinate_index=1
pos=edit.create_material_expression(mat,u.MaterialExpressionLocalPosition,-650,320)
sh=edit.create_material_expression(mat,u.MaterialExpressionCustom,-220,0)
sh.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
sh.set_editor_property('code','''float3 pigment=float3(RG.x,RG.y,B.x);float m=.5+.5*sin(P.x*5.7+.8*sin(P.y*8.))*sin(P.y*4.6+.7*cos(P.z*9.));float spots=smoothstep(.62,.85,m);float crest=.5+.5*sin(P.y*11.+.9*cos(P.x*7.));return pigment*(.62+.28*crest+.25*m)+pigment*spots*float3(.36,.29,.18);''')
refs={'RG':rg,'B':blue,'P':pos};inputs=[]
for k in refs:
    pin=u.CustomInput();pin.set_editor_property('input_name',k);inputs.append(pin)
sh.set_editor_property('inputs',inputs)
for k,v in refs.items():assert edit.connect_material_expressions(v,'',sh,k)
assert edit.connect_material_property(sh,'',u.MaterialProperty.MP_BASE_COLOR)
for y,p,r in [(190,'ROUGHNESS',.58),(330,'SPECULAR',.24)]:
    n=edit.create_material_expression(mat,u.MaterialExpressionConstant,-290,y);n.r=r
    assert edit.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+p))
assert lib.save_loaded_asset(mat,False)
slots=list(mesh.materials)
for i,slot in enumerate(slots):
    slot=slot.copy();slot.material_interface=mat;slots[i]=slot
mesh.set_editor_property('materials',slots);assert lib.save_loaded_asset(mesh,False)
for p in lib.list_assets(dest):
    obj=lib.load_asset(p)
    if isinstance(obj,u.AnimSequence) and obj.get_name()!='AN_ShoreCrab':assert lib.rename_asset(p,dest+'/AN_ShoreCrab')
anim=lib.load_asset(dest+'/AN_ShoreCrab')
assert anim and lib.save_loaded_asset(anim,False)
assert (disk/'AN_ShoreCrab.uasset').exists()
u.log('SHORE_CRAB_IMPORTED')

