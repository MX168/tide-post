from pathlib import Path
import math,bpy,sys
from mathutils import Vector
a=Path(sys.argv[sys.argv.index('--')+1])/'Art/OffshoreAbbey/Dice';bpy.ops.wm.read_factory_settings(use_empty=True)
H=.015;R=.012;small=H*(1-math.cos(math.pi/5))/(1+math.cos(math.pi/5));v=[(0,0,H),(0,0,-H)]
for i in range(10):
 t=i*math.pi/5;v.append((R*math.cos(t),R*math.sin(t),small if i%2 else -small))
face=[]
for i in range(10):
 apex=1 if i%2 else 0
 f=[apex,2+(i-1)%10,2+i,2+(i+1)%10];f=f[::-1] if i%2 else f;face.append(f)
m=bpy.data.meshes.new('Pentagonal trapezohedron');m.from_pydata(v,[],face);m.update();o=bpy.data.objects.new('SM_PercentileDie',m);bpy.context.collection.objects.link(o)
uv=m.uv_layers.new(name='Reading');coords=[Vector(k) for k in v]
for p in m.polygons:
 i=p.index;normal=p.normal;localup=(Vector((0,0,1))-normal*normal.z).normalized();right=localup.cross(normal).normalized()
 pts=[(coords[v]@right,coords[v]@localup) for v in p.vertices];lo=[min(q[j] for q in pts) for j in (0,1)];hi=[max(q[j] for q in pts) for j in (0,1)]
 for loop,(x,y) in zip(p.loop_indices,pts):uv.data[loop].uv=((i%5+.06+.88*(x-lo[0])/(hi[0]-lo[0]))/5,(i//5+.06+.88*(y-lo[1])/(hi[1]-lo[1]))/2)
bpy.context.view_layer.objects.active=o;o.select_set(True)
bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(a/'PercentileDie.blend'))
bpy.ops.export_scene.fbx(filepath=str(a/'SM_PercentileDie.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP')