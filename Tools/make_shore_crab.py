"""Model and bind a small rock crab in centimetres; each articulated segment keeps its shell."""
import math, random, sys
from pathlib import Path
import bpy
from mathutils import Vector, Quaternion

out = Path(sys.argv[sys.argv.index('--')+1])/'Art/Life/ShoreCrab'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
scene.render.fps=24;scene.frame_start=1;scene.frame_end=33
randomizer=random.Random(148)
v=[];f=[];colors=[];owners=[];bones=[]
rust=(.41,.155,.061);olive=(.25,.215,.105);ivory=(.64,.51,.31);dark=(.075,.066,.045)
def bone(name,a,b,parent='Shell',axis=(0,0,1),swing=0,phase=0):
    bones.append((name,Vector(a),Vector(b),parent,Vector(axis),swing,phase))
    return name
def point(p,col,b):
    v.append(tuple(p));colors.append(tuple(col));owners.append(b)
    return len(v)-1
def orbit(b,fn,rings,around):
    base=len(v)
    for j in range(rings+1):
        for i in range(around):
            p,c=fn((j+.0001)/(rings+.0002),i*math.tau/around)
            point(p,c,b)
    for j in range(rings):
        for i in range(around):
            a=base+j*around+i;d=base+j*around+(i+1)%around
            f.append((a,d,d+around,a+around))
def oval(b,c,size,col,shape=False):
    c=Vector(c)
    def form(t,a):
        lat=math.pi*(t-.5);rad=math.cos(lat);s=math.sin(a)
        spikes=1+(.085*max(0,math.cos(16*a))**6*rad**5 if shape else 0)
        width=(1+.19*s)*spikes if shape else 1
        p=c+Vector((size[0]*rad*math.cos(a)*width,size[1]*rad*s,size[2]*math.sin(lat)))
        if shape:
            relief=.22*math.sin(2.8*p.x+.5*math.sin(p.y))*math.sin(2*p.y)
            p.z+=max(0,math.sin(lat))*(.09*math.cos(p.x*1.7)+relief*.29)
            m=.70+.26*(.5+.5*math.sin(p.x*2.9+math.cos(p.y*2))*math.cos(p.y*2.65))+.14*randomizer.random()
        else:m=.95+.07*randomizer.random()
        return p,[x*m for x in col]
    orbit(b,form,12 if shape else 7,64 if shape else 16)
def segment(b,pts,radii,col,tip=False):
    points=list(map(Vector,pts));last=len(points)-1
    for j,(p,rad) in enumerate(zip(points,radii)):
        axis=(points[min(j+1,last)]-points[max(0,j-1)]).normalized()
        other=axis.cross(Vector((0,0,1)))
        if other.length<.02:other=axis.cross(Vector((0,1,0)))
        other.normalize();up=other.cross(axis).normalized()
        start=len(v)
        for i in range(12):
            a=math.tau*i/12
            tint=([k*.31 for k in col] if tip and j==last else [k*(.79+.19*(1+math.sin(a))*.5) for k in col])
            point(p+rad*(other*math.cos(a)+up*.76*math.sin(a)),tint,b)
        if j:
            for i in range(12):
                a=start+i;d=start+(i+1)%12
                f.append((a-12,a,d,d-12))
    f.append(tuple(range(start,start+12)))
