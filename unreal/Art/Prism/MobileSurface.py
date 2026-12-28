"""Near and far snow materials for the command cameras. The walking archive
retains M_RiftSnow. All simulation positions are in centimetres."""
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
ref=here.parent/'RiftMaterials.py'
exec(compile(ref.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(ref),'exec'))
exec(compile((here/'Provenance.py').read_bytes(),'Provenance.py','exec'))
folder='/Game/Prism/'

def import_field(layer):
    name=here.parents[1]/'Saved/PrismIn/Footing'/('T_P7_'+layer+'.png')
    assert name.is_file(), 'Run Salvage.py and then Fracture.py'
    job=u.AssetImportTask()
    for k,v in dict(filename=str(name),destination_path=folder[:-1],automated=True,
                    replace_existing=True,replace_existing_settings=True,save=False).items():
        job.set_editor_property(k,v)
    tools.import_asset_tasks([job])
    item=job.get_objects()[0]
    assert item.get_name()=='T_P7_'+layer
    item.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    item.set_editor_property('srgb',False)
    for dim in ('address_x','address_y'):item.set_editor_property(dim,u.TextureAddress.TA_CLAMP)
    set_portable_source(item,name)
    assert api.save_loaded_asset(item,False)
    return item

stress=import_field('Shear')
basin=import_field('Rifts')

def shear(uv,wide=False):
    # X across bow, Y to starboard. The finite impact footprint has an
    # empty border. Convert wind-independent terrain UVs to metres.
    coords = ('return (float2(G)*float2(2.18,-2.18)+float2(384.,363.))/float2(768.,384.);' if wide else
              'return (float2(G)*float2(2.18,-2.18)+float2(108.,126.))/float2(352.,176.);')
    at=shader(coords,dict(G=uv))
    at.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT2)
    sample=node('TextureSample',-880,texture=basin if wide else stress,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    link(at,sample,'UVs')
    return sample

def build(near):
    global folder
    folder='/Game/Prism/'
    create('M_SurveyIce' if near else 'M_SurveyFar',False)
    m.set_editor_property('two_sided',False)
    uv=node('TextureCoordinate')
    field=shader(source('SurveyWind'),dict(Grid=uv))
    field.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT2)
    def scaled(x,y):
        return mul(field,node('Constant2Vector',r=x,g=y))
    coarse=scaled(.038,.029)
    medium=scaled(.21,.169)
    folder='/Game/FirstLight/'
    climate=node('VertexColor')
    params=dict(GridUV=uv,NormalWS=node('PixelNormalWS'),Climate=climate,Stress=shear(uv),Rifts=shear(uv,True),
        KeyVector=rgb('KeyVector',(.641,-.421,.41)),Daylight=scalar('Daylight',.386),
        Storm=scalar('Storm',.14),Powder=tex('snow_03_Diffuse',medium),
        Bank=tex('snow_03_Diffuse',coarse))
    if near:
        params.update(Sheet=(climate,'A'),Viewer=node('CameraVectorWS'),Stone=tex('Basalt',medium),
                      Bump=(tex('snow_03_nor_dx',field,'NORMAL'),'RGB'))
        for key in ('FootA','FootB','FootC'):
            params[key]=rgb(key,(3000.,3000.,1.))
    prop(shader(source('SurveyIce' if near else 'SurveyFar'),params),'EMISSIVE_COLOR')
    save()

