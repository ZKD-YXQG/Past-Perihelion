import unreal as u
from pathlib import Path
src=Path(__file__).parent
dst='/Game/FirstLight'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
if not assets.does_asset_exist(dst+'/T_JovianField'):
    job=u.AssetImportTask()
    for k,v in dict(filename=str(src/'T_JovianField.png'),destination_path=dst,automated=True,save=False).items():
        job.set_editor_property(k,v)
    tools.import_asset_tasks([job])
    tex=job.get_objects()[0]
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property('srgb',False)
    assets.save_loaded_asset(tex,False)
else:tex=u.load_asset(dst+'/T_JovianField')
if assets.does_asset_exist(dst+'/M_Jovian'):
    m=u.load_asset(dst+'/M_Jovian')
    shader=u.find_object(m,'MaterialExpressionCustom_0')
    assert shader, 'Expected existing orbital material node'
    shader.set_editor_property('code',(src/'Giant.ush').read_text())
else:
    m=tools.create_asset('M_Jovian',dst,u.Material,u.MaterialFactoryNew())
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('two_sided',True)
    def node(cls,x,y,**props):
        a=lib.create_material_expression(m,cls,x,y)
        for k,v in props.items():a.set_editor_property(k,v)
        return a
    def link(a,b,p=''):
        assert lib.connect_material_expressions(a,'',b,p),p
    inputs=[]
    for key in ['Texcoord','Clock','Weather']:
        i=u.CustomInput();i.set_editor_property('input_name',key);inputs.append(i)
    shader=node(u.MaterialExpressionCustom,-695,30,inputs=inputs,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,code=(src/'Giant.ush').read_text(),description='Jet streams and optical limb')
    link(node(u.MaterialExpressionTextureCoordinate,-1110,-100),shader,'Texcoord')
    link(node(u.MaterialExpressionTime,-1110,50),shader,'Clock')
    link(node(u.MaterialExpressionTextureObject,-1110,210,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS),shader,'Weather')
    for alpha in (True,False):
        mask=node(u.MaterialExpressionComponentMask,-330,210 if alpha else 0,r=not alpha,g=not alpha,b=not alpha,a=alpha)
        link(shader,mask)
        assert lib.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
assert assets.save_loaded_asset(m,False)
u.log('ORBIT_GIANT_OK')