bone('Shell',(0,-1.8,2.45),(0,2.2,2.45),None)
oval('Shell',(0,0,2.53),(4.3,2.88,1.48),olive,True)
for s in (-1,1):
    # Lateral carapace teeth, eye sockets and black optical surfaces.
    for j in range(4):
        y=.85-j*.67;x=s*(4.0-.22*j)
        segment('Shell',[(x,y,2.7),(x+s*.36,y+.16,2.66),(x+s*.67,y+.32,2.63)],[.35,.24,.035],ivory)
    segment('Shell',[(s*1.7,1.89,3),(s*1.98,2.63,3.31),(s*2.04,2.99,3.53)],[.35,.24,.22],olive)
    oval('Shell',(s*2.04,3.0,3.58),(.33,.36,.31),(.012,.020,.018))
    for j in range(4):
        y=1.18-j*.93
        a=(s*2.8,y,2.08);k=(s*(4.55+.17*j),y+.44-.52*j,2.37)
        w=(s*(5.4+.32*j),y+.58-.92*j,1.10);toe=(s*(6.45+.14*j),y+.98-j*.98,.07)
        phase=(j%2+(s>0))*math.pi
        upper=bone(f'Leg{s}_{j}',a,k,axis=(0,0,1),swing=s*13,phase=phase)
        lower=bone(f'Foot{s}_{j}',k,w,upper,axis=(0,1,0),swing=9,phase=phase+.72)
        segment(upper,[a,tuple((Vector(a)+Vector(k))*.5),k],[.33,.48,.25],rust)
        segment(lower,[k,w,toe],[.33,.24,.045],ivory,True)
    a=(s*2.38,1.43,2.2);k=(s*4.17,2.15,1.96);w=(s*3.79,3.78,2.38)
    claw=bone(f'Claw{s}',a,k,axis=(0,0,1),swing=s*4,phase=.66*s)
    segment(claw,[a,k,w],[.41,.60,.48],rust)
    oval(claw,w,(.72 if s==1 else .56,1.00,.62),rust)
    segment(claw,[(s*4.08,3.9,2.34),(s*4.01,4.90,2.48),(s*3.65,5.23,2.65)],[.44,.29,.055],ivory,True)
    digit=bone(f'Dactyl{s}',(s*3.56,3.95,2.5),(s*3.24,4.74,2.59),claw,swing=s*6,phase=.6*s)
    segment(digit,[(s*3.55,3.96,2.51),(s*3.23,4.72,2.64),(s*3.56,5.08,2.65)],[.35,.22,.04],rust,True)
mesh=bpy.data.meshes.new('Carapace and appendages');mesh.from_pydata(v,[],f);mesh.update()
obj=bpy.data.objects.new('SK_ShoreCrab',mesh);bpy.context.collection.objects.link(obj)
# Recalculate winding on each disconnected organic part.
import bmesh
bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(mesh);bm.free()
for face in mesh.polygons:face.use_smooth=True
attr=mesh.color_attributes.new(name='Pigment',type='FLOAT_COLOR',domain='POINT')
for i,c in enumerate(colors):attr.data[i].color=(*c,1)
# Pigment UVs also survive FBX pipelines that strip skeletal vertex colours.
rg=mesh.uv_layers.new(name='PigmentRG');bl=mesh.uv_layers.new(name='PigmentB')
for loop in mesh.loops:
    r,g,b=colors[loop.vertex_index]
    rg.data[loop.index].uv=(r,1-g)
    bl.data[loop.index].uv=(b,.5)
mat=bpy.data.materials.new('M_ShoreCrab');mat.use_nodes=True
col=mat.node_tree.nodes.new('ShaderNodeVertexColor');col.layer_name='Pigment'
mat.node_tree.links.new(col.outputs['Color'],mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
mesh.materials.append(mat)
arm=bpy.data.armatures.new('ShoreCrab');rig=bpy.data.objects.new('Armature',arm);bpy.context.collection.objects.link(rig)
bpy.context.view_layer.objects.active=rig;rig.select_set(True);bpy.ops.object.mode_set(mode='EDIT')
for name,a,b,parent,*_ in bones:
    joint=arm.edit_bones.new(name);joint.head=a;joint.tail=b
    if parent:joint.parent=arm.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
for name,*_ in bones:
    group=obj.vertex_groups.new(name=name);group.add([i for i,owner in enumerate(owners) if owner==name],1,'REPLACE')
obj.parent=rig;obj.modifiers.new('Exoskeleton','ARMATURE').object=rig
for frame in range(1,34,2):
    t=(frame-1)*math.tau/32
    for name,a,b,parent,axis,swing,phase in bones[1:]:
        joint=rig.pose.bones[name]
        local=arm.bones[name].matrix_local.to_quaternion().inverted()@axis
        joint.rotation_quaternion=Quaternion(local,math.radians(swing)*math.sin(t+phase))
        joint.keyframe_insert(data_path='rotation_quaternion',frame=frame)
rig.animation_data.action.name='AN_ShoreCrab';scene.frame_set(1);obj.select_set(True)
bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(out/'ShoreCrab.blend'))
bpy.ops.export_scene.fbx(filepath=str(out/'SK_ShoreCrab.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',add_leaf_bones=False,bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,colors_type='SRGB')
print('TIDE_SHORE_CRAB',len(v),len(f),len(bones))

