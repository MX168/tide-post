"""Produce the self-contained, editable Blender and glTF versions of the in-game mailroom prop."""
import bpy,math
from pathlib import Path
from mathutils import Vector,Matrix
R=Path(__file__).resolve().parents[1]/'Art/Mailroom'
bpy.ops.wm.open_mainfile(filepath=str(R/'SortingCase.blend'))
bpy.context.preferences.filepaths.save_version=0
def image_node(m,path,linear=False):
 node=m.node_tree.nodes.new('ShaderNodeTexImage')
 node.image=bpy.data.images.load(str(path),check_existing=True)
 if linear:node.image.colorspace_settings.name='Non-Color'
 return node
def surface(m,base,normal,orm,tint=(1,1,1)):
 m.use_nodes=True;nodes=m.node_tree.nodes;links=m.node_tree.links;nodes.clear()
 shader=nodes.new('ShaderNodeBsdfPrincipled');out=nodes.new('ShaderNodeOutputMaterial');links.new(shader.outputs['BSDF'],out.inputs['Surface'])
 bc=image_node(m,base);links.new(bc.outputs['Color'],shader.inputs['Base Color'])
 n=image_node(m,normal,True);nm=nodes.new('ShaderNodeNormalMap');links.new(n.outputs['Color'],nm.inputs['Color']);links.new(nm.outputs['Normal'],shader.inputs['Normal'])
 # glTF ORM maps store G roughness, B metallic. Blender's glTF exporter recognizes this layout.
 packed=image_node(m,orm,True);sep=nodes.new('ShaderNodeSeparateColor');links.new(packed.outputs['Color'],sep.inputs['Color'])
 links.new(sep.outputs['Green'],shader.inputs['Roughness']);links.new(sep.outputs['Blue'],shader.inputs['Metallic'])
for n in ['Oak','Edge']:
 surface(bpy.data.materials[n],R/'T_MailOak_BC.jpg',R/'T_MailOak_N.png',R/'T_MailOak_ORM.png')
for o in bpy.context.scene.objects:
 if o.name.startswith('UCX_'):o.hide_set(True)
spec=[(0,0,1.01,-5,-1.3,-.6,4.2),(1,0,.89,173,1.3,.9,3.25),(2,0,.96,5,.1,1,4.6),
 (0,1,.86,183,1.5,.7,3.),(1,1,1.03,-6,-.4,-.6,4.8),(1,2,.92,7,.4,0,3.6),(2,2,1.02,177,-.2,1.2,4.15)]
masters={}
for name,long in [('MailPacket',20.4),('DispatchFolio',19.5)]:
 root=R/'Prepared'/name
 bpy.ops.import_scene.fbx(filepath=str(root/('SM_TP_'+name+'.fbx')))
 parts=[o for o in bpy.context.selected_objects if o.type=='MESH'];assert len(parts)==1
 o=parts[0];o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
 coords=[v.co for v in o.data.vertices];lo=Vector([min(v[i] for v in coords) for i in range(3)]);hi=Vector([max(v[i] for v in coords) for i in range(3)])
 k=long/max(hi-lo);o.data.transform(Matrix.Scale(k,4)@Matrix.Translation(-Vector(((hi.x+lo.x)/2,(hi.y+lo.y)/2,lo.z))))
 m=bpy.data.materials.new('Maritime '+name);surface(m,*[next(root.glob('*_'+n+'.*')) for n in ('BC','N','ORM')]);o.data.materials.clear();o.data.materials.append(m)
 for poly in o.data.polygons:poly.material_index=0
 masters[name]=(o,k*(hi-lo))
for i,(col,row,s,yaw,ox,oy,h) in enumerate(spec):
 kind='DispatchFolio' if i in (1,3,5) else 'MailPacket';master,d=masters[kind];copy=master.copy();copy.data=master.data;bpy.context.collection.objects.link(copy)
 copy.name='Filed %02d - %s'%(i+1,kind)
 copy.location=((col-1)*26.65+ox,-1.9+oy,(4.275,22.925,41.975)[row]);copy.scale=(s,s,h/d.z)
 copy.rotation_euler.z=math.radians(-(90 if d.y>d.x else 0)-yaw)
for obj,dims in masters.values():bpy.data.objects.remove(obj,do_unlink=True)
# Use real metres for portable glTF interchange. Blender's glTF exporter does not convert scene scale_length.
bpy.data.orphans_purge(do_recursive=True)
for im in bpy.data.images:
 if im.source=='FILE' and not im.packed_file and Path(bpy.path.abspath(im.filepath)).is_file():im.pack()
for a in bpy.context.screen.areas:
 if a.type=='VIEW_3D':
  a.spaces.active.region_3d.view_distance=134;a.spaces.active.region_3d.view_location=(0,0,31)
bpy.ops.wm.save_as_mainfile(filepath=str(R/'SortingCase_Dressed.blend'))
bpy.ops.object.select_all(action='DESELECT')
renderparts=[o for o in bpy.context.scene.objects if o.type=='MESH' and not o.name.startswith('UCX_')]
for o in renderparts:o.select_set(True)
bpy.ops.object.empty_add(type='PLAIN_AXES');base=bpy.context.object;base.name='Nanqi Mail Sorting Case'
for o in renderparts:o.parent=base;o.select_set(True)
base.scale=(.01,.01,.01);base.select_set(True)
bpy.ops.export_scene.gltf(filepath=str(R/'SortingCase_Dressed.glb'),export_format='GLB',use_selection=True,export_cameras=False,export_lights=False)
print('DRESSED',len(renderparts))
