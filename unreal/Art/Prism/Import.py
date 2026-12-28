"""Author the Prism materials in the commandlet, never in the running game."""
import os
from pathlib import Path
import unreal as u
art=Path(__file__).resolve().parent
exec(compile((art/'Provenance.py').read_bytes(),'Provenance.py','exec'))
ref=art.parent/'RiftMaterials.py'
# The functions are from our own procedural material library. Do not reauthor 0.0.6 assets.
exec(compile(ref.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(ref),'exec'))
folder='/Game/Prism/'
base=art.parents[1]/'Saved'/'PrismIn'
if os.getenv('PP_SKIP_IMAGES')!='1':
    inputs=sorted(base.glob('T_P7_*'))
    if os.getenv('PP_HOME_ONLY')=='1':inputs=[base/'T_P7_Home.jpg']
    else:assert len(inputs)>=8
    for path in inputs:
        job=u.AssetImportTask()
        for k,v in dict(filename=str(path),destination_path=folder[:-1],automated=True,
            replace_existing=True,replace_existing_settings=True,save=False).items():job.set_editor_property(k,v)
        tools.import_asset_tasks([job])
        a=job.get_objects()[0]
        assert a.get_name()==path.stem
        a.set_editor_property('srgb',True)
        if path.stem.split('_')[-1] in ('Home','Engineer','Geology','Flight'):
            a.set_editor_property('never_stream',True)
            a.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7 if path.stem.endswith('Home') else u.TextureCompressionSettings.TC_EDITOR_ICON)
        set_portable_source(a,path)
        assert api.save_loaded_asset(a,False)
        u.log('PRISM MAP '+a.get_name())
if os.getenv('PP_HOME_ONLY')!='1':
    create('M_Stillwater')
    rgb8=rgb('Color',(.64,.66,.62))
    grain=scalar('Rough',.482)
    survey=scalar('LightSurvey',0)
    atlas=node('VertexColor')
    surface=shader(source('Laminate'),dict(Pigment=rgb8,Grain=grain,UV=node('TextureCoordinate'),
        Fill=survey,Irr=atlas),True)
    prop(mask(surface),'BASE_COLOR')
    prop(mask(surface,False),'ROUGHNESS')
    prop(scalar('Metal',.024),'METALLIC')
    prop(shader(source('Inspection'),dict(Norm=node('PixelNormalWS'),Eye=node('CameraVectorWS'),
        Pigment=rgb8,Grain=grain,LensSeal=scalar('LensSeal',0),Fill=survey,Irr=atlas,
        Pilot=rgb('Warming',(0,0,0)))),'EMISSIVE_COLOR')
    save()
    create('M_ReturnGlass',False,True)
    m.set_editor_property('two_sided',False)
    window=shader(source('ReturnGlass'),dict(Norm=node('PixelNormalWS'),Eye=node('CameraVectorWS')),True)
    prop(mask(window),'EMISSIVE_COLOR')
    prop(mask(window,False),'OPACITY')
    save()
if os.getenv('PP_HOME_ONLY')!='1' and os.getenv('PP_CABIN_ONLY')!='1':
    def bank(name):
        asset=u.load_asset(folder+'T_P7_'+name);assert asset
        return node('TextureObject',texture=asset,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    create('M_Vacuum',False)
    prop(shader(source('Space'),dict(EyeDir=node('CameraVectorWS'),Belt=bank('Stars'),
        Domain=scalar('Domain',0),LightLevel=scalar('LightLevel',1))),'EMISSIVE_COLOR')
    save()
    create('M_BlueMarble',False)
    m.set_editor_property('two_sided',False)
    prop(shader(source('BlueMarble'),dict(Norm=node('PixelNormalWS'),Viewer=node('CameraVectorWS'),
        Chart=bank('daymap'),Lamps=bank('nightmap'),Vapour=bank('clouds'),
        Spin=scalar('Spin',0),Eos=scalar('Eos',0))),'EMISSIVE_COLOR')
    save()
    create('M_Facet')
    m.set_editor_property('two_sided',True)
    p=rgb('Pigment',(.72,.791,.84));strength=scalar('LightLevel',1)
    prop(mul(p,strength),'BASE_COLOR')
    prop(scalar('Rough',.169),'ROUGHNESS');prop(scalar('Metal',.49),'METALLIC')
    prop(shader(source('ThinFilm'),dict(Norm=node('PixelNormalWS'),Eye=node('CameraVectorWS'),Clock=node('Time'),
        pigment=p,LightLevel=strength,Shift=scalar('Shift',.41),Radiance=scalar('Radiance',0))),'EMISSIVE_COLOR')
    save()
    create('M_Aurora',False)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    flux=shader(source('Flux'),dict(UV=node('TextureCoordinate'),Clock=node('Time'),Ribbon=scalar('Ribbon',0),
        Tint=rgb('Tint',(.083,.368,1.)),Gain=scalar('Gain',2.46)),True)
    prop(mask(flux),'EMISSIVE_COLOR');prop(mask(flux,False),'OPACITY')
    save()
u.log('PRISM_IMPORT_OK')
