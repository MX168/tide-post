"""Register the three authored cabin levels on Harbour for cooking and initial loading."""
import unreal as u
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);assert levels.load_level('/Game/TidePost/Harbour')
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
for name in ['MailDressing','ChartDressing','HoldDressing']:
 path='/Game/TidePost/Cabins/'+name
 level=u.GameplayStatics.get_streaming_level(world,name)
 if not level:level=u.EditorLevelUtils.add_level_to_world(world,path,u.LevelStreamingDynamic)
 assert level and u.GameplayStatics.get_streaming_level(world,name),name
 level.set_editor_property('initially_loaded',False);level.set_editor_property('initially_visible',False)
assert u.EditorLoadingAndSavingUtils.save_map(world,'/Game/TidePost/Harbour')
assert levels.load_level('/Game/TidePost/Harbour')
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert all(u.GameplayStatics.get_streaming_level(world,n) for n in ['MailDressing','ChartDressing','HoldDressing'])
u.log('TIDE_CABIN_REFERENCES_READY')