def desktop():
    global folder
    folder='/Game/Prism/'
    create('M_LandingIce')
    folder='/Game/FirstLight/'
    uv=node('TextureCoordinate')
    coarse_uv=node('TextureCoordinate',u_tiling=.048,v_tiling=.048)
    drift=node('TextureCoordinate',u_tiling=.227,v_tiling=.129)
    clim=node('VertexColor')
    snow=tex('snow_03_Diffuse',uv)
    macro=tex('snow_03_Diffuse',coarse_uv)
    stone=tex('Basalt',node('TextureCoordinate',u_tiling=.317,v_tiling=.22))
    arm=tex('snow_03_arm',uv,'MASKS')
    dune=tex('snow_03_Diffuse',drift)
    mark=shear(uv)
    profile=shear(uv,True)
    lighting=dict(UV=uv,Fine=snow,Macro=macro,Bank=dune,Basalt=stone,
                  Map=clim,Stress=mark,Rifts=profile,KeyVector=rgb('KeyVector',(-.571,.211,.792)))
    for key in ('FootA','FootB','FootC'):
        lighting[key]=rgb(key,(3000.,3000.,1.))
    prop(shader(source('LandingIce'),lighting),'BASE_COLOR')
    normal=tex('snow_03_nor_dx',uv,'NORMAL')
    coarse=tex('snow_03_nor_dx',drift,'NORMAL')
    prop(shader('''
        float w=UV.y-.29*UV.x+2.4*Bank.g;
        float2 v=A.xy*.57+B.xy*.38+float2(-.013,.047)*cos(7.7*w);
        v*=1.-.61*Stress.r;
        return normalize(float3(v,1.));
        ''',dict(A=(normal,'RGB'),B=(coarse,'RGB'),UV=uv,Bank=macro,Stress=mark)),'NORMAL')
    prop((arm,'R'),'AMBIENT_OCCLUSION')
    rough=node('LinearInterpolate',-240)
    cracks=node('Max',-405)
    link((mark,'R'),cracks,'A')
    link((profile,'R'),cracks,'B')
    link((arm,'G'),rough,'A')
    link(scalar('Glaze',.246),rough,'B')
    link(cracks,rough,'Alpha')
    prop(rough,'ROUGHNESS')
    prop(mul((clim,'G'),rgb('Mist',(.09,.126,.177))),'EMISSIVE_COLOR')
    save()

def expedition():
    """Watch.rig and the three kits share one draw per rigid joint.

    UV0 = weave direction, UV1 = roughness and metal, UV2 = red and green.
    UV3 contains blue, then -2 for glass, -1 for cloth or the lamp output.
    """
    global folder
    folder='/Game/Prism/'
    create('M_Expedition')
    folder='/Game/FirstLight/'
    uv,finish,rg,trim=[node('TextureCoordinate',coordinate_index=k) for k in range(4)]
    for axis,target in [('r','ROUGHNESS'),('g','METALLIC')]:
        swizzle=node('ComponentMask',-252,r=axis=='r',g=axis=='g',b=False,a=False)
        link(finish,swizzle)
        prop(swizzle,target)
    dust=tex('snow_03_Diffuse',uv)
    prop(shader(source('Weave'),dict(UV=uv,TintRG=rg,TrimPair=trim,Dust=dust)),'BASE_COLOR')
    prop(shader(source('Helmet'),dict(Ray=node('ReflectionVectorWS'),Facing=node('Fresnel'),
                TintRG=rg,TrimPair=trim,Norm=node('PixelNormalWS'),SnowReturn=scalar('SnowReturn',.12))),'EMISSIVE_COLOR')
    save()

def district():
    """One shader for all non-luminous metal panels of a worksite.
    Reuse the near hull coating with exactly the same wear, roughness
    texture, surface maps and macroscale UV. No projected impostors.
    """
    global folder
    folder='/Game/Prism/'
    create('M_District')
    folder='/Game/FirstLight/'
    uv,finish,rg,trim=[node('TextureCoordinate',coordinate_index=k) for k in range(4)]
    # UV1 holds rough/metal. The hull and districts share HullCoat.ush.
    for axis,target,channel in [('r','ROUGHNESS','G'),('g','METALLIC','B')]:
        swizzle=node('ComponentMask',-252,r=axis=='r',g=axis=='g',b=False,a=False)
        link(finish,swizzle)
        if axis=='r':arm=tex('metal_plate_02_arm',uv,'MASKS')
        prop(mul((arm,channel),swizzle),target)
    pigment=shader('return float3(Warm,Cool.x);',dict(Warm=rg,Cool=trim))
    macro=tex('snow_03_Diffuse',node('TextureCoordinate',u_tiling=.21,v_tiling=.21))
    coating=(here.parent/'HullCoat.ush').read_text(encoding='utf-8-sig')
    prop(shader(coating,dict(Lacquer=tex('metal_plate_02_Diffuse',uv),Tint=pigment,
        AO=(arm,'R'),Climate=node('VertexColor'),Damaged=scalar('Exposure',0),Macro=macro)),'BASE_COLOR')
    prop((tex('metal_plate_02_nor_dx',uv,'NORMAL'),'RGB'),'NORMAL')
    prop((arm,'R'),'AMBIENT_OCCLUSION')
    save()

build(True)
build(False)
desktop()
expedition()
district()
u.log('PRISM_SURVEY_ICE_OK')
