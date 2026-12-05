"""Build the mail cabinet in measured centimetres, including independent collision for its open pigeonholes.
Run in Blender's background mode. Coordinates used by the UE assembly have +Y at the back and Z up.
"""
import bpy,math,random,json,gzip
from mathutils import Vector
from pathlib import Path
R=Path(__file__).resolve().parents[1]/'Art/Mailroom';rng=random.Random(5319)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
def material(name,color,rough,metal=0,texture=None):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
 n=m.node_tree.nodes.get('Principled BSDF');n.inputs['Base Color'].default_value=(*color,1);n.inputs['Roughness'].default_value=rough;n.inputs['Metallic'].default_value=metal
 if texture:
  t=m.node_tree.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(R/texture));m.node_tree.links.new(t.outputs['Color'],n.inputs['Base Color'])
 return m
mats={'Oak':material('Oak',(.27,.15,.08),.64,texture='T_MailOak_BC.jpg'),'Bronze':material('Bronze',(.27,.17,.065),.45,.74),'Dark':material('Dark',(.055,.064,.045),.68,.4),'Label':material('Label',(.47,.35,.19),.72,texture='T_MailLabels_BC.png'),'Edge':material('Edge',(.20,.122,.07),.76,texture='T_MailOak_BC.jpg')}
parts=[];coll=[]
def hull(n,p,d):
 coll.append(dict(name=n,pos=list(p),size=list(d)))
def box(n,pos,size,mat='Oak',b=.15,grain=None,solid=False,rot=0):
 bpy.ops.mesh.primitive_cube_add(size=1,location=pos);o=bpy.context.object;o.name=n;o.dimensions=size;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 o.rotation_euler.y=math.radians(rot)
 if b:
  mod=o.modifiers.new('Hand eased arris','BEVEL');mod.width=min(b,min(size)*.4);mod.segments=3
  bpy.ops.object.modifier_apply(modifier=mod.name)
 o.data.materials.append(mats[mat]);parts.append((o,mat,grain if grain is not None else max(range(3),key=lambda i:size[i]),rng.random()*.64,rng.random()*.65,None))
 if solid:hull(n,pos,size)
 return o
def stud(x,y,z,rad=.32):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=(x,y,z));o=bpy.context.object;o.name='Peened screw';o.scale=(rad,.065,rad);o.data.materials.append(mats['Bronze']);parts.append((o,'Bronze',0,0,0,None))
 box('Recessed screw slot',(x,y-.061,z),(.95*rad,.026,.17*rad),'Dark',.013,rot=rng.uniform(-65,65))
def plaque(x,z,index,width=9.8,height=1.94,y=-13.53):
 # A stamped metal frame has a recessed paper window, separate rim and two slotted fixing heads.
 box('Stamped brass label surround',(x,y,z),(width+.94,.36,height+.55),'Bronze',.165)
 box('Recess shadow',(x,y-.184,z),(width+.17,.12,height+.12),'Dark',.055)
 p=(x,y-.253,z);o=box('Engraved slip '+str(index+1),p,(width,.035,height),'Label',.009)
 parts[-1]=(*parts[-1][:-1],(index,x,z,width,height))
 for sign in (-1,1):stud(x+sign*(width*.5+.27),y-.21,z,.16)
# Break up the broad back into stable quarter-sawn staves, with one smooth collision surface.
for j in range(11):
 x=-37.4+j*7.47
 box('Shiplapped vertical back %02d'%j,(x,12.25,32.4),(7.43,1.65,57.8),'Oak',.09,2)
hull('Back', (0,12.25,32.4),(82.1,1.65,57.8))
for x in (-39.95,39.95):box('Mortised side',(x,0,31.3),(2.5,27.3,59.5),'Oak',.29,2,True)
for x in (-13.35,13.35):box('Housed division',(x,.12,31.6),(1.36,26.2,55.1),'Oak',.16,2,True)
for i,z in enumerate((3.15,22.1,41.15,60.8)):
 depth=27.0 if i in (1,2) else 28.0;thick=1.65 if i in (1,2) else 2.25
 box('Shelf with dressed edge '+str(i),(0,0,z),(81.95,depth,thick),'Oak',.19,0,True)
 box('Oiled front nosing',(0,-depth/2+.08,z-.24),(81.6,.75,thick+.47),'Edge',.21,0)
