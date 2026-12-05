import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Art/Life/Source'
root.mkdir(parents=True,exist_ok=True)
for name in ('SM_Fish01','SM_Fish02','SM_Starfish'):
    mesh=u.EditorAssetLibrary.load_asset('/Game/UnderwaterShip/Meshes/Environment/Creatures/'+name)
    task=u.AssetExportTask()
    task.object=mesh
    task.filename=str(root/(name+'.fbx'))
    task.automated=True
    task.prompt=False
    task.replace_identical=True
    task.exporter=u.StaticMeshExporterFBX()
    task.options=u.FbxExportOption()
    task.options.set_editor_property('collision',False)
    task.options.set_editor_property('level_of_detail',False)
    assert u.Exporter.run_asset_export_task(task)
    u.log('REEF_SOURCE '+str(mesh.get_bounding_box())+' '+str([s.material_interface.get_path_name() for s in mesh.static_materials]))
