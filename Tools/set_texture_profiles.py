"""Finalize runtime texture settings once the imported texture assets exist on disk."""
import unreal as u
L=u.EditorAssetLibrary
for n in ('ProofCrab','EchoBell','ClockSnail','PaperRay','Stamp'):
    dst='/Game/TidePost/Tripo/'+n
    for k in ('BC','N','ORM'):
        t=L.load_asset(dst+'/T_'+n+'_'+k)
        t.set_editor_property('max_texture_size',512 if n=='Stamp' else 1024)
        t.set_editor_property('compression_settings',{'BC':u.TextureCompressionSettings.TC_DEFAULT,'N':u.TextureCompressionSettings.TC_NORMALMAP,'ORM':u.TextureCompressionSettings.TC_MASKS}[k])
        t.set_editor_property('srgb',k=='BC')
        if k=='N':t.set_editor_property('flip_green_channel',True)
        assert L.save_loaded_asset(t,False)
        u.log('TIDE_TEXTURE '+t.get_name()+' '+str(t.get_editor_property('compression_settings'))+' '+str(t.get_editor_property('max_texture_size')))
    m=L.load_asset(dst+'/M_TP_'+n)
    assert L.save_loaded_asset(m,False)

