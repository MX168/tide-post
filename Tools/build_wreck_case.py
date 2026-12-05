"""Author the investigation inside the existing two wreck sections, in their surveyed ship axes (cm)."""
from pathlib import Path
import gzip,json,math,random,runpy
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder='/Game/TidePost/WreckCase';lib=u.EditorAssetLibrary;edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools();lib.make_directory(folder)
if not lib.does_asset_exist(folder+'/M_FieldNotesGlass'):runpy.run_path(str(root/'Tools/build_wreck_card_material.py'))
level=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
for a in actors.get_all_level_actors():
    if 'WreckInvestigation' in list(map(str,a.tags)):actors.destroy_actor(a)
art=root/'Art/Wreck'
for p in art.glob('*.png'):
    dest=folder+'/'+p.stem
    if not lib.does_asset_exist(dest):
        t=u.AssetImportTask();t.filename=str(p);t.destination_path=folder;t.automated=True;t.save=True
        tools.import_asset_tasks([t])
    tex=lib.load_asset(dest);assert tex
    if 'Sketch' in p.stem:
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
        assert lib.save_loaded_asset(tex,False)

def material(name,colour,rough,metal=0,base=None,norm=None,page=False):
    dest=folder+'/M_'+name
    m=lib.load_asset(dest) if lib.does_asset_exist(dest) else tools.create_asset('M_'+name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    def node(kind,x,y,**kw):
        n=edit.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in kw.items():n.set_editor_property(k,v)
        return n
    def prop(n,p,out=''):assert edit.connect_material_property(n,out,getattr(u.MaterialProperty,'MP_'+p))
    col=node('Constant3Vector',-490,90,constant=u.LinearColor(*colour,1))
    if base:
        tex=node('TextureSample',-515,-50,texture=lib.load_asset(base),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        mul=node('Multiply',-190,10);assert edit.connect_material_expressions(tex,'RGB',mul,'A');assert edit.connect_material_expressions(col,'',mul,'B');col=mul
    prop(col,'BASE_COLOR');prop(node('Constant',-160,190,r=rough),'ROUGHNESS');prop(node('Constant',-160,330,r=metal),'METALLIC')
    if norm:
        tex=lib.load_asset(norm)
        if tex.compression_settings==u.TextureCompressionSettings.TC_NORMALMAP:
            prop(node('TextureSample',-240,480,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL','RGB')
    if page:
        tiny=node('Multiply',90,-160,const_b=.075);assert edit.connect_material_expressions(col,'',tiny,'A');prop(tiny,'EMISSIVE_COLOR')
    assert lib.save_loaded_asset(m,False);return m

woodtex='/Game/UnderwaterShip/Textures/Wood/T_Floor_'
wood=material('WaterloggedOak',(.53,.42,.30),.79,.03,woodtex+'B',woodtex+'N')
metaltex='/Game/UnderwaterShip/Textures/Metals/T_HeavyMetal_'
clothtex='/Game/UnderwaterShip/Textures/Cloth/T_Cloth_'
brass=material('SoundingBrass',(.48,.31,.11),.49,.62,metaltex+'B',metaltex+'N')
iron=material('PatinatedBand',(.205,.29,.24),.64,.52,metaltex+'B',metaltex+'N')
red=material('OxideCanvas',(.43,.22,.14),.86,.0,clothtex+'B',clothtex+'N');paper=material('PageEdges',(.41,.32,.20),.78)
pages={key:material('Paper'+key,(.43,.42,.35),.88,base=folder+'/T_Page_'+key,page=True) for key in ['Manifest','Ledger','Chart','Lock','Letter','Tank']}
class Mesh:
    def __init__(self):self.groups={}
    def face(self,mat,points,uv=None):
        v,t,tex=self.groups.setdefault(mat,([],[],[]));idx=len(v);v.extend(points)
        tex.extend(uv or [(0,0),(1,0),(1,1),(0,1)][:len(points)])
        for i in range(1,len(points)-1):t.append((idx,idx+i+1,idx+i))
    def box(self,mat,x,y,z,dx,dy,dz,bevel=0):
        a,b=dx/2,dy/2
        if bevel:
            e=min(bevel,a*.7,b*.7);ring=[(-a+e,-b),(a-e,-b),(a,-b+e),(a,b-e),(a-e,b),(-a+e,b),(-a,b-e),(-a,-b+e)]
        else:ring=[(-a,-b),(a,-b),(a,b),(-a,b)]
        lo=[(x+i,y+j,z-dz/2) for i,j in ring];hi=[(i,j,k+dz) for i,j,k in lo]
        def cap(points):self.face(mat,points,[(.5+(yy-y)/dy,.5-(xx-x)/dx) for xx,yy,zz in points])
        cap(lo[::-1]);cap(hi)
        for i in range(len(lo)):
            j=(i+1)%len(lo);self.face(mat,[lo[i],lo[j],hi[j],hi[i]])
    def disk(self,mat,x,y,z,r,thick,axis='z',sides=30):
        rings=[]
        for yy,rad in [(0,r*.94),(thick*.26,r),(thick*.79,r),(thick,r*.93)]:
            pts=[]
            for i in range(sides):
                a=math.tau*i/sides;b,c=rad*math.cos(a),rad*math.sin(a)
                pts.append((x+b,y+c,z+yy) if axis=='z' else (x+yy,y+b,z+c))
            rings.append(pts)
        for a,b in zip(rings,rings[1:]):
            for i in range(sides):
                j=(i+1)%sides;self.face(mat,[a[i],a[j],b[j],b[i]])
        for pts in [rings[0][::-1],rings[-1]]:
            self.face(mat,pts,[(.5+(p[0 if axis=='z' else 1]- (x if axis=='z' else y))/(2*r),.5-(p[1 if axis=='z' else 2]-(y if axis=='z' else z))/(2*r)) for p in pts])
    def save(self,name,coll=True):
        dm=u.DynamicMesh()
        for k,buf in enumerate(self.groups.values()):
            v,tr,uv=buf
            b=u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*p) for p in v],triangles=[u.IntVector(*p) for p in tr],uv0=[u.Vector2D(*p) for p in uv])
            u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,b,k,False)
        dest=folder+'/SM_'+name
        if lib.does_asset_exist(dest):
            sm=lib.load_asset(dest);u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,sm,u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
        else:
            opts=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True,enable_collision=coll,collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,dest,opts)
        mats=[u.StaticMaterial(material_interface=m,material_slot_name=m.get_name()) for m in self.groups]
        sm.set_editor_property('static_materials',mats)
        if coll:sm.get_editor_property('body_setup').set_editor_property('double_sided_geometry',True)
        assert lib.save_loaded_asset(sm,False);return sm
