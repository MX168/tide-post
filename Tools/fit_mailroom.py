"""Install the measured sorter, the Tripo mail and the matching Chaos shapes in the existing ship."""
from pathlib import Path
import gzip,json,math,runpy
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));art=r/'Art/Mailroom'
L=u.EditorAssetLibrary;assets=u.AssetToolsHelpers.get_asset_tools();E=u.MaterialEditingLibrary
S=u.get_editor_subsystem(u.StaticMeshEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);lev=u.get_editor_subsystem(u.LevelEditorSubsystem)
dst='/Game/TidePost/Mailroom';L.make_directory(dst)
def asset(n):return L.load_asset(dst+'/'+n)
def tex(path,mode):
 t=u.AssetImportTask();t.filename=str(path);t.destination_path=dst;t.automated=True;t.replace_existing=True;t.save=True;assets.import_asset_tasks([t])
 obj=asset(path.stem);assert obj
 if mode=='N':obj.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
 if mode=='ORM':obj.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 obj.set_editor_property('srgb',mode=='BC');obj.set_editor_property('max_texture_size',2048);L.save_loaded_asset(obj,False);return obj
textures={key:tex(next(art.glob('T_MailOak_'+key+'.*')),key) for key in ('BC','ORM','N')}
label=tex(art/'T_MailLabels_BC.png','BC')
def mat(n,base,tint,rough,metal,wood=False):
 name='M_NQ_'+n;m=asset(name) if L.does_asset_exist(dst+'/'+name) else assets.create_asset(name,dst,u.Material,u.MaterialFactoryNew());E.delete_all_material_expressions(m)
 def node(kind,x,y,**kw):
  v=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
  for k,val in kw.items():v.set_editor_property(k,val)
  return v
 def bind(v,key,output=''):assert E.connect_material_property(v,output,getattr(u.MaterialProperty,'MP_'+key))
 def sample(t,typ,y):return node('TextureSample',-560,y,texture=t,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+typ))
 col=node('Constant3Vector',-530,90,constant=u.LinearColor(*tint,1))
 if base:
  src=sample(base,'COLOR',-120);mul=node('Multiply',-240,-20);E.connect_material_expressions(src,'RGB',mul,'A');E.connect_material_expressions(col,'',mul,'B');col=mul
 bind(col,'BASE_COLOR');bind(node('Constant',-200,490,r=metal),'METALLIC')
 if wood:
  orm=sample(textures['ORM'],'MASKS',240);bind(orm,'ROUGHNESS','G');bind(sample(textures['N'],'NORMAL',550),'NORMAL','RGB')
 else:
  bind(node('Constant',-210,255,r=rough),'ROUGHNESS')
 L.save_loaded_asset(m,False);return m
materials={'Oak':mat('QuarterSawnOak',textures['BC'],(.74,.69,.64),.64,0,True),'Edge':mat('EdgeGrain',textures['BC'],(.50,.43,.36),.72,0,True),'Bronze':mat('WornBrass',textures['BC'],(1.12,.83,.48),.47,.70),'Dark':mat('OxidizedBrass',None,(.051,.051,.036),.67,.5),'Label':mat('ServiceSlips',label,(.87,.84,.80),.77,0)}
def box_body(sm,rows):
 body=sm.get_editor_property('body_setup');agg=body.get_editor_property('agg_geom')
 boxes=[]
 for row in rows:
  e=u.KBoxElem()
  for field,val in dict(center=u.Vector(*row['pos']),x=row['size'][0],y=row['size'][1],z=row['size'][2]).items():e.set_editor_property(field,val)
  boxes.append(e)
 agg.set_editor_property('box_elems',boxes)
 for prop in ('sphere_elems','sphyl_elems','convex_elems'):agg.set_editor_property(prop,[])
 body.set_editor_property('agg_geom',agg);body.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
 geo=u.GeometryScript_Collision;shape=geo.get_simple_collision_from_static_mesh(sm)
 geo.set_simple_collision_of_static_mesh(shape,sm,u.GeometryScriptSetSimpleCollisionOptions())
 body.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX);L.save_loaded_asset(sm,False)
 assert S.get_simple_collision_count(sm)==len(rows),(sm,len(rows),S.get_simple_collision_count(sm))
def lods(sm,mid,last):
 opts=u.StaticMeshReductionOptions();opts.auto_compute_lod_screen_size=False
 opts.reduction_settings=[u.StaticMeshReductionSettings(percent_triangles=k,screen_size=s) for k,s in [(1.,1.),(mid,.21),(last,.075)]]
 S.set_lods(sm,opts);assert sm.get_num_lods()==3
