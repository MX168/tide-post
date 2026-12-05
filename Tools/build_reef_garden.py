"""Add reef colonies on triangulated shelves with physically traceable footholds; all positions in cm."""
import math,random,json
from pathlib import Path
import unreal as u
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;level=u.get_editor_subsystem(u.LevelEditorSubsystem);editor=u.get_editor_subsystem(u.EditorActorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
folder='/Game/TidePost/ReefGarden';L.make_directory(folder)
rock=L.load_asset('/Game/TidePost/OuterReef/M_LaminatedLimestone');assert rock
for old in editor.get_all_level_actors():
    if old.actor_has_tag('TideGarden'):editor.destroy_actor(old)

def mesh(name,seed,tower):
    rng=random.Random(seed);v=[];uv=[];tri=[];top=[]
    phase=[rng.uniform(0,math.tau) for _ in range(5)]
    n=40
    levels=[(0,.91),(.18,1.03),(.24,.92),(.35,.94),(.39,1.03),(.46,.87),(.61,.79),(.66,.88),(.72,.77),(.86,.72),(.89,.81),(.96,.66),(1.,.52),(1.025,.27),(1.034,.015)]
    if tower:levels=[(0,1.02),(.14,.96),(.21,1.),(.24,.76),(.35,.69),(.39,.78),(.43,.65),(.57,.61),(.63,.72),(.67,.56),(.77,.51),(.82,.55),(.9,.34),(.96,.26),(1.,.12),(1.02,.008)]
    for j,(h,rad) in enumerate(levels):
        for i in range(n+1):
            a=math.tau*i/n
            jag=1+.115*math.sin(3*a+phase[0])+.075*math.cos(5*a+phase[1]+.35*h)+.046*math.cos(9*a+phase[2]+.2*j)+.030*math.sin(13*a+phase[3])
            x=rad*jag*math.cos(a)+(.11 if tower else .034)*h*math.sin(phase[4])
            y=rad*jag*math.sin(a)+(.13 if tower else .024)*h*math.cos(phase[4])
            z=h+rad*(.031*math.cos(2*a+phase[0])+.020*math.sin(4*a+.24*j)+.022*math.cos(a+phase[2]))
            v.append((100*x,100*y,100*z));uv.append((i/n*4+ .16*h,h*3.2+rad*.38))
            if i and j:
                k=len(v)-1;q=n+1
                polys=[(k-q-1,k,k-q),(k-q-1,k-1,k)];tri.extend(polys)
                if j>=10:top.extend(polys)
    center=len(v);v.append((v[-1][0],v[-1][1],v[-1][2]));uv.append((1,1))
    for i in range(n):tri.append((len(levels)*(n+1)-n-1+i,center,len(levels)*(n+1)-n+i))
    dm=u.DynamicMesh();buf=u.GeometryScriptSimpleMeshBuffers(vertices=[u.Vector(*p) for p in v],triangles=[u.IntVector(*p) for p in tri],uv0=[u.Vector2D(*p) for p in uv])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf,0,False);path=folder+'/SM_'+name
    if L.does_asset_exist(path):
        sm=L.load_asset(path)
        u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,sm,u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
    else:
        opt=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_recompute_tangents=True,enable_collision=True,collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,opt)
    sm.set_material(0,rock);sm.get_editor_property('body_setup').set_editor_property('double_sided_geometry',True);assert L.save_loaded_asset(sm,False)
    def height(x,y):
        for ai,bi,ci in reversed(top):
            a,b,c=v[ai],v[bi],v[ci];det=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
            if abs(det)<1e-7:continue
            g=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/det
            t=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/det
            if min(g,t,1-g-t)>=-1e-5:return (g*a[2]+t*b[2]+(1-g-t)*c[2])/100
        raise ValueError((name,x,y))
    return sm,height

def put(label,sm,point,scale,yaw,tags,solid):
    a=editor.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*point),u.Rotator(yaw=yaw))
    a.set_actor_label(label);a.set_folder_path('Tide Post/Living reefs');a.tags=['TideGarden']+tags
    c=a.static_mesh_component;c.set_static_mesh(sm);a.set_actor_scale3d(u.Vector(*scale))
    c.set_collision_profile_name('TideReefSolid' if solid else 'NoCollision');c.set_editor_property('generate_overlap_events',False)
    return a
shelves=[mesh('ReefShelf'+str(i+1),91+i*7,False) for i in range(3)]
spires=[mesh('KarstPillar'+str(i+1),213+i*9,True)[0] for i in range(3)]
# All major outcrops sit to the side of the wreck route or on the shoulders of the arch.
sites=[(752,-413,-151,87,68,170),(851,-158,-150,88,65,151),(351,262,-151,71,59,157),
       (238,666,-105,91,76,176),(838,1170,-122,105,76,231),(246,1460,-83,96,72,191),(898,1570,-124,82,72,157)]
species=['ScarletFan','CarnationCoral','TableCoral']
corals={n:L.load_asset('/Game/TidePost/Tripo/'+n+'/SM_TP_'+n) for n in species}
for n,sm in corals.items():
    sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    assert L.save_loaded_asset(sm,False)
report=[]
for i,(x,y,z,sx,sy,sz) in enumerate(sites):
    sm,roof=shelves[i%3];base=(x,y,z);salt='GardenSite'+str(i)
    put('Tide garden ledge '+str(i+1),sm,base,(sx/100,sy/100,sz/100),0,['GardenSubstrate',salt],True)
    placements=[(.22,.22,(i+0)%3,1.06),(-.17,.43,(i+1)%3,.58),(.42,-.13,(i+2)%3,.47),(-.48,.27,(i+1)%3,.32),(.07,-.46,(i+1)%3,.34)]
    for j,(dx,dy,choice,size) in enumerate(placements):
        n=species[choice];p=(x+sx*dx,y+sy*dy,z+sz*roof(100*dx,100*dy)-1.6*size)
        a=put('Living reef '+str(i+1)+'.'+str(j+1)+' '+n,corals[n],p,(size,size,size),(56+i*21+j*23 if n=='ScarletFan' else -32+i*31+j*57)%180,['GardenColony',n,salt],n=='TableCoral')
        if n!='TableCoral':a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY)
        report.append(dict(site=i,species=n,location=p,scale=size))
for i,(x,y,z,rx,ry,h) in enumerate([(-700,680,-220,210,250,680),(-455,1480,-220,165,165,505),(-650,2080,-230,260,225,820),
    (1310,1860,-230,185,198,590),(1550,2340,-235,235,230,805),(820,2780,-235,187,170,540),
    (2150,595,-210,230,195,675),(2500,1110,-225,265,220,880),(2910,-1850,-233,240,215,790),(2510,-2130,-225,171,195,630)]):
    put('Distant reef pinnacle '+str(i+1),spires[i%3],(x,y,z),(rx/100,ry/100,h/100),i*53,['GardenSubstrate','GardenBackdrop'],True)
assert level.save_current_level()
(r/'Art/ReefGarden/placement.json').write_text(json.dumps(report,indent=1),'utf8')
u.log('GARDEN_PLACED shelves='+str(len(sites))+' colonies='+str(len(report)))
