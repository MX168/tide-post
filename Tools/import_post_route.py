"""Import the two skinned route animals and fasten the seven-post tallies to existing furniture."""
from pathlib import Path
import json, math, runpy, unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art=root/'Art/PostRoute'
species=list(json.loads((art/'provenance.json').read_text('utf8')))
def build(script,**settings):
    runpy.run_path(str(root/'Tools'/script),init_globals=settings)
build('import_tripo.py',prepared_dir=art/'Prepared',only_species=species)
build('import_reef_life.py',only_species=species)
build('install_downlight.py',reef_receivers_only=True,reef_selected=species)
build('finish_reef_surfaces.py',only_species=species)
build('finish_post_marks.py')
build('garden_lods.py',only_species=species,species_art=art)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert level.load_level('/Game/TidePost/Harbour')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
existing={a.get_actor_label():a for a in actors.get_all_level_actors() if a.actor_has_tag('PostRouteWaymark')}
load=u.EditorAssetLibrary.load_asset
cube=load('/Engine/BasicShapes/Cube')
brass=load('/Game/TidePost/WreckCase/M_SoundingBrass')
band=load('/Game/TidePost/WreckCase/M_PatinatedBand')
co,si=math.cos(math.radians(-76)),math.sin(math.radians(-76))
def piece(label,x,y,z,dims,material,group):
    p=u.Vector(1550+x*co-y*si,-920+x*si+y*co,z)
    a=existing.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor,p,u.Rotator(yaw=-76))
    a.set_actor_label(label);a.set_folder_path('Tide Post/Seven post route')
    a.tags=['PostRouteWaymark','PostRouteMark'+str(group)]
    a.set_actor_location(p,False,True);a.set_actor_rotation(u.Rotator(yaw=-76),False)
    a.set_actor_scale3d(u.Vector(*(cm/100 for cm in dims)))
    c=a.static_mesh_component;c.set_static_mesh(cube);c.set_material(0,material)
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
for n,x,y,z in [(1,-168,-151,82.0),(2,597,-105,221.5)]:
    prefix='Seven post tally '+str(n)
    piece(prefix,x,y,z,(16,10,.75),band,n)
    for i in range(n):
        piece(prefix+' brass '+str(i+1),x+(i-(n-1)/2)*3.6,y,z+.58,(1.3,6.7,.55),brass,n)
# The third marker sits to the side of the seals on the closed chest, below its hinge.
piece('Seven post tally 3',721.8,110,43,(.8,13,8),band,3)
for i in range(3):
    piece('Seven post tally 3 brass '+str(i+1),721.25,110+(i-1)*3.1,43,(.55,1.15,5.5),brass,3)
assert level.save_current_level()
u.log('TIDE_SEVEN_POST_IMPORTED')