geom=json.loads(gzip.decompress((art/'SortingCase.geometry.json.gz').read_bytes()));dm=u.DynamicMesh();slots=[]
for i,(key,g) in enumerate(geom['groups'].items()):
 if key=='Label':
  # Front-facing cabinet labels must read left-to-right in Unreal's left-handed view.
  for uv in g['uv']:
   tile=min(1,max(0,int(uv[0]*2)));uv[0]=tile+.5-uv[0]
 b=u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*v) for v in g['vertices']],triangles=[u.IntVector(*v) for v in g['triangles']],uv0=[u.Vector2D(*v) for v in g['uv']]);u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,b,i,False)
 slots.append(u.StaticMaterial(material_interface=materials[key],material_slot_name=key))
path=dst+'/SM_NQ_SortingCase'
if L.does_asset_exist(path):
 case=L.load_asset(path);u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,case,u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
else:case,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=True))
case.set_editor_property('static_materials',slots);lods(case,.50,.18);box_body(case,geom['collision'])
runpy.run_path(str(r/'Tools/import_tripo.py'),init_globals={'prepared_dir':art/'Prepared','only_species':['MailPacket','DispatchFolio']})
packet=L.load_asset('/Game/TidePost/Tripo/MailPacket/SM_TP_MailPacket');assert packet
lods(packet,.28,.075)
bb=packet.get_bounding_box();ctr=(bb.min+bb.max)*.5;d=bb.max-bb.min
box_body(packet,[dict(pos=[ctr.x,ctr.y,ctr.z],size=[d.x*.96,d.y*.96,d.z*.94])])
folio=L.load_asset('/Game/TidePost/Tripo/DispatchFolio/SM_TP_DispatchFolio');assert folio
lods(folio,.28,.075);fb=folio.get_bounding_box();fc=(fb.min+fb.max)*.5;fd=fb.max-fb.min
box_body(folio,[dict(pos=[fc.x,fc.y,fc.z],size=[fd.x*.95,fd.y*.95,fd.z*.93])])
# Make duplicate, shared collision meshes only for this project's solid scenery, leaving the vendor package intact.
solids={};dstcol='/Game/TidePost/Contact';L.make_directory(dstcol)
def fitted(sm):
 name=sm.get_name()
 if name in solids:return solids[name]
 path=dstcol+'/'+name
 target=L.load_asset(path) if L.does_asset_exist(path) else L.duplicate_asset(sm.get_path_name().split('.')[0],path)
 body=target.get_editor_property('body_setup')
 if body is None:S.add_simple_collisions(target,u.ScriptingCollisionShapeType.BOX);body=target.get_editor_property('body_setup')
 body.set_editor_property('double_sided_geometry',True);body.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 target.set_editor_property('lod_for_collision',max(0,target.get_num_lods()-1))
 L.save_loaded_asset(target,False);solids[name]=target;return target
def solid(a,profile='TideWreckSolid'):
 c=a.static_mesh_component;c.set_collision_profile_name(profile);c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)

def tag(a,val):
 if val not in list(map(str,a.tags)):a.tags=list(a.tags)+[val]
def ship(x,y,z):
 t=math.radians(-76);return u.Vector(1550+x*math.cos(t)-y*math.sin(t),-920+x*math.sin(t)+y*math.cos(t),z)
def catalog(level):
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 if world.get_path_name().split('.')[0]!='/Game/TidePost/'+level:
  assert lev.save_current_level();assert lev.load_level('/Game/TidePost/'+level)
 return {a.get_actor_label():a for a in A.get_all_level_actors() if isinstance(a,u.StaticMeshActor) and a.get_path_name().split(':')[0].endswith('.'+level.split('/')[-1])}
# The original sorter belongs to the persistent ship. Its table and lamp dress in and out with the mail room.
all=catalog('Harbour');rack=all['NQ Dead letter pigeonholes'];c=rack.static_mesh_component;c.set_static_mesh(case);c.set_editor_property('override_materials',[])
rack.set_actor_location(ship(-263,-120,40),False,True);rack.set_actor_rotation(u.Rotator(yaw=104),False);tag(rack,'NQMailCase');solid(rack)
t=rack.get_actor_transform()
# Two cells intentionally left open. The three row heights match the tops of the actual shelf boards.
cells=[(0,0,1.01,-5.,-1.3,-.6,4.2),(1,0,.89,173.,1.3,.9,3.25),(2,0,.96,5.,.1,1.,4.6),
 (0,1,.86,183.,1.5,.7,3.0),(1,1,1.03,-6.,-.4,-.6,4.8),(1,2,.92,7.,.4,0.,3.6),(2,2,1.02,177.,-.2,1.2,4.15)]
