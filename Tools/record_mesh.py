import bpy,math,random,sys
from pathlib import Path
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
nx,ny=18,8;verts=[];uv=[];faces=[];rng=random.Random(107)
for j in range(ny+1):
    for i in range(nx+1):
        u,v=i/nx,j/ny
        y=(.5-u)*.16;z=(.5-v)*.108
        if i in (0,nx):y+=rng.uniform(-.0012,.0012)
        if j in (0,ny):z+=rng.uniform(-.0022,.0022)
        x=.006*math.sin(5.1*u+v)+.007*(v-.5)**2+.008*max(0,u+v-1.58)**1.2
        verts.append((x,y,z));uv.append((u,1-v))
        if j<ny and i<nx:
            a=j*(nx+1)+i;faces.append((a,a+nx+1,a+nx+2,a+1))
m=bpy.data.meshes.new('Memory paper');m.from_pydata(verts,[],faces);m.update()
layer=m.uv_layers.new(name='Print')
for poly in m.polygons:
    poly.use_smooth=True
    for idx in poly.loop_indices:layer.data[idx].uv=uv[m.loops[idx].vertex_index]
o=bpy.data.objects.new('SM_TP_Record',m);bpy.context.scene.collection.objects.link(o)
bpy.context.view_layer.objects.active=o;o.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(Path(sys.argv[-1])/'SM_TP_Record.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')

