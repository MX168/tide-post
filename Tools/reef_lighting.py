import unreal as u, math, json, random
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
base='/Game/TidePost/Surfaces';paths=json.loads((root/'Art/EnvironmentPaths.json').read_text('utf8'))
level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
for old in actors.get_all_level_actors():
    if 'TideReef' in list(map(str,old.tags)):actors.destroy_actor(old)
def spawn(cls,xyz,rot,label):
    a=actors.spawn_actor_from_class(cls,u.Vector(*xyz),rot);a.tags=['TideReef'];a.set_actor_label(label);a.set_folder_path('Tide Post/Reef light');return a
def fit(n,x,y,z,size,yaw):
    mesh=L.load_asset(paths[n]);bb=mesh.get_bounding_box();v=bb.max-bb.min;s=size/max(v.x,v.y,v.z)
    c=(bb.min+bb.max)*.5;theta=math.radians(yaw);dx=s*(c.x*math.cos(theta)-c.y*math.sin(theta));dy=s*(c.x*math.sin(theta)+c.y*math.cos(theta))
    a=spawn(u.StaticMeshActor,(x-dx,y-dy,z-bb.min.z*s),u.Rotator(yaw=yaw),n+' shelf');a.static_mesh_component.set_static_mesh(mesh);a.set_actor_scale3d(u.Vector(s,s,s));a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
for parts in [('SM_Rock02',820,466,-147,320,46),('SM_Coral_Elkhorn',814,462,-55,205,20),('SM_Coral_Finger',843,503,-59,127,-40),('SM_Coral_Tube',820,400,-105,71,12),('SM_Rock03',675,-435,-156,264,-32),('SM_Coral_Pocillopora',669,-452,-65,149,32),('SM_Coral_Elkhorn',727,-493,-93,93,52),('SM_Rock04',1398,153,-155,315,40),('SM_Coral_Finger',1392,149,-64,158,18)]:fit(*parts)
light=spawn(u.SpotLight,(502,230,575),u.Rotator(pitch=-61,yaw=29),'Refracted surface light')
c=light.spot_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_intensity(3500);c.set_attenuation_radius(1500);c.set_inner_cone_angle(23);c.set_outer_cone_angle(42);c.set_light_color(u.LinearColor(.65,.94,1,1));c.set_cast_shadows(True)
caustic=L.load_asset('/Game/UnderwaterShip/Materials/Light_Mat/MI_Caustics');assert caustic;c.set_light_function_material(caustic)
name='M_MarineSnow';m=L.load_asset(base+'/'+name) if L.does_asset_exist(base+'/'+name) else tools.create_asset(name,base,u.Material,u.MaterialFactoryNew())
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE);m.set_editor_property('two_sided',True)
E.delete_all_material_expressions(m)
def node(n,x,y,**props):
    a=E.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y)
    for k,v in props.items():a.set_editor_property(k,v)
    return a
uv=node('TextureCoordinate',-890,0);ctr=node('Constant2Vector',-890,180,r=.5,g=.5)
d=node('Distance',-650,0);E.connect_material_expressions(uv,'',d,'A');E.connect_material_expressions(ctr,'',d,'B')
mul=node('Multiply',-460,0,const_b=2.0);E.connect_material_expressions(d,'',mul,'A')
inv=node('OneMinus',-290,0);E.connect_material_expressions(mul,'',inv,'Input')
opacity=node('Saturate',-100,0);E.connect_material_expressions(inv,'',opacity,'Input')
E.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
col=node('Constant3Vector',-290,200,constant=u.LinearColor(.085,.17,.18,1));E.connect_material_property(col,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
time=node('Time',-830,550);sin=node('Sine',-600,550,period=12);E.connect_material_expressions(time,'',sin,'Input')
offset=node('Constant3Vector',-600,730,constant=u.LinearColor(1.3,1.7,2.5,1));sway=node('Multiply',-270,550);E.connect_material_expressions(sin,'',sway,'A');E.connect_material_expressions(offset,'',sway,'B');E.connect_material_property(sway,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
assert L.save_loaded_asset(m,False)
n='SM_MarineSnow';p='/Game/TidePost/Meshes/'+n
if L.does_asset_exist(p):snow=L.load_asset(p)
else:
    rng=random.Random(114);v=[];t=[];uvs=[]
    for i in range(920):
        x=rng.uniform(150,1640);y=rng.uniform(-1250,1250);z=rng.uniform(-95,920);r=rng.uniform(.28,1.1)
        j=len(v);v.extend([u.Vector(x,y-r,z-r),u.Vector(x,y+r,z-r),u.Vector(x,y+r,z+r),u.Vector(x,y-r,z+r)]);t.extend([u.IntVector(j,j+1,j+2),u.IntVector(j,j+2,j+3)]);uvs.extend([u.Vector2D(0,0),u.Vector2D(1,0),u.Vector2D(1,1),u.Vector2D(0,1)])
    dm=u.DynamicMesh();u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,u.GeometryScriptSimpleMeshBuffers(vertices=v,uv0=uvs,triangles=t),0,False)
    snow,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,p,u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=True,enable_collision=False));assert snow
snow.set_material(0,m);assert L.save_loaded_asset(snow,False)
a=spawn(u.StaticMeshActor,(0,0,0),u.Rotator(),'Suspended marine snow');a.static_mesh_component.set_static_mesh(snow);a.static_mesh_component.set_cast_shadow(False)
assert level.save_current_level()
u.log('TIDE_REEF_FINISHED')