for i,(col,row,scale,slant,x,y,thick) in enumerate(cells):
 parcel,bb0,dims=(folio,fb,fd) if i in (1,3,5) else (packet,bb,d)
 pos=t.transform_location(u.Vector((1-col)*26.65-x,-1.9+y,(4.275,22.925,41.975)[row]));title='NQ Filed packet %02d'%(i+1)
 a=all.get(title) or A.spawn_actor_from_class(u.StaticMeshActor,pos,u.Rotator());a.set_actor_label(title);a.set_folder_path('Tide Post/Nanqi cabins')
 a.tags=['WreckInvestigation','NQMailPacket'];c=a.static_mesh_component;c.set_static_mesh(parcel)
 a.set_actor_scale3d(u.Vector(scale,scale,thick/dims.z));a.set_actor_rotation(u.Rotator(yaw=104+(90 if dims.y>dims.x else 0)+slant),False)
 a.set_actor_location(pos-u.Vector(0,0,bb0.min.z*thick/dims.z),False,True);solid(a)
# Use the carved table itself for persistent contact, keeping desk-top clues aligned during streaming.
deskmesh=fitted(L.load_asset('/Game/TidePost/Tripo/WritingDesk/SM_TP_WritingDesk'))
for name,hpos in [('Mail',(-204,-170,39.8,102,57,41.8)),('Chart',(626,-123,180.5,88,55,40.6))]:
 a=all['NQ '+name+' desk'];c=a.static_mesh_component;c.set_static_mesh(deskmesh);d0=deskmesh.get_bounding_box();d0=d0.max-d0.min;wide=d0.x>=d0.y;x,y,z,width,depth,height=hpos
 a.set_actor_scale3d(u.Vector((width if wide else depth)/d0.x,(depth if wide else width)/d0.y,height/d0.z))
 a.set_actor_location(ship(x,y,z),False,True);a.set_actor_rotation(u.Rotator(yaw=-76+(0 if wide else 90)),False);c.set_visibility(False);a.set_actor_hidden_in_game(True);solid(a);tag(a,'NQ'+name+'DeskContact')
reefs=0
for name,a in all.items():
 if name.startswith(('Reef colony ','Reef rubble ','Outer arch coral ')):
  c=a.static_mesh_component;c.set_static_mesh(fitted(c.static_mesh));solid(a,'TideReefSolid');tag(a,'NQReefContact');reefs+=1
 elif name in ('Outer Reef limestone arch','Outer Reef sand channels'):solid(a,'TideReefSolid')
 elif name=='Water column' or name.startswith('Water shaft '):
  # These meshes draw transmitted light inside the sea and have no physical surface.
  a.static_mesh_component.set_collision_profile_name('NoCollision')
assert reefs==135,reefs
assert lev.save_current_level()
for level in ('Mail','Chart','Hold'):
 for name,a in catalog('Cabins/'+level+'Dressing').items():
  c=a.static_mesh_component
  if 'carved desk' in name:c.set_collision_profile_name('NoCollision')
  elif 'Salvaged ' in name or 'Watch belongings' in name:
   c.set_static_mesh(fitted(c.static_mesh));solid(a);tag(a,'NQCabinContact')
 if level=='Mail':
  center=ship(-245,-86,119)
  bounce=next((a for a in A.get_all_level_actors() if a.get_actor_label()=='NQ Mailroom timber bounce'),None)
  if not bounce:bounce=A.spawn_actor_from_class(u.PointLight,center,u.Rotator())
  bounce.set_actor_label('NQ Mailroom timber bounce');bounce.set_folder_path('Tide Post/Nanqi cabins');bounce.tags=['WreckInvestigation']
  light=bounce.point_light_component;light.set_mobility(u.ComponentMobility.MOVABLE);light.set_editor_property('intensity_units',u.LightUnits.LUMENS)
  light.set_intensity(7.5);light.set_light_color(u.LinearColor(.84,.82,.73,1));light.set_attenuation_radius(136);light.set_editor_property('source_radius',18.);light.set_cast_shadows(False)
 assert lev.save_current_level()
def counts(m):
 return [sum(len(u.ProceduralMeshLibrary.get_section_from_static_mesh(m,j,k)[1])//3 for k in range(m.get_num_sections(j))) for j in range(m.get_num_lods())]
(art/'in_engine.json').write_text(json.dumps({'case_lod_triangles':counts(case),'packet_lod_triangles':counts(packet),'folio_lod_triangles':counts(folio),'case_collision_boxes':S.get_simple_collision_count(case),'packet_collision_boxes':S.get_simple_collision_count(packet),'case_ship_cm':[-263,-120,40],'solid_reef_actors':reefs,'occupied_cells':len(cells),'source_packet_local_cm':[d.x,d.y,d.z]},indent=2),'utf8')
u.log('MAILROOM_INSTALLED')
