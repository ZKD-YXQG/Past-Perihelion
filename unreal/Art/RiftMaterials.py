import unreal as u
from pathlib import Path
folder='/Game/FirstLight/'
lib=u.MaterialEditingLibrary
api=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def create(name,lit=True,trans=False):
    global m,row
    row=-500
    if api.does_asset_exist(folder+name):
        m=u.load_asset(folder+name)
        lib.delete_all_material_expressions(m)
    else:m=tools.create_asset(name,folder[:-1],u.Material,u.MaterialFactoryNew())
    assert m
    m.set_editor_property('two_sided',not lit)
    if not lit:m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    if trans:m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
def save():
    lib.recompile_material(m)
    assert api.save_loaded_asset(m,False)
    u.log('SHELF_OK '+m.get_name())
def node(cls,x=-1050,**args):
    global row
    row+=104
    o=lib.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,row)
    assert o,cls
    for k,v in args.items():o.set_editor_property(k,v)
    return o
def link(src,dest,target=''):
    a,b=src if isinstance(src,tuple) else (src,'')
    assert lib.connect_material_expressions(a,b,dest,target),(a,b,dest,target)
def prop(src,target):
    a,b=src if isinstance(src,tuple) else (src,'')
    assert lib.connect_material_property(a,b,getattr(u.MaterialProperty,'MP_'+target)),target
def shader(src,params,alpha=False):
    args=[]
    for k in params:
        i=u.CustomInput();i.set_editor_property('input_name',k);args.append(i)
    kind=u.CustomMaterialOutputType.CMOT_FLOAT4 if alpha else u.CustomMaterialOutputType.CMOT_FLOAT3
    code=node('Custom',-610,inputs=args,output_type=kind,code=src)
    for k,v in params.items():link(v,code,k)
    return code
def scalar(key,v):return node('ScalarParameter',parameter_name=key,default_value=v)
def rgb(key,v):return node('VectorParameter',parameter_name=key,default_value=u.LinearColor(*v,1.))
def tex(name,uv,typ='COLOR'):
    n=node('TextureSample',-880,texture=u.load_asset(folder+'T_'+name),sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+typ))
    link(uv,n,'UVs')
    return n
def mul(a,b):
    n=node('Multiply',-490);link(a,n,'A');link(b,n,'B');return n
def mask(out,rgb=True):
    n=node('ComponentMask',-295,r=rgb,g=rgb,b=rgb,a=not rgb);link(out,n);return n
