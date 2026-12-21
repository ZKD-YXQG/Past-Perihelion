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
coarseUV=node('TextureCoordinate',u_tiling=.048,v_tiling=.048)
driftUV=node('TextureCoordinate',u_tiling=.227,v_tiling=.129)
clim=node('VertexColor')
snow=tex('snow_03_Diffuse',uv)
macro=tex('snow_03_Diffuse',coarseUV)
stone=tex('Basalt',node('TextureCoordinate',u_tiling=.317,v_tiling=.22))
arm=tex('snow_03_arm',uv,'MASKS')
dune=tex('snow_03_Diffuse',driftUV)
prop(shader('''
float2 u=UV;
float wind=u.y-.29*u.x + 2.4*Macro.g+.41*Bank.r;
float ridge=.5+.5*sin(7.7*wind+sin(u.x*.682)+Bank.g*1.1);
float frost=smoothstep(.21,.72,.49*Macro.b+.29*Bank.r+.22*Fine.g);
float gravel=smoothstep(.067,.83,Map.r+.326*(.51-Bank.b)+.15*(.42-Fine.g));
float bed=clamp(.21+.41*Macro.g+.56*Bank.b+.23*Fine.r,.371,1.21);
float3 snow=lerp(float3(.493,.595,.682),float3(.791,.85,.877),frost);
snow*=bed*(.79+.26*Fine.g+.039*ridge);
float3 rock=Basalt.rgb*float3(.373,.412,.468)*(.49+.532*Macro.g+.571*Fine.r);
float3 strata=lerp(float3(.027,.066,.088),rock,.71);
float3 glass=lerp(float3(.012,.052,.071),float3(.206,.392,.445),frost*Fine.r);
return lerp(lerp(snow,strata,gravel),glass,.89*smoothstep(.07,.83,Map.b));
''',dict(UV=uv,Fine=snow,Macro=macro,Bank=dune,Basalt=stone,Map=clim)),'BASE_COLOR')
normal=tex('snow_03_nor_dx',uv,'NORMAL')
coarse=tex('snow_03_nor_dx',driftUV,'NORMAL')
prop(shader('''
float u=UV.y-.29*UV.x+2.4*Bank.g;
float2 v=A.xy*.57+B.xy*.38+float2(-.013,.047)*cos(7.7*u);
return normalize(float3(v,1.));
''',dict(A=(normal,'RGB'),B=(coarse,'RGB'),UV=uv,Bank=macro)),'NORMAL')
prop((arm,'R'),'AMBIENT_OCCLUSION')
rough=node('LinearInterpolate',-240);link((arm,'G'),rough,'A');link(scalar('Glaze',.246),rough,'B');link((clim,'B'),rough,'Alpha')
prop(rough,'ROUGHNESS')
prop(mul((clim,'G'),rgb('Mist',(.09,.126,.177))),'EMISSIVE_COLOR')
save()
create('M_Watch')
uv=node('TextureCoordinate')
base=rgb('Pigment',(.117,.128,.133))
dust=tex('snow_03_Diffuse',uv)
prop(shader('''
float2 v=UV*613.;
float scale=saturate(1.24-length(fwidth(v))*.61);
float weave=sin(v.x)*sin(v.y)*scale;
return Tint*(.837+.223*Dust.g+.11*weave*Fabric);
''',dict(UV=uv,Tint=base,Dust=dust,Fabric=scalar('Cloth',.72))),'BASE_COLOR')
prop(scalar('Metal',.321),'METALLIC')
prop(scalar('Rough',.431),'ROUGHNESS')
prop(shader('''
float3 r=normalize(Ray);
float sky=smoothstep(-.18,.67,r.z);
float3 c=lerp(float3(.008,.019,.021),float3(.043,.091,.138),sky);
float band=exp(-abs(r.z-.41-.22*r.x)*119.);
float dome=pow(saturate(dot(r,normalize(float3(-.268,-.55,.81)))),65.);
float edge=pow(saturate(Facing),3.);
return Glass*(c+float3(.64,.701,.73)*band*.404+float3(.234,.42,.611)*dome+float3(.411,.241,.097)*edge)+Lamp*Tint;
''',dict(Ray=node('ReflectionVectorWS'),Facing=node('Fresnel'),Glass=scalar('Mirror',0.),Tint=base,Lamp=scalar('Lamp',0.))),'EMISSIVE_COLOR')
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
