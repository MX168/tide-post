"""Run inside Blender with the supplied MS-03 blend open. Only writes new interchange files."""
import bpy
from pathlib import Path
import sys

out = Path(sys.argv[sys.argv.index('--') + 1])
out.mkdir(parents=True, exist_ok=True)
rig = bpy.data.objects['FISH_RIG']
body = bpy.data.objects['Fish_Viewport_Proxy']
parts = [body] + [o for o in bpy.context.scene.objects if o.type == 'MESH' and (o.name.startswith('GEAR_') or o.name == 'Mouth_inner_lining')]
for image in bpy.data.images:
    if image.packed_file:
        name = image.name
        (out / name).write_bytes(bytes(image.packed_file.data))
        print('EXTRACTED', name)
bpy.ops.object.select_all(action='DESELECT')
for obj in parts:
    obj.hide_set(False)
    obj.hide_viewport = False
    bpy.context.view_layer.objects.active = obj
    for mod in list(obj.modifiers):
        if mod.type == 'BEVEL':
            obj.modifiers.remove(mod)
    obj.data.calc_loop_triangles()
    count = len(obj.data.loop_triangles)
    target = 42000 if obj == body else 1100
    if count > target:
        dec = obj.modifiers.new('Game silhouette', 'DECIMATE')
        dec.ratio = target / count
        bpy.ops.object.modifier_move_to_index(modifier=dec.name, index=0)
        bpy.ops.object.modifier_apply(modifier=dec.name)
    obj.select_set(True)
bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
body.name = 'SK_MS03'
body.data.calc_loop_triangles()
print('GAME_TRIANGLES', len(body.data.loop_triangles), 'UV', len(body.data.uv_layers))
rig.hide_set(False)
rig.select_set(True)
scene = bpy.context.scene
scene.frame_start, scene.frame_end = 1, 97
for frame in (1, 8, 22, 41, 75, 97):
    scene.frame_set(frame)
    print('POSE', frame, [(n, tuple(round(v, 3) for v in rig.pose.bones[n].matrix.to_quaternion())) for n in ('CAUDAL','EYE.L','JAW_lower','GEAR_Main')])
scene.frame_set(1)
bpy.ops.export_scene.fbx(filepath=str(out / 'SK_MS03.fbx'), use_selection=True, object_types={'ARMATURE','MESH'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_step=1, bake_anim_simplify_factor=0, axis_forward='-Y', axis_up='Z', path_mode='STRIP')