def place(name,mesh,p,yaw=-76,tag=None,solid=True,pitch=0):
    a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*p),u.Rotator(yaw=yaw,pitch=pitch))
    a.set_actor_label('NQ '+name);a.set_folder_path('Tide Post/Nanqi cabins')
    a.tags=['WreckInvestigation']+([tag] if tag else [])
    c=a.static_mesh_component;c.set_static_mesh(mesh)
    if solid:c.set_collision_profile_name('TideWreckSolid')
    else:c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return a
co,si=math.cos(math.radians(-76)),math.sin(math.radians(-76))
def world(x,y,z):return (1550+x*co-y*si,-920+x*si+y*co,z)
def inside(label,m,p,**kw):return place(label,m,world(*p),**kw)
# Identical triangles to the original low-LOD ship. The added collision hull shares its measured transform.
items,geometry=json.loads(gzip.decompress((root/'Art/ShipLayout.json.gz').read_bytes()))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
hull=Mesh();v,tri,uv=hull.groups.setdefault(wood,([],[],[]));sf=1980/4997.95564
for name,tr,q,s in items:
    if not any(k in name for k in ('Hull','Floor','Wall','Stairs','SteeringWheel','SM_Mast01','SM_Mast04','SM_Rudder')):continue
    for verts,indices in geometry[name]:
        start=len(v)
        for point in verts:
            p=[a*b for a,b in zip(point,s)];n=cross(q,p);m=cross(q,n)
            x,y,z=[p[j]+2*(q[3]*n[j]+m[j])+tr[j] for j in range(3)]
            v.append(((x+615.8297)*sf,(y-63.4714)*sf,(z-194.14453)*sf-165));uv.append((0,0))
        for i in range(0,len(indices),3):tri.append(tuple(start+j for j in indices[i:i+3]))
a=inside('Ship collision',hull.save('WreckCollision'),(0,0,0));a.static_mesh_component.set_visibility(False);a.static_mesh_component.set_cast_shadow(False)
rng=random.Random(907)
def planks(m,x,y,z,dx,dy,n):
    for i in range(n):m.box(wood,x+rng.uniform(-1.3,1.3),y-dy/2+(i+.5)*dy/n,z,dx-rng.uniform(0,2),dy/n-.7,4,.8)