for x in (-37.6,37.6):
 for y in (-10.8,10.8):box('Square foot',(x,y,1.0),(6.2,4.3,2),'Edge',.18,0,True)
box('Rebated crown',(0,0,62.4),(83.6,28.5,1.38),'Edge',.24,0,True)
box('Raised cornice',(0,-.1,63.42),(84.4,29.4,1.22),'Oak',.25,0,True)
# Blued corner straps along the face, the cap and returns. Rivets follow timber joints.
for x,sign in [(-39.85,1),(39.85,-1)]:
 for z in (5.8,58.3):
  box('Patinated brass corner strap',(x,-13.74,z),(1.25,.22,5.5),'Bronze',.105,2)
  for zz in (-1.91,1.91):stud(x,-13.89,z+zz,.29)
  box('Strap return',(x+sign*1.36,-13.73,z+(2.15 if z>30 else -2.15)),(3.64,.19,1.19),'Bronze',.10)
 for z in (20.7,39.8):stud(x,-13.725,z,.3)
for row,z in enumerate((3.02,21.92,41.00)):
 for col,x in enumerate((-26.62,0,26.62)):plaque(x,z,3*row+col,width=8.3,height=1.7,y=-14.12 if row==0 else -13.75)
plaque(0,61.69,9,width=18.0,height=2.08,y=-14.47)
# Export canonical mesh/UV data and an editable Blender and FBX source for the modeller.
groups={};bpy.context.view_layer.update()
for o,m,grain,s,t,tag in parts:
 me=o.data;me.calc_loop_triangles();uvlay=me.uv_layers.active or me.uv_layers.new(name='UVMap')
 g=groups.setdefault(m,{'vertices':[],'triangles':[],'uv':[]})
 pts=[o.matrix_world@v.co for v in me.vertices]
 for face in me.polygons:
  n1=(o.matrix_world.to_3x3().inverted().transposed()@face.normal).normalized();dominant=max(range(3),key=lambda j:abs(n1[j]))
  for loop in face.loop_indices:
   pt=pts[me.loops[loop].vertex_index];dims=[j for j in range(3) if j!=dominant]
   uaxis=grain if grain in dims else dims[0];vaxis=next(j for j in dims if j!=uaxis)
   u=pt[uaxis]/96+s;v=pt[vaxis]/44+t
   if tag:
    index,x,z,ww,hh=tag;u=(index%2+(pt.x-x)/ww+.5)/2;v=(index//2+.5-(pt.z-z)/hh)/8
   uvlay.data[loop].uv=(u,1-v)
 for tri in me.loop_triangles:
  first=len(g['vertices'])
  for lp in tri.loops:
   pt=pts[me.loops[lp].vertex_index];g['vertices'].append([round(float(j),5) for j in pt])
   uv=uvlay.data[lp].uv;g['uv'].append([round(uv.x,6),round(1-uv.y,6)])
  g['triangles'].append([first,first+2,first+1])
with gzip.open(R/'SortingCase.geometry.json.gz','wt',encoding='utf8') as f:json.dump({'groups':groups,'collision':coll},f,separators=(',',':'))
bpy.ops.object.select_all(action='SELECT');bpy.context.view_layer.objects.active=parts[0][0];bpy.ops.object.join()
o=bpy.context.object;o.name='SM_NQ_SortingCase'
bpy.context.scene.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
for j,c in enumerate(coll):
 bpy.ops.mesh.primitive_cube_add(size=1,location=c['pos']);ob=bpy.context.object;ob.name='UCX_SM_NQ_SortingCase_%02d'%j;ob.dimensions=c['size'];bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);ob.display_type='WIRE';ob.hide_render=True
bpy.ops.wm.save_as_mainfile(filepath=str(R/'SortingCase.blend'),relative_remap=True)
bpy.ops.export_scene.fbx(filepath=str(R/'SM_NQ_SortingCase.fbx'),axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP')
print('MAILCASE',sum(len(i['triangles']) for i in groups.values()),len(coll))
