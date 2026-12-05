"""Export the authored abbey, a cut and capped skerry, and a deep fluted sounding hollow."""
from pathlib import Path
import bpy,bmesh,math,random,sys
from mathutils import Vector
r=Path(sys.argv[sys.argv.index('--')+1]);a=r/'Art/OffshoreAbbey';p=a/'Prepared/SaltAbbey';out=a/'Models';out.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=str(p/'SM_TP_SaltAbbey.fbx'))
isle=next(o for o in bpy.context.scene.objects if o.type=='MESH')
isle.data.transform(isle.matrix_world.copy());from mathutils import Matrix
isle.matrix_world=Matrix.Identity(4);isle.name='SM_SaltAbbey'
# Rejoin the three source maps in the native file and the portable GLB.
mat=bpy.data.materials.new('Salt limestone and basalt');mat.use_nodes=True;tree=mat.node_tree;bs=tree.nodes.get('Principled BSDF')
for tag in ('BC','N','ORM'):
 tex=tree.nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(next(p.glob('*_'+tag+'.*'))));tex.image.colorspace_settings.name='sRGB' if tag=='BC' else 'Non-Color';tex.image.pack()
 if tag=='BC':tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
 elif tag=='N':
  nor=tree.nodes.new('ShaderNodeNormalMap');tree.links.new(tex.outputs[0],nor.inputs['Color']);tree.links.new(nor.outputs[0],bs.inputs['Normal'])
 else:
  sep=tree.nodes.new('ShaderNodeSeparateColor');tree.links.new(tex.outputs[0],sep.inputs[0]);tree.links.new(sep.outputs['Green'],bs.inputs['Roughness']);tree.links.new(sep.outputs['Blue'],bs.inputs['Metallic'])
isle.data.materials.clear();isle.data.materials.append(mat)
def select(obj):
 bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
def emit(obj):
 select(obj);bpy.ops.export_scene.fbx(filepath=str(out/(obj.name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
emit(isle);bpy.ops.export_scene.gltf(filepath=str(out/'SaltAbbey.glb'),export_format='GLB',use_selection=True)
bm=bmesh.new();bm.from_mesh(isle.data);h=max(v.co.z for v in bm.verts);cut=h*.34
op=bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=.0001,plane_co=(0,0,cut),plane_no=(0,0,1),clear_outer=True)
boundary=[e for e in bm.edges if e.is_boundary and all(abs(v.co.z-cut)<.001 for v in e.verts)]
if boundary:bmesh.ops.holes_fill(bm,edges=boundary)
m=bpy.data.meshes.new('Capped lower island');bm.to_mesh(m);bm.free();sk=bpy.data.objects.new('SM_AbbeySkerry',m);bpy.context.collection.objects.link(sk);m.materials.append(mat)
select(sk);mod=sk.modifiers.new('Reef silhouette','DECIMATE');mod.ratio=.27;bpy.ops.object.modifier_apply(modifier=mod.name);emit(sk)
# An irregular annulus and interior lining are real geometry; its centre drops into a recessed floor.
rng=random.Random(1881);v=[];faces=[];N=96
levels=[(7.05,-7.8),(6.50,-4.1),(5.95,-1.2),(5.55,-.08),(5.02,.34),(4.48,.04),(4.18,-.62),(3.69,-1.86),(3.17,-3.58),(2.31,-5.37),(1.32,-6.8),(.04,-7.40)]
for j,(rad,z) in enumerate(levels):
 for i in range(N):
  t=2*math.pi*i/N;f=1+.075*math.sin(3*t+.44)+.055*math.sin(7*t)+.025*math.sin(17*t+j*.4)
  tooth=(max(0,math.cos(19*t+.31))**4)*(.91 if j==6 else .35 if j==7 else .035)
  rr=rad*f-tooth
  v.append((rr*math.cos(t),rr*.85*math.sin(t),z+.13*math.sin(11*t+.21*j)-.44*tooth))
  if j:
   a0=(j-1)*N+i;b0=(j-1)*N+(i+1)%N;c=j*N+(i+1)%N;d=j*N+i
   faces.extend([(a0,b0,c),(a0,c,d)])
faces.append(tuple((len(levels)-1)*N+i for i in range(N)))
me=bpy.data.meshes.new('Fluted drowned doline');me.from_pydata(v,[],faces);me.update();cave=bpy.data.objects.new('SM_SoundingHollow',me);bpy.context.collection.objects.link(cave)
attribute=me.color_attributes.new(name='Cavity occlusion',type='FLOAT_COLOR',domain='POINT')
shades=[.24,.36,.64,.86,.94,.74,.42,.24,.10,.04,.012,.003]
for i,item in enumerate(attribute.data):
 j,ring=divmod(i,N);item.color=(shades[j],.5+.5*math.cos(ring*.67),1,1)
select(cave);bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project();bpy.ops.object.mode_set(mode='OBJECT');emit(cave)
bpy.context.preferences.filepaths.save_version=0
sk.hide_set(True);cave.hide_set(True);select(isle);bpy.ops.wm.save_as_mainfile(filepath=str(out/'SaltAbbey.blend'))
print('OFFSHORE_FORMS',len(isle.data.polygons),len(sk.data.polygons),len(cave.data.polygons))