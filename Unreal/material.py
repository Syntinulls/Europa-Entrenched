"""Run by the UE Python commandlet before cooking."""
import unreal as u
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
if not u.EditorAssetLibrary.does_asset_exist('/Game/Surface/M_Dive'):
    m=tools.create_asset('M_Dive','/Game/Surface',u.Material,u.MaterialFactoryNew())
    m.set_editor_property('two_sided',True)
    for i,(key,prop,color) in enumerate([
        ('Tint','MP_BASE_COLOR',True),('Glow','MP_EMISSIVE_COLOR',True),
        ('Metal','MP_METALLIC',False),('Finish','MP_ROUGHNESS',False)]):
        node=lib.create_material_expression(m,u.MaterialExpressionVectorParameter if color else u.MaterialExpressionScalarParameter,-480,i*240)
        node.set_editor_property('parameter_name',key)
        if not lib.connect_material_property(node,'',getattr(u.MaterialProperty,prop)):
            raise RuntimeError(key)
    # The headless commandlet saves the graph. Shaders compile at cook time.
    if not u.EditorAssetLibrary.save_loaded_asset(m):
        raise RuntimeError('Material save failed')
