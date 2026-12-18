import unreal as u
from pathlib import Path
root=Path(__file__).parent/'PBR'
folder='/Game/FirstLight'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
assets={}
for path in sorted(root.glob('*.jpg')):
    if path.name.endswith('preview.jpg'):continue
    key=path.stem
    dest='T_'+key
    if u.EditorAssetLibrary.does_asset_exist(folder+'/'+dest):
        assets[key]=u.load_asset(folder+'/'+dest)
        continue
    task=u.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=folder,destination_name=dest,automated=True,replace_existing=True,save=True).items():task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    tex=u.load_asset(task.get_editor_property('imported_object_paths')[0])
    if key.endswith('dx') or key.endswith('arm'):
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if key.endswith('dx') else u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property('srgb',False)
        u.EditorAssetLibrary.save_loaded_asset(tex,False)
    assets[key]=tex
for name in ['Hull','Deck','Alloy','Snow','Glacier','Glow','Sky']:
    target=folder+'/MF_'+name
    if u.EditorAssetLibrary.does_asset_exist(target):continue
    mat=tools.create_asset('MF_'+name,folder,u.Material,u.MaterialFactoryNew())
    if not mat:raise RuntimeError(target)
    def node(cls,x,y,**attrs):
        n=lib.create_material_expression(mat,cls,x,y)
        for k,v in attrs.items():n.set_editor_property(k,v)
        return n
    def link(a,b,p='',out=''):
        assert lib.connect_material_expressions(a,out,b,p),(name,p,out)
    def prop(a,p,o=''):
        assert lib.connect_material_property(a,o,getattr(u.MaterialProperty,'MP_'+p)),(name,p)
    def vec(k,col,y):return node(u.MaterialExpressionVectorParameter,-970,y,parameter_name=k,default_value=u.LinearColor(*col))
    def product(a,b,y,out=''):
        m=node(u.MaterialExpressionMultiply,-310,y)
        link(a,m,'A',out);link(b,m,'B')
        return m
    if name in ('Glow','Sky'):
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property('two_sided',True)
        prop(vec('Color',(1,1,1,1),0) if name=='Glow' else node(u.MaterialExpressionVertexColor,-420,0),'EMISSIVE_COLOR')
    else:
        snow=name in ('Snow','Glacier')
        prefix='snow_03' if snow else 'metal_plate_02'
        uv=node(u.MaterialExpressionTextureCoordinate,-1300,0)
        mask=node(u.MaterialExpressionComponentMask,-810,180,r=True,g=True,b=False,a=False)
        link(vec('Tile',(1,1,1,1),200),mask)
        coord=node(u.MaterialExpressionMultiply,-720,0)
        link(uv,coord,'A');link(mask,coord,'B')
        def sample(tex,y,kind='COLOR'):
            t=node(u.MaterialExpressionTextureSample,-570,y,texture=tex,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
            link(coord,t,'UVs')
            return t
        base=sample(assets[prefix+'_Diffuse'] if snow or name=='Alloy' else u.load_asset(folder+'/T_'+name),-400)
        tint=(.78,.94,1.1,1) if snow else (1,1,1,1)
        color=product(base,vec('Color',tint,-330),-350,'RGB')
        if name=='Glacier':
            maskV=node(u.MaterialExpressionVertexColor,-680,-950)
            rock=sample(u.load_asset(folder+'/T_Basalt'),-790)
            blend=node(u.MaterialExpressionLinearInterpolate,-150,-630)
            link(color,blend,'A');link(rock,blend,'B','RGB');link(maskV,blend,'Alpha','R')
            color=blend
            prop(product(maskV,vec('Haze',(.22,.39,.64,1),-1210),-310,'G'),'EMISSIVE_COLOR')
        prop(color,'BASE_COLOR')
        normal=sample(assets[prefix+'_nor_dx'],0,'NORMAL')
        prop(normal,'NORMAL','RGB')
        arm=sample(assets[prefix+'_arm'],370,'MASKS')
        prop(arm,'AMBIENT_OCCLUSION','R')
        scalar=lambda key,v,y:node(u.MaterialExpressionScalarParameter,-610,y,parameter_name=key,default_value=v)
        if not snow:prop(product(arm,scalar('Metal',.68,730),510,'B'),'METALLIC')
        rough=product(arm,scalar('Rough',.76 if not snow else .92,930),300,'G')
        prop(rough,'ROUGHNESS')
    lib.recompile_material(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    u.log('PP_PBR_OK '+name)