def desk(dx,dy,h):
    m=Mesh();planks(m,0,0,h,dx,dy,4)
    for x in (-1,1):
        for y in (-1,1):m.box(wood,x*(dx/2-4.5),y*(dy/2-4.5),h/2,5.5,5.5,h)
    m.box(wood,0,dy/2-4,14,dx-5,4,5);return m
for tag,p,dx,dy in [('Mail',(-171,-106,38),267,231),('Hold',(655,90,13),249,154)]:
    m=Mesh();planks(m,0,0,0,dx,dy,12);inside(tag+' boards',m.save(tag+'Boards'),p)
for tag,p,dx,dy,h in [('Mail',(-204,-170,40),102,57,39),('Chart',(626,-123,181),88,55,38)]:
    inside(tag+' desk',desk(dx,dy,h).save(tag+'Desk'),p)
m=Mesh();m.box(wood,0,18,29,105,4,60)
for z in (0,20,40,60):m.box(wood,0,0,z,107,38,3)
for x in (-52,-17,17,52):m.box(wood,x,0,30,3,38,60)
for i in range(8):
    x=-36+34*(i%3);z=4+20*(i//3)
    m.box(red if i%3==1 else paper,x,-2,z,20,22,3,1);m.box(iron,x,-2,z+1.7,2,22,.5)
inside('Dead letter pigeonholes',m.save('SortingRack'),(-266,-165,43))
# Physical paper surfaces use a wide aspect with the upper edge away from the reader.
for key,sx,sy in [('Manifest',23,34),('Ledger',30,46),('Chart',35,51),('Letter',18,26)]:
    m=Mesh();m.box(red if key=='Ledger' else wood,0,0,0,sx+2,sy+2,2,1.1);m.box(paper,0,0,1.5,sx,sy,1.8,.6)
    m.face(pages[key],[(sx/2,-sy/2,2.48),(sx/2,sy/2,2.48),(-sx/2,sy/2,2.48),(-sx/2,-sy/2,2.48)],[(0,0),(1,0),(1,1),(0,1)])
    if key=='Ledger':m.box(brass,0,0,2.65,sx+1,.7,.3)
    mesh=m.save('Case'+key)
    if key=='Manifest':
        stand=desk(38,49,72).save('DispatchStand')
        place('Quayside dispatch stand',stand,(109,-94,0),yaw=26)
        place('Dispatch manifest',mesh,(109,-94,75),yaw=26,tag='CaseManifest')
    elif key=='Ledger':inside('Mailroom ledger',mesh,(-204,-170,82),tag='CaseLedger')
    elif key=='Chart':inside('Pilots chart',mesh,(626,-123,222),tag='CaseChart')
    else:inside('Undelivered letter',mesh,(748,88,40),tag='CaseLetter',solid=False)
# A sea chest with a real internal cavity. Lid origin lies exactly on its rear hinges.
m=Mesh();m.box(wood,0,0,5,54,96,8,2)
for x in (-25,25):m.box(wood,x,0,22,4,94,32)
for y in (-46,46):m.box(wood,0,y,22,52,4,32)
for y in (-34,34):
    m.box(iron,-27,y,22,1.7,5,35);m.box(iron,27,y,22,1.7,5,35)
    for z in (10,32):m.disk(brass,-28.2,y,z,1.4,1.7,'x',10)
inside('Locker for mailbag seven',m.save('LetterChest'),(749,88,16))
m=Mesh();m.box(wood,-26,0,3,55,97,6,2);m.box(red,-26,0,6,46,87,2,3)
for y in (-34,34):m.box(iron,-26,y,7,54,5,2);m.disk(brass,-18,y,8,1.5,.8)
lid=inside('Hinged chest lid',m.save('LetterChestLid'),(775,88,55),tag='CaseLid',solid=False)
lid.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
# The letter rests on a folded canvas bag. The four holes in the shell button can be seen from above.
m=Mesh();m.box(red,0,0,5,40,60,10,4);m.box(red,1,2,11,35,56,4,3)
for y in (-21,22):m.box(iron,0,y,13,37,2,1)
m.disk(paper,5,21,13.7,3.0,1.1)
for x in (4.1,5.9):
    for y in (20.1,21.9):m.disk(iron,x,y,14.83,.38,.15,sides=9)
inside('Mailbag seven and shell button',m.save('CanvasMailbag'),(748,88,25.4),solid=False)
# The three separately selectable seals face the arriving diver at the broken end of the hold.
for j,(key,paperkey) in enumerate([('Anchor','Lock'),('Bell','Ledger'),('Beacon','Chart')]):
    m=Mesh();m.disk(iron,0,0,0,10.3,3.3,'x');m.disk(brass,-1.5,0,0,9.0,1.8,'x')
    icon=lib.load_asset(folder+'/T_Sketch_'+key)
    name='M_Seal'+key;matpath=folder+'/'+name
    mat=lib.load_asset(matpath) if lib.does_asset_exist(matpath) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-580,0);sample.texture=icon
    blend=edit.create_material_expression(mat,u.MaterialExpressionLinearInterpolate,-210,0)
    for pin,c in [('A',(.07,.12,.115)),('B',(.73,.48,.19))]:
        n=edit.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-570,210 if pin=='A' else 340);n.constant=u.LinearColor(*c,1);assert edit.connect_material_expressions(n,'',blend,pin)
    assert edit.connect_material_expressions(sample,'A',blend,'Alpha')
    assert edit.connect_material_property(blend,'',u.MaterialProperty.MP_BASE_COLOR)
    assert lib.save_loaded_asset(mat,False)
    # From local -X, screen right is +Y and screen up is +Z.
    pts=[(-1.7,-7.4,7.4),(-1.7,7.4,7.4),(-1.7,7.4,-7.4),(-1.7,-7.4,-7.4)]
    m.face(mat,pts,[(0,0),(1,0),(1,1),(0,1)])
    inside('Cipher seal '+key,m.save('Cipher'+key),(718,59+29*j,44),tag='Case'+key)
