"""Author the Meridian materials in the editor (no marketplace content)."""
# SPDX-License-Identifier: MIT
import os,hashlib,json,shutil
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
data=here.parents[1]/'Saved'/'MeridianIn'
exec(compile((here.parent/'Prism'/'Provenance.py').read_bytes(),'Provenance.py','exec'))
ref=here.parent/'RiftMaterials.py'
exec(compile(ref.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(ref),'exec'))
folder='/Game/Prism/'
def image(path,kind):
    job=u.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=folder[:-1],automated=True,replace_existing=True,
            replace_existing_settings=True,save=False).items():job.set_editor_property(k,v)
    tools.import_asset_tasks([job]);asset,=job.get_objects()
    assert asset.get_name()==path.stem
    asset.set_editor_property('compression_settings',getattr(u.TextureCompressionSettings,'TC_'+('NORMALMAP' if kind=='NORMAL' else 'BC7')))
    asset.set_editor_property('srgb',kind=='COLOR')
    asset.set_editor_property('never_stream',True)
    set_portable_source(asset,path)
    assert api.save_loaded_asset(asset,False)
    u.log('M11 COAST '+asset.get_name())
if not os.getenv('PP_ONLY_SHADER'):
    data.mkdir(exist_ok=True,parents=True)
    for info in json.loads((here/'Samples'/'sources.json').read_text('utf-8')):
        src=here/'Samples'/info['file']
        assert hashlib.sha256(src.read_bytes()).hexdigest()==info['sha256']
        if 'meters' not in info:continue
        family={'rocks':'Rock','grass':'Grass','coast':'Sand'}[src.name.split('_')[0]]
        normal='nor_dx' in src.name
        dest=data/('T_M11_'+family+('N' if normal else '')+src.suffix)
        shutil.copyfile(src,dest)
        image(dest,'NORMAL' if normal else 'COLOR')
    image(data/'T_M11_Geodesy.tga','LINEAR_COLOR')
if not os.getenv('PP_ONLY_SHADER') or os.getenv('PP_SWELL'):
    image(data/'T_M11_Swell.tga','LINEAR_COLOR')
if not os.getenv('PP_ONLY_SHADER') or os.getenv('PP_LEAVES'):
    for info in json.loads((here/'Samples'/'sources.json').read_text('utf-8')):
        if 'meters' in info:continue
        src=here/'Samples'/info['file']
        assert hashlib.sha256(src.read_bytes()).hexdigest()==info['sha256']
        tag={'fir':'Fir','grass':'Reed','tree':'Leaf'}[src.name.split('_')[0]]
        alpha='alpha' in src.name
        dest=data/('T_M11_'+tag+('A' if alpha else '')+src.suffix)
        shutil.copyfile(src,dest)
        image(dest,'LINEAR_COLOR' if alpha else 'COLOR')
