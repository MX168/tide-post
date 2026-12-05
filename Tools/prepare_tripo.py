"""Normalize the five Tripo GLBs and retain their embedded PBR maps for UE import."""
import bpy,json,struct,sys
from pathlib import Path
from mathutils import Vector,Matrix
root=Path(sys.argv[sys.argv.index('--')+1])
specs=[('ProofCrab',.33,True),('EchoBell',.40,False),('ClockSnail',.14,True),('PaperRay',.35,False),('Stamp',.19,True),('Cuttlefish',.43,False),('SeaTurtle',.78,False)]
if (root/"WatchLedger.png").is_file():
    specs=[("WatchLedger",.45,True),("DispatchBag",.565,True),("PocketCompass",.18,True),("WritingDesk",1.02,True)]
if (root/'MailPacket.glb').is_file():
    specs=[('MailPacket',.204,True),('DispatchFolio',.195,True)]
if (root/'SaltAbbey.png').is_file():specs=[('SaltAbbey',19.6,True)]
garden=(root/'ScarletFan.png').is_file()
pelagic=(root/'HumpbackWhale.png').is_file() or (root/'BottlenoseDolphin.png').is_file()
post_route=(root/'BellLimpet.png').is_file()
if post_route or pelagic:
    sys.path.insert(0,str(root.parents[1]/'Tools'))
    if post_route:
        import post_route_skeleton as ocean
    else:
        import pelagic_skeleton as ocean
    specs=[(n,row[0],row[1]) for n,row in ocean.SPEC.items() if (root/(n+'.glb')).is_file()]
if garden:
    specs=[('ScarletFan',1.10,True),('CarnationCoral',.67,True),('TableCoral',1.12,True),
           ('ReefLionfish',.32,False),('LyretailAnthias',.16,False),('BlueNudibranch',.088,True),('SilverGlassfish',.115,False),('BlueGreenChromis',.14,False),('LongfinBannerfish',.24,False),('YellowtailScad',.36,False),('SpottedReefGoby',.125,True)]
for name,size,floor in specs:
    if len(sys.argv)>sys.argv.index('--')+2 and name not in sys.argv[sys.argv.index('--')+2:]:continue
    source=root/(name+'.glb');target=root/'Prepared'/name;target.mkdir(exist_ok=True,parents=True)
    data=source.read_bytes();n=struct.unpack_from('<I',data,12)[0];doc=json.loads(data[20:20+n]);blob=data[28+n:]
    pbr=doc['materials'][0]
    p=pbr['pbrMetallicRoughness']
    for label,index in [('BC',p['baseColorTexture']['index']),('ORM',p['metallicRoughnessTexture']['index']),('N',pbr['normalTexture']['index'])]:
        entry=doc['images'][doc['textures'][index]['source']];bv=doc['bufferViews'][entry['bufferView']]
        off=bv.get('byteOffset',0);ext='.png' if entry['mimeType']=='image/png' else '.jpg'
        (target/('T_'+name+'_'+label+ext)).write_bytes(blob[off:off+bv['byteLength']])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source))
    parts=[o for o in bpy.context.scene.objects if o.type=='MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:o.select_set(True)
    bpy.context.view_layer.objects.active=parts[0]
    if len(parts)>1:bpy.ops.object.join()
    o=bpy.context.object;wt=o.matrix_world.copy();o.parent=None;o.data.transform(wt);o.matrix_world=Matrix.Identity(4)
    if name in ('WatchLedger','DispatchBag','MailPacket','DispatchFolio'):
        # Single-view reconstructions can lean towards the studio camera. Level their principal plane.
        import numpy as np
        xyz=np.array([tuple(v.co) for v in o.data.vertices])
        _,axes=np.linalg.eigh(np.cov(xyz.T))
        up=axes[:,0];long_axis=axes[:,2]
        if up[2]<0:up=-up
        if name=='WatchLedger':
            image=next(n.image for mat in o.data.materials for n in mat.node_tree.nodes if n.type=='TEX_IMAGE' and n.image and n.image.colorspace_settings.name=='sRGB')
            pixels=np.empty(len(image.pixels),dtype=np.float32);image.pixels.foreach_get(pixels)
            pixels=pixels.reshape(image.size[1],image.size[0],4)
            uv=o.data.uv_layers.active.data
            bright=np.zeros(3)
            for face in o.data.polygons:
                u,v=uv[face.loop_start].uv
                rgb=pixels[int(v*image.size[1])%image.size[1],int(u*image.size[0])%image.size[0],:3]
                if min(rgb)>.25:bright+=np.array(face.normal)*face.area
            if np.dot(up,bright)<0:up=-up
        if np.dot(long_axis,[0,1,0])<0:long_axis=-long_axis
        o.data.transform(Matrix(np.stack([np.cross(long_axis,up),long_axis,up]).tolist()).to_4x4())
    if garden or pelagic or post_route:
        import numpy as np
        xyz=np.array([v.co[:] for v in o.data.vertices]); flat=xyz[:,:2]
        _,axes=np.linalg.eigh(np.cov(flat.T)); along=axes[:,-1]
        if along[np.abs(along).argmax()]<0:along=-along
        if name in ('ReefLionfish','LyretailAnthias','BlueNudibranch','SilverGlassfish','BlueGreenChromis','LongfinBannerfish','YellowtailScad','SpottedReefGoby'):along=-along
        rot=Matrix(((along[0],along[1],0),(-along[1],along[0],0),(0,0,1))).to_4x4()
        if pelagic or post_route:rot=Matrix(ocean.basis(name,xyz)).to_4x4()
        o.data.transform(rot)
        # Retain the Tripo UV seams and silhouette while budgeting skinned triangles per specimen.
        budgets={'ScarletFan':18000,'CarnationCoral':15500,'TableCoral':11500,'ReefLionfish':9600,'LyretailAnthias':4200,'BlueNudibranch':13500,'SilverGlassfish':3100,'BlueGreenChromis':4500,'LongfinBannerfish':7000,'YellowtailScad':4200,'SpottedReefGoby':6100}
        o.data.calc_loop_triangles()
        ratio=min(1.,(ocean.SPEC[name][2] if (pelagic or post_route) else budgets[name])/len(o.data.loop_triangles))
        if ratio<.999:
            mod=o.modifiers.new('Game silhouette','DECIMATE');mod.ratio=ratio
            bpy.context.view_layer.objects.active=o;bpy.ops.object.modifier_apply(modifier=mod.name)
    vs=[v.co for v in o.data.vertices];lo=Vector(tuple(min(v[i] for v in vs) for i in range(3)));hi=Vector(tuple(max(v[i] for v in vs) for i in range(3)))
    center=(lo+hi)*.5
    if floor:center.z=lo.z
    if garden and name in ('ScarletFan','CarnationCoral','TableCoral'):
        xyz=np.array([v[:] for v in vs]); base=xyz[xyz[:,2] < lo.z+(hi.z-lo.z)*.045]
        center.x,center.y=np.median(base[:,:2],axis=0)
    factor=size/max(hi-lo)
    o.data.transform(Matrix.Scale(factor,4) @ Matrix.Translation(-center))
    o.name='SM_TP_'+name;o.data.calc_loop_triangles()
    info={'source':source.name,'mesh':o.name,'triangles':len(o.data.loop_triangles),'Blender_dimensions_cm':[round(v*factor*100,2) for v in hi-lo],'pivot':'base' if floor else 'centre'}
    (target/'measurements.json').write_text(json.dumps(info,indent=2),encoding='utf8')
    bpy.ops.export_scene.fbx(filepath=str(target/(o.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP')
    print('NORMALIZED',name,info)

