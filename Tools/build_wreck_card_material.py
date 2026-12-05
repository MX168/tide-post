"""The diver's field slate is always legible, including when inspecting a page close to a bulkhead."""
import unreal as u
assets=u.EditorAssetLibrary
dest='/Game/TidePost/WreckCase/M_FieldNotesGlass'
assets.make_directory('/Game/TidePost/WreckCase')
mat=assets.load_asset(dest) if assets.does_asset_exist(dest) else assets.duplicate_asset('/Engine/EngineMaterials/Widget3DPassThrough',dest)
assert isinstance(mat,u.Material)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('disable_depth_test',True)
assert assets.save_loaded_asset(mat,False)
u.log('FIELD_NOTES_GLASS_READY')