# An open rack keeps the buoyant and heavy specimens within reach of the player.
m=Mesh();m.box(wood,0,0,0,40,57,4,2);m.box(wood,0,0,50,40,57,3,2)
for x in (-18,18):
    for y in (-26,26):m.box(brass,x,y,25,2,2,52)
for y in (-28,28):m.box(iron,0,y,3,39,2,7)
inside('Ballast sample rack',m.save('BallastRack'),(565,132,19),tag='CaseTank')
paths=json.loads((root/'Art/EnvironmentPaths.json').read_text(encoding='utf8'))
for k,(xx,yy,zz,size) in enumerate([(-110,-195,43,35),(-244,-37,40,46),(679,-155,201,21),(797,100,16,33),(792,45,16,40)]):
    nm=['SM_Barrel','SM_Crate','SM_Telescope01','SM_Crate','SM_Barrel'][k]
    mesh=lib.load_asset(paths[nm]);bb=mesh.get_bounding_box();v=bb.max-bb.min;s=size/max(v.x,v.y,v.z)
    a=inside('Salvaged '+str(k+1),mesh,(xx,yy,zz-s*bb.min.z),solid=False);a.set_actor_scale3d(u.Vector(s,s,s))
for k,(p,nm,size) in enumerate([((-229,-186,82),'SM_Bottle02',11),((-167,-185,82),'SM_Lantern01',24),((655,-139,222),'SM_Lantern01',19)]):
    mesh=lib.load_asset(paths[nm]);bb=mesh.get_bounding_box();v=bb.max-bb.min;s=size/max(v.x,v.y,v.z)
    a=inside('Watch belongings '+str(k+1),mesh,(p[0],p[1],p[2]-s*bb.min.z),solid=False);a.set_actor_scale3d(u.Vector(s,s,s))
def light(label,p,power,color,r):
    a=actors.spawn_actor_from_class(u.PointLight,u.Vector(*world(*p)),u.Rotator());a.set_actor_label('NQ '+label);a.set_folder_path('Tide Post/Nanqi cabins');a.tags=['WreckInvestigation']
    c=a.point_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS)
    c.set_intensity(power);c.set_light_color(u.LinearColor(*color,1));c.set_attenuation_radius(r);c.set_cast_shadows(False)
for k,p,n,c in [('Mail pool',(-175,-130,143),100,(.94,.70,.42)),('Chart lamp',(615,-75,257),83,(.91,.71,.42)),('Cargo hatch',(681,84,106),126,(.46,.79,.90)),('Broken entrance',(165,-176,159),200,(.37,.69,.85))]:
    light(k,p,n,c,320)
assert level.save_current_level();u.log('NANQI_CABINS_READY')

