"""Fit a smooth bell, oral arms, marginal tentacles and gonads to each existing animated rig."""
import bpy,math,sys
from pathlib import Path
from mathutils import Vector,Matrix
from mathutils.kdtree import KDTree

root=Path(sys.argv[sys.argv.index('--')+1])
for name in ('EchoBell','MoonJelly'):
    bpy.ops.wm.open_mainfile(filepath=str(root/'Art/Life'/name/(name+'.blend')))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    orig=max((o for o in bpy.context.scene.objects if o.type=='MESH'),key=lambda o:len(o.data.vertices))
    old=[orig.matrix_world@v.co for v in orig.data.vertices]
    low=Vector(tuple(min(p[i] for p in old) for i in range(3)))
    high=Vector(tuple(max(p[i] for p in old) for i in range(3)))
    mid=(high+low)*.5;half=(high-low)*.5
    points=[];uvs=[];faces=[]
    def vert(a,b,c,u,v):
        points.append((mid.x+half.x*a,mid.y+half.y*b,mid.z+half.z*c))
        uvs.append((u,v))
        return len(points)-1
    def grid(rows):
        for first,second in zip(rows,rows[1:]):
            for i in range(len(first)-1):
                faces.append((first[i],first[i+1],second[i+1],second[i]))
    moon=name=='MoonJelly'
    rows=[]
    # A single continuous translucent lamina; layered opaque triangles would hide the gonads.
    for j in range(25):
        t=j/24;theta=.012+t*1.70
        row=[]
        for i in range(97):
            u=i/96;a=u*2*math.pi
            r=math.sin(theta)*(.965+.023*math.cos(8*a)*t**3+.016*math.cos(16*a)*t**5)
            z=.29+.69*math.cos(theta)+.023*math.sin(16*a+.3)*t**6
            row.append(vert(r*math.cos(a),r*math.sin(a),z,u,.024+.438*t))
        rows.append(row)
    grid(rows)
    for j in range(4):
        ph=j*math.pi/2+.29
        rows=[]
        for k in range(31):
            v=k/30;z=.38-1.36*v+.045*math.sin(v*4+j)*v
            a=ph+.55*math.sin(4*v+j*.4)+1.1*v
            rad=.18+.25*v+.10*math.sin(v*8+j)
            width=.13*(.30+math.sin(math.pi*(.10+.86*v)))*(1-.65*v*v)
            row=[]
            for l in range(9):
                x=(l-4)/4
                s=rad+.035*math.sin(20*v+x*2+j)*(abs(x)**1.5+.13)
                y=x*width*(1+.30*math.sin(30*v+j))
                row.append(vert(s*math.cos(a)-y*math.sin(a),s*math.sin(a)+y*math.cos(a),z+.032*math.cos(26*v+x*4)*abs(x),(x+1)*.5,.51+.265*v))
            rows.append(row)
        grid(rows)
    def tube(line,widths,band,wraps):
        ring=[]
        for k,pos in enumerate(line):
            direction=(Vector(line[min(k+1,len(line)-1)])-Vector(line[max(0,k-1)])).normalized()
            side=direction.cross(Vector((0,1,0))).normalized()
            if side.length<.01:side=direction.cross(Vector((1,0,0))).normalized()
            across=side.cross(direction).normalized()
            row=[]
            for j in range(wraps+1):
                angle=j*2*math.pi/wraps
                v=Vector(pos)+widths[k]*(side*math.cos(angle)+across*math.sin(angle))
                row.append(vert(*v,j/wraps,band[0]+(band[1]-band[0])*k/(len(line)-1)))
            ring.append(row)
        grid(ring)
    for j in range(4):
        ph=(j+.5)*math.pi/2;line=[];rr=[]
        for i in range(31):
            t=i/30;h=.40+5.46*t
            x=.32+.17*math.cos(h);y=.145*math.sin(h)
            line.append((x*math.cos(ph)-y*math.sin(ph),x*math.sin(ph)+y*math.cos(ph),.55+.075*math.cos(h)))
            rr.append(.039*(.33+.67*math.sin(math.pi*t)**.43))
        tube(line,rr,(.819,.93),9)
    count=32 if moon else 20
    for j in range(count):
        a=2*math.pi*j/count;line=[];rr=[]
        for k in range(12):
            u=k/11;turn=a+.075*math.sin(4*u+a*2)*u
            rad=.955-.18*u+.035*math.sin(7*u+a)
            z=.185-.40*u*(.67+.31*math.sin(j*2.4))+.017*math.sin(16*a)
            line.append((rad*math.cos(turn),rad*math.sin(turn),z));rr.append((.011 if moon else .014)*(1-.92*u))
        tube(line,rr,(.942,.99),5)
    # Close the crown and attach weights interpolated from the source animal at rest.
    center=vert(0,0,.983,.5,.024)
    for i in range(96):faces.append((center,i+1,i))
    mesh=bpy.data.meshes.new('Tissue_'+name);mesh.from_pydata(points,[],faces);mesh.update()
    uv=mesh.uv_layers.new(name='TissueAtlas')
    for l in mesh.loops:uv.data[l.index].uv=uvs[l.vertex_index]
    for f in mesh.polygons:f.use_smooth=True
    obj=bpy.data.objects.new('Tissue_'+name,mesh);bpy.context.collection.objects.link(obj)
    obj.data.materials.append(bpy.data.materials.new('Gel'))
    obj.parent=rig;obj.matrix_world=Matrix.Identity(4)
    groups={g.index:obj.vertex_groups.new(name=g.name) for g in orig.vertex_groups}
    tree=KDTree(len(old))
    for i,pt in enumerate(old):tree.insert(pt,i)
    tree.balance()
    for i,pt in enumerate(points):
        result={}
        for _,idx,dist in tree.find_n(Vector(pt),5):
            for g in orig.data.vertices[idx].groups:
                result[g.group]=result.get(g.group,0)+g.weight/max(dist,.0001)**2
        chosen=sorted(result.items(),key=lambda a:a[1],reverse=True)[:4]
        total=sum(v for _,v in chosen)
        for group,influence in chosen:groups[group].add([i],influence/total,'REPLACE')
    mod=obj.modifiers.new('Existing swim rig','ARMATURE');mod.object=rig
    bpy.data.objects.remove(orig,do_unlink=True)
    out=root/'Art/OuterSea'/name;out.mkdir(parents=True,exist_ok=True)
    bpy.context.scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')))
    bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=.01
    mesh.transform(Matrix.Scale(100,4));rig.data.transform(Matrix.Scale(100,4))
    bpy.context.view_layer.update();bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True);rig.select_set(True);bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.fbx(filepath=str(out/('SK_'+name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',mesh_smooth_type='FACE')
