"""Author editable camera transformations and camera cuts, with three 5-second shots per film at 24 fps."""
import unreal as u, math
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
L=u.EditorAssetLibrary; lev=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert lev.load_level('/Game/TidePost/Harbour')
tools=u.AssetToolsHelpers.get_asset_tools()
def ship(x,y,z):
 a=math.radians(-76);return (1550+x*math.cos(a)-y*math.sin(a),-920+x*math.sin(a)+y*math.cos(a),z)
wide=((172,45,245),(413,-95,228),(1540,-1040,144))
desk=(ship(-100,-112,131),ship(-131,-115,119),ship(-205,-170,84))
fish=((61,-110,120),(105,-67,125),(239,67,143))
tower=((860,133,225),(1040,280,247),(2000,810,528))
letters=((46,-113,136),(69,-99,134),(141,31,156))
grey=((149,380,64),(180,359,55),(212,339,50))
programs={'Opening':[wide,desk,fish],'Delivered':[tower,letters,fish],'Unsent':[tower,letters,grey]}
for title,cuts in programs.items():
 name='LS_'+title;path='/Game/TidePost/Cinema/'+name;seq=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,'/Game/TidePost/Cinema',u.LevelSequence,u.LevelSequenceFactoryNew())
 cameraLabel='Tide film '+title
 camera=next((x for x in actors.get_all_level_actors() if x.get_actor_label()==cameraLabel),None)
 if not camera:camera=actors.spawn_actor_from_class(u.CineCameraActor,u.Vector(*cuts[0][0]),u.Rotator())
 camera.set_actor_label(cameraLabel);camera.tags=['Film'+title];camera.set_folder_path('Tide Post/Cinema')
 for b in seq.get_bindings():b.remove()
 for track in seq.get_tracks():seq.remove_track(track)
 seq.set_display_rate(u.FrameRate(24,1));seq.set_playback_start(0);seq.set_playback_end(360)
 binding=seq.add_possessable(camera);track=binding.add_track(u.MovieScene3DTransformTrack);sec=track.add_section();sec.set_range(0,360)
 channels=sec.get_all_channels()
 opts=u.MovieSceneKeyInterpolation.LINEAR
 for shot,(start,end,look) in enumerate(cuts):
    for frame,point in [(shot*120,start),(shot*120+119,end)]:
        aim=u.MathLibrary.find_look_at_rotation(u.Vector(*point),u.Vector(*look))
        for ch,v in zip(channels[:9],[*point,aim.roll,aim.pitch,aim.yaw,1,1,1]):ch.add_key(u.FrameNumber(frame),float(v),interpolation=opts)
 cc=seq.add_track(u.MovieSceneCameraCutTrack);sect=cc.add_section();sect.set_range(0,360);bid=u.MovieSceneObjectBindingID();bid.set_editor_property('guid',binding.get_id());sect.set_camera_binding_id(bid)
 assert L.save_loaded_asset(seq,False)
assert lev.save_current_level()
u.log('TIDE_SEQUENCER_READY')
