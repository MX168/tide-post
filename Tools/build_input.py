import unreal as u
base='/Game/TidePost/Input'
lib=u.EditorAssetLibrary;lib.make_directory(base);tools=u.AssetToolsHelpers.get_asset_tools()
def asset(name,cls,factory):
    return lib.load_asset(base+'/'+name) if lib.does_asset_exist(base+'/'+name) else tools.create_asset(name,base,cls,factory())
im=asset('IMC_Observer',u.InputMappingContext,u.InputMappingContext_Factory)
im.unmap_all()
for name,keys in {'Light':['PICO_Right_Trigger_Click'],'Grip':['PICO_Right_Grip_Click'],'Stamp':['PICO_Right_A_Click'],'Station':['PICO_Right_B_Click'],'Page':['PICO_Left_X_Click'],'Offer':['PICO_Left_Y_Click'],'SwimForward':['PICO_Left_Thumbstick_Y'],'SwimRight':['PICO_Left_Thumbstick_X'],'Sprint':['PICO_Left_Trigger_Click'],'Comfort':['PICO_Left_Grip_Click'],'Turn':['PICO_Right_Thumbstick_X'],'Size':['PICO_Left_Thumbstick_Click'],'Poem':['PICO_Right_Thumbstick_Click']}.items():
    act=asset('IA_'+name,u.InputAction,u.InputAction_Factory)
    if name in ('Turn','SwimForward','SwimRight'):act.set_editor_property('value_type',u.InputActionValueType.AXIS1D)
    touch=keys[0].replace('PICO_','OculusTouch_')
    index=keys[0].replace('PICO_','ValveIndex_').replace('Left_X_Click','Left_A_Click').replace('Left_Y_Click','Left_B_Click').replace('Grip_Click','Grip_Force')
    for name_key in keys+[touch,index]:
        key=u.Key();key.import_text("(KeyName="+name_key+")");im.map_key(act,key)
    lib.save_loaded_asset(act,False)
lib.save_loaded_asset(im,False)





