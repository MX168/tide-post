"""Import the generated originals, bind their authored animations, and build native skeletal LODs."""
from pathlib import Path
import json,runpy,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));art=root/'Art/Pelagic'
species=list(json.loads((art/'provenance.json').read_text('utf8')))
def build(script,**settings):
    runpy.run_path(str(root/'Tools'/script),init_globals=settings)
build('import_tripo.py',prepared_dir=art/'Prepared',only_species=species)
build('import_reef_life.py',only_species=species)
build('install_downlight.py',reef_receivers_only=True,reef_selected=species)
build('finish_reef_surfaces.py',only_species=species)
L=u.EditorAssetLibrary;E=u.MaterialEditingLibrary
m=L.load_asset('/Game/TidePost/Tripo/MoonJelly/M_TP_MoonJelly')
m.set_editor_property('two_sided',True);m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
f=E.create_material_expression(m,u.MaterialExpressionFresnel,100,460);f.set_editor_property('exponent',1.8);f.set_editor_property('base_reflect_fraction',.39)
assert E.connect_material_property(f,'',u.MaterialProperty.MP_OPACITY)
assert L.save_loaded_asset(m,False)
build('garden_lods.py',only_species=species,species_art=art)
u.log('TIDE_OCEAN_IMPORTED '+str(species))