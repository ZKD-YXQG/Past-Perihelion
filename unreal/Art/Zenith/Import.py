"""Isolated material authoring commandlet. No marketplace or external request."""
# SPDX-License-Identifier: MIT
import os,hashlib,sys
from pathlib import Path
import unreal as u
here=Path(__file__).resolve().parent
root=here.parents[1]
exec(compile((here.parent/'Prism'/'Provenance.py').read_bytes(),'Provenance.py','exec'))
ref=here.parent/'RiftMaterials.py'
exec(compile(ref.read_text('utf-8-sig').split("create('M_RiftSky'")[0],str(ref),'exec'))
folder='/Game/Prism/'
def pixels(path,color=False):
    job=u.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=folder[:-1],automated=True,
          replace_existing=True,replace_existing_settings=True,save=False).items():
        job.set_editor_property(k,v)
    tools.import_asset_tasks([job]);a,=job.get_objects()
    assert a.get_name()==path.stem
    a.set_editor_property('srgb',color)
    a.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    a.set_editor_property('never_stream',True)
    set_portable_source(a,path)
    assert api.save_loaded_asset(a,False)
def bank(key,kind='COLOR'):
    asset=u.load_asset(key if key.startswith('/') else folder+'T_'+key)
    assert asset,key
    return node('TextureObject',texture=asset,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
def physical(key):return bank(key,'LINEAR_COLOR')
def make(name,trans=False,two=True,lit=False):
    create('M_Z12'+name,lit,trans)
    m.set_editor_property('two_sided',two)
    if hasattr(u,'MaterialFloatPrecisionMode'):
        fp=getattr(u.MaterialFloatPrecisionMode,'MFPM_FULL',None)
        if fp is not None:m.set_editor_property('float_precision_mode',fp)
def paint(name,params,opacity=False):
    fx=shader(source(name),params,opacity)
    if opacity:
        prop(mask(fx),'EMISSIVE_COLOR')
        prop(mask(fx,False),'OPACITY')
    else:prop(fx,'EMISSIVE_COLOR')
    save()
def clock():return scalar('Epoch',0)
def uv(k=0):return node('TextureCoordinate',coordinate_index=k)
def sun():return rgb('Sun',(-.49,.724,.35))
def eye():return node('CameraVectorWS')
if os.getenv('PP_SEED_ZENITH')=='1':
    pixels(root/'Saved/ZenithIn/T_Z12_Air.tga')
parts=os.getenv('PP_ZENITH_PARTS','').split()
def requested(key):return not parts or key in parts
if requested('Coasts'):
    for i in range(6):pixels(root/('Saved/ZenithIn/T_Z12_Chart%d.tga'%i),True)
if requested('Orbit'):
    make('Orbit',False,False)
    paint('Orbit',dict(Viewer=eye(),FromCentre=rgb('FromCentre',(-4.81,-1.63,1.04)),
        Chart=bank('P7_daymap'),Lamps=bank('P7_nightmap'),Vapour=bank('P7_clouds'),Stars=bank('P7_Stars'),
        Topo=physical('M11_Geodesy'),Spin=scalar('Spin',0),Eos=scalar('Eos',0)))
def background():
    return dict(EyeDir=eye(),Star=bank('P7_Stars'),Topo=physical('M11_Geodesy'),Clock=clock(),
        Sun=sun(),Planet=rgb('Planet',(.71,-.56,.451)),Weather=bank('/Game/FirstLight/T_JovianField','MASKS'),
        SkyData=rgb('SkyData',(.4,.2,.35)),Leg=rgb('Leg',(0,0,0)),Flight=rgb('Flight',(0,0,0)))
if requested('Sky'):
    make('Sky')
    prop(shader(source('Sky')+'\nreturn sky;',background()),'EMISSIVE_COLOR')
    save()
if requested('Strata'):
    make('Strata',True)
    m.set_editor_property('use_translucency_vertex_fog',False)
    fx=shader(source('Sky')+'\n'+source('Bank')+'\n'+source('Strata'),dict(**background(),SceneRange=node('SceneDepth'),Offset=rgb('Offset',(0,0,0)),
        Air=physical('Z12_Air'),Budget=scalar('Budget',2)),True)
    prop(mask(fx),'EMISSIVE_COLOR')
    prop(mask(fx,False),'OPACITY')
    save()
if requested('Plume'):
    make('Plume',True)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    prop(shader(source('Plume'),dict(Along=uv(),CrossSection=uv(1),Column=rgb('Column',(1,0,0)),
        Observer=rgb('Observer',(14,45,11)),EngineKind=scalar('EngineClass',0))),'EMISSIVE_COLOR')
    prop(scalar('OpticalGain',1),'OPACITY')
    save()
if requested('Alloy'):
    make('Alloy',False,True,True)
    shape=dict(Pigment=node('VertexColor'),UV=uv(),Coat=uv(1),Props=uv(2),Telemetry=rgb('Telemetry',(0,0,1)))
    finish=shader(source('Lacquer'),dict(**shape,Detail=bank('M11_Rock'),
        Grain=bank('/Game/FirstLight/T_metal_plate_02_arm','MASKS')),True)
    prop(mask(finish),'BASE_COLOR')
    prop(mask(finish,False),'ROUGHNESS')
    channel=node('ComponentMask',-343,r=True,g=False,b=False,a=False)
    link(shape['Props'],channel)
    prop(channel,'METALLIC')
    prop(shader(source('ClearCoat'),dict(**shape,Eye=eye(),Norm=node('PixelNormalWS'),
        Sun=sun(),Tint=rgb('Tint',(1,1,1)),Clock=clock(),Control=rgb('Control',(0,0,0)))),'EMISSIVE_COLOR')
    save()
u.log('ZENITH_READY')