def bank(key,kind='COLOR'):
    obj=u.load_asset(key if key.startswith('/') else folder+'T_M11_'+key)
    assert obj,key
    return node('TextureObject',texture=obj,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
def uv(k=0):return node('TextureCoordinate',coordinate_index=k)
def clock():return scalar('Epoch',0)
def sky_common():
    return dict(EyeDir=node('CameraVectorWS'),Star=bank(folder+'T_P7_Stars'),Topo=bank('Geodesy','LINEAR_COLOR'),Clock=clock())
def begin(name,lit=True,trans=False):
    create('M_M11'+name,lit,trans)
    m.set_editor_property('two_sided',True)
    if hasattr(u,'MaterialFloatPrecisionMode'):
        mode=getattr(u.MaterialFloatPrecisionMode,'MFPM_FULL',None)
        if mode is not None:m.set_editor_property('float_precision_mode',mode)
def banks():
    z=here.parent/'Zenith'
    return ''.join((z/(name+'.ush')).read_text(encoding='utf8')+'\n' for name in ('Bank','Penumbra'))
def atmospheric():
    return dict(Air=bank(folder+'T_Z12_Air','LINEAR_COLOR'),Drift=rgb('Drift',(5.41,24.681,0)))
begin('Coast')
tiles={k:bank(k) for k in ['Sand','Grass','Rock']}
tiles['Topo']=bank('Geodesy','LINEAR_COLOR')
landargs=dict(XY=uv(),Grade=uv(1),Zone=uv(2),ZoneTint=rgb('ZoneTint',(.9,1.,.8)),Frost=scalar('Frost',0),
    Cabin=rgb('Cabin',(-8000,-8000,0)), Ground=scalar('Ground',0),Snow=bank('/Game/FirstLight/T_snow_03_Diffuse'))
deck=dict(Berth=rgb('Berth',(-137.5,-497.,0.)),Hardpoint=rgb('Hardpoint',(106.5,88.5,29.31)))
surface=shader(banks()+source('Coast'),dict(**tiles,**landargs,**atmospheric(),**deck,Sun=rgb('Sun',(-.46,.66,.594))),True)
prop(mask(surface),'BASE_COLOR')
prop(mask(surface,False),'ROUGHNESS')
prop(shader(source('CoastNormal'),dict(XY=landargs['XY'],Grade=landargs['Grade'],Zone=landargs['Zone'],Frost=landargs['Frost'],
    **{k:bank(k+'N','NORMAL') for k in ('Grass','Sand','Rock')})),'NORMAL')
prop(shader(source('Beacons'),dict(XY=landargs['XY'],Colour=mask(surface),SkyFill=rgb('SkyFill',(.087,.137,.171)),
    Landing=rgb('Landing',(0.,0.,0.)),**deck)),'EMISSIVE_COLOR')
save()
begin('Craft')
shape=dict(Pigment=node('VertexColor'),UV=uv(),Coat=uv(1),Props=uv(2))
finish=shader(source('Coating'),dict(**shape,Detail=bank('Rock'),Grain=bank('/Game/FirstLight/T_metal_plate_02_arm','MASKS')),True)
prop(mask(finish),'BASE_COLOR')
prop(mask(finish,False),'ROUGHNESS')
channel=node('ComponentMask',-343,r=True,g=False,b=False,a=False)
link(shape['Props'],channel);prop(channel,'METALLIC')
prop(shader(source('Polish'),dict(**shape,Eye=node('CameraVectorWS'),Norm=node('PixelNormalWS'),
    Sun=rgb('Sun',(-.46,.66,.594)),Tint=rgb('Tint',(1,1,1)),Clock=clock())),'EMISSIVE_COLOR')
save()
begin('Tide',False)
p=dict(XY=uv(),DepthMap=uv(1),Clock=clock(),Sun=rgb('Sun',(-.46,.66,.594)),Wind=scalar('Wind',.46))
prop(shader(banks()+source('Tide'),dict(**p,**atmospheric(),Eye=node('CameraVectorWS'),Craft=rgb('Wake',(-6000,-6000,0)),
    VectorWake=rgb('WakeDir',(1,0,0)),Swell=bank('Swell','LINEAR_COLOR'),Temperature=rgb('Water',(.004,.103,.107)))),'EMISSIVE_COLOR')
prop(shader(source('Swells'),p),'WORLD_POSITION_OFFSET')
save()
begin('Firmament',False)
prop(shader(source('Firmament'),dict(**sky_common(),Sun=rgb('Sun',(-.46,.66,.594)),Planet=rgb('Planet',(.71,-.56,.451)),
    Weather=bank('/Game/FirstLight/T_JovianField','MASKS'),SkyData=rgb('SkyData',(.4,.2,.35)),Leg=rgb('Leg',(0,0,0)))),'EMISSIVE_COLOR')
save()
begin('Survey',False)
prop(shader(source('Survey'),dict(**sky_common(),FromCentre=rgb('Origin',(3.8,0,0)),Power=scalar('Online',1),Epoch=scalar('Day',0))),'EMISSIVE_COLOR')
save()
begin('Mist',False,True)
fx=shader(source('Mist'),dict(UV=uv(),Style=uv(1),Ink=node('VertexColor'),Strength=scalar('Strength',1),
    Clock=clock(),Mode=scalar('Mode',0),Colour=rgb('Colour',(1,1,1)),Grain=bank('Geodesy','LINEAR_COLOR')),True)
prop(mask(fx),'EMISSIVE_COLOR');prop(mask(fx,False),'OPACITY')
save()
for tag in ['Fir','Leaf','Reed']:
    begin(tag)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    m.set_editor_property('opacity_mask_clip_value',.276)
    tex=shader(source('Foliage'),dict(Sheet=bank(tag),Alpha=bank(tag+'A','LINEAR_COLOR'),UV=uv(),Tint=node('VertexColor')),True)
    prop(mask(tex),'BASE_COLOR')
    prop(mask(tex,False),'OPACITY_MASK')
    prop(mul(mask(tex),rgb('Sheen',(.157,.237,.183))),'EMISSIVE_COLOR')
    prop(scalar('Rough',.818),'ROUGHNESS')
    prop(shader(source('Canopy'),dict(Clock=clock(),Phase=uv(1))),'WORLD_POSITION_OFFSET')
    save()
begin('Overcast',False,True)
cloud=shader(source('Overcast'),dict(Dir=node('CameraVectorWS'),Flight=rgb('Flight',(0,0,0)),
    Sun=rgb('Sun',(-.36,-.56,.614)),TextureIn=bank('Geodesy','LINEAR_COLOR')),True)
prop(mask(cloud),'EMISSIVE_COLOR')
prop(mask(cloud,False),'OPACITY')
save()
u.log('MERIDIAN_MATERIALS 10')
