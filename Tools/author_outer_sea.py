"""Generate the curved offshore flank for the distant eye."""
import math
from pathlib import Path
import sys
import bpy

project = Path(sys.argv[sys.argv.index('--') + 1])
art = project / 'Art/OuterSea'
art.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
verts, faces, uvs = [], [], []
nx, ny = 48, 32
for j in range(ny + 1):
    for i in range(nx + 1):
        u, v = i / nx, j / ny
        s, t = 2*u - 1, 2*v - 1
        # The flank turns away at the edges; the globe and the two eyelids have distinct relief.
        lens = math.exp(-((s/.24)**2 + (t/.18)**2)*1.25)
        lid = math.exp(-((abs(t)-.14*(1-min(1, (s/.53)**2)))/.045)**2-(s/.55)**4)
        depth = -1.8*(1-.60*s*s-.66*t*t) - .48*lens - .10*lid + .07*s*t
        verts.append((depth, s*12, t*8)); uvs.append((u,v))
        if i < nx and j < ny:
            k = j*(nx+1)+i
            faces.append((k, k+nx+1, k+nx+2, k+1))
mesh=bpy.data.meshes.new('SM_AbyssFlank');mesh.from_pydata(verts, [], faces);mesh.update()
uv=mesh.uv_layers.new(name='FlankUV')
for loop in mesh.loops: uv.data[loop.index].uv=uvs[loop.vertex_index]
for face in mesh.polygons: face.use_smooth=True
obj=bpy.data.objects.new(mesh.name,mesh);bpy.context.collection.objects.link(obj)
bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(art/(mesh.name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