def source(s):return (Path(__file__).parent/(s+'.ush')).read_text(encoding='utf-8-sig')
create('M_RiftSky',False)
prop(shader(source('RiftSky'),dict(EyeDir=node('CameraVectorWS'),High=scalar('High',0),Clock=node('Time'),Squall=scalar('Squall',.2),OrbitDeck=scalar('OrbitDeck',0))),'EMISSIVE_COLOR')
save()
create('M_RiftFX',False,True)
color=node('VertexColor')
fx=shader(source('RiftFX'),dict(UV=node('TextureCoordinate'),Style=node('TextureCoordinate',coordinate_index=1),Clock=node('Time'),Tint=color,Weight=(color,'A')),True)
prop(mask(fx),'EMISSIVE_COLOR')
fade=node('DepthFade',-180,fade_distance_default=44.)
link(mask(fx,False),fade,'Opacity')
prop(fade,'OPACITY')
save()
create('M_RiftSnow')
uv=node('TextureCoordinate')
uv2=node('TextureCoordinate',u_tiling=.057,v_tiling=.057)
clim=node('VertexColor')
snow=tex('snow_03_Diffuse',uv)
macro=tex('snow_03_Diffuse',uv2)
rock=tex('Basalt',node('TextureCoordinate',u_tiling=.41,v_tiling=.41))
arm=tex('snow_03_arm',uv,'MASKS')
col=shader('''
float blue=smoothstep(.05,.84,Map.b);
float erosion=.45*Macro.r+.20*Macro.b+.35*Fine.r;
float wind=smoothstep(.28,.70,erosion);
float r=smoothstep(.18,.86,Map.r+(.5-Macro.g)*.56);
float3 ice=lerp(float3(.013,.061,.116),float3(.28,.66,.86),smoothstep(.21,.86,erosion));
float detail=.48+.31*Macro.g+.155*Fine.r+.13*wind;
float3 powder=detail*float3(.83,.937,1.);
float3 stone=Basalt.rgb*float3(.43,.51,.64);
return lerp(lerp(powder,stone,r),ice,blue*.91);
''',dict(Fine=snow,Macro=macro,Basalt=rock,Map=clim))
prop(col,'BASE_COLOR')
normal=tex('snow_03_nor_dx',uv,'NORMAL')
coarse=tex('snow_03_nor_dx',uv2,'NORMAL')
prop(shader('return normalize(float3(A.xy*.32+B.xy*.21,1.));',dict(A=(normal,'RGB'),B=(coarse,'RGB'))),'NORMAL')
prop((arm,'R'),'AMBIENT_OCCLUSION')
rough=node('LinearInterpolate',-240);link((arm,'G'),rough,'A');link(scalar('Glaze',.23),rough,'B');link((clim,'B'),rough,'Alpha')
prop(rough,'ROUGHNESS')
prop(mul((clim,'G'),rgb('Mist',(.141,.217,.305))),'EMISSIVE_COLOR')
save()
create('M_RiftHull')
uv=node('TextureCoordinate')
color=rgb('Color',(.32,.42,.48))
tex0=tex('metal_plate_02_Diffuse',uv)
arm=tex('metal_plate_02_arm',uv,'MASKS')
prop(shader('''
float wear=saturate((Lacquer.g-.042)*4.45);
float3 finish=Tint.rgb*(.49+.67*wear)*lerp(.55,1.,saturate(AO));
float3 meshWear=Climate*Damaged;
float frost=meshWear.g,low=meshWear.r,hot=meshWear.b;
float3 abrasion=lerp(float3(.082,.086,.083),float3(.475,.51,.53),smoothstep(.02,.36,Lacquer.r));
float corrosion=saturate(6.23*(.19-Lacquer.r)+.26*Macro.r);
float skid=smoothstep(.27,.64,.67*Macro.r+.33*Macro.g+low*.28);
float bare=saturate(low*(1.-skid*.77)*corrosion*.93 + .27*step(.39,Lacquer.r));
float3 coat=lerp(finish,abrasion,bare);
coat*=lerp(1.,.41,saturate(low*skid*1.45));
float soot=smoothstep(.07,.76,hot*.93+(Macro.r-.43)*.35);
coat=lerp(coat,float3(.018,.018,.021)+.16*Lacquer,soot*.926);
float3 snow=float3(.65,.77,.87)*(.44+.58*Macro.g+.15*wear);
float cover=smoothstep(.13,.81,frost*(.54+Macro.r*.96))*(1.-hot)*(1.-skid*.20);
return lerp(coat,snow,cover*.93);
''',dict(Lacquer=tex0,Tint=color,AO=(arm,'R'),Climate=node('VertexColor'),Damaged=scalar('Exposure',0),Macro=tex('snow_03_Diffuse',node('TextureCoordinate',u_tiling=.21,v_tiling=.21)))),'BASE_COLOR')
prop(mul((arm,'B'),scalar("Metal",.41)),'METALLIC')
prop(mul((arm,'G'),scalar("Rough",.81)),'ROUGHNESS')
prop((tex('metal_plate_02_nor_dx',uv,'NORMAL'),'RGB'),'NORMAL')
prop((arm,'R'),'AMBIENT_OCCLUSION')
save()
create('M_RiftIce')
uv=node('TextureCoordinate')
prop(shader('''
float3 a=float3(.016,.125,.193);
float3 b=float3(.35,.71,.91);
float p=smoothstep(.18,.78,Crust.g);
return lerp(a,b,p*p);
''',dict(Crust=tex('snow_03_Diffuse',uv))),'BASE_COLOR')
prop((tex('snow_03_nor_dx',uv,'NORMAL'),'RGB'),'NORMAL')
prop(scalar('Slick',.24),'ROUGHNESS')
rim=node('Fresnel')
prop(mul(rim,rgb('Frost',(.055,.185,.265))),'EMISSIVE_COLOR')
save()
