"""00.00.00.00 — through Kepler's inspection eye, at local sunrise."""
# SPDX-License-Identifier: MIT
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CameraLab import *

s=fresh('01  /  Kepler opens its eye',212)
rng=random.Random(12298)
# A small macro camera, 36 mm sensor. All of the moving diaphragm is mesh.
oxide=Finish('Violet black oxide','222131',.26,.826,1)
tarnish=Finish('Carbide / rotor','6c7c86',.254,.867,1)
anod=Finish('Russet / collet','b66e38',.397,.762,1)
frost=Finish('Ice enamel','6e9caa',.327,.468,1)
leaf=Finish('Leaf / blue steel','32404f',.33,.815,1)
graph=Finish('Leaf / ferrite','242a39',.28,.732,1)
line=vivid('Index / milky green','6cd9d7',3.71)
warmArc=vivid('Winding / amber','ff821d',6.84)
torch=vivid('Weld / core','d0ecff',179.6)
dim=vivid('Numeral / engraving','bdd0ce',.297)
night=vivid('Aperture witness','ff552b',1.883)
holder=group('01-01  /  Lens cradle')
part('Housing')
piece('Bore')
for z,r,w,d,m in [(-.391,3.633,2.43,.164,soot),(-.245,2.631,1.527,.144,oxide),
        (-.152,1.681,.66,.067,iron),(.061,2.77,1.578,.061,graph),(.108,1.316,.171,.051,tarnish),
        (.154,1.19,.084,.061,midnight),(.168,1.153,.027,.073,anod),(.214,1.168,.03,.014,brass),
        (.183,1.105,.041,.021,tarnish),(.191,1.098,.018,.022,soot),(.189,1.083,.008,.011,line),
        (.192,1.079,.014,.012,slate),(.173,1.592,.219,.037,soot),(.192,1.59,.022,.017,slate),
        (.226,1.777,.113,.287,iron),(.23,1.932,.157,.168,sea),(.361,1.872,.096,.135,greige),
        (.351,2.89,1.009,.372,graph)]:
    ring((0,0,z),Z,r,w,d,m,196,.0033)
piece('Milled facets')
for j in range(160):
    m=rz(j*2.25)
    box(m@V((1.297,0,.134)),(.101,.031,.104),iron if j%8 else anod,.006,m@ry(18))
    box(m@V((1.392,0,.197)),(.156 if j%5==0 else .057,.009,.014),dim if j%4 else line,.001,m)
    box(m@V((1.998,0,.544)),(.171,.012,.011),zinc if j%10 else paint,.001,m)
for j in range(32):
    a=rz(j*11.25)
    x=a@V((1.633,0,.257))
    box(x,(.083,.291,.208),brass if j%4==0 else slate,.009,a,2)
    box(x+Z*.106,(.061,.226,.009),midnight,.001,a)
    for k in range(-3,4):box(x+a@V((0,k*.029,.115)),(.022,.013,.014),zinc if k else warmArc,.002,a)
    x=a@V((1.509,0,.201))
    cyl(x,Z,.049,.026,iron,26,.004)
    ring(x+Z*.011,Z,.054,.008,.018,zinc,22,.002)
    box(x+Z*.02,(.069,.017,.015),soot,.002,a@rz(19))
    box(a@V((2.28,0,.624)),(.486,.337,.272),iron if j%2 else frost,.039,a,3)
    bolts(a@V((2.31,0,.77)),Z,.113,.026,graph,4)
    if j%2:
        collar(a@V((2.3,-.217,.742)),a@V((2.3,.217,.742)),.042,copper)
        box(a@V((1.776,0,.388)),(.13,.279,.112),paint,.017,a)
        box(a@V((1.776,0,.458)),(.062,.187,.034),warmArc,.012,a)
piece('Optical code ring')
for j in range(666):
    if rng.random()<.338:continue
    a=rz(360*j/666.)
    box(a@V((1.227,0,.152)),(.061,.006,.016),soot if rng.random()<.84 else zinc,.0,a)
for j in range(21):
    a=rz(360*j/21.)
    feed=[a@V((1.938,.15,.562)),a@V((1.961,.131,.68)),a@V((2.053,.127,.693)),
          a@V((2.239,.174,.691)),a@V((2.371,.246,.633)),a@V((2.531,.286,.53))]
    tube(feed,.021,copper if j%3 else zinc,12)
rig('Housing',O,holder)
for j in range(32):
    a=rz(11.25*(j+.5))
    plate_label('%03d'%round(j*11.25),a@V((1.514,0,.207)),a@rz(-90),.089,dim,holder,.00047,1.041)
for j,label in enumerate(['KEPLER   /   OPTRONICS','SOL   /   III','HEAD    07','LEAD   /   AXIS','35 786   KM','LIMB   /   EAST','FLIGHT   TEST','ASTERIA   /   07']):
    a=rz(45*j+22.5)
    plate_label(label,a@V((2.023,0,.561)),a@rz(-90),.057,greige,holder,.00069,1.222)
# Stainless leaves occupy separate slots along Z. A retaining ring conceals
# the pivots, and the tips withdraw clear of the optical path before transit.
leaves=[]
for j in range(16):
    name='Leaf / %02d'%j
    part(name)
    shape=[(1.491,.08),(1.239,.121),(.789,.12),(.461,.077),(.133,.014),
           (.003,.002),(-.047,-.049),(.168,-.263),(.501,-.498),(.919,-.657),(1.362,-.623),(1.526,-.183)]
    coords=[V((x-1.372,y,0)) for x,y in shape]
    plate(coords,Z,.00334,leaf if j%2 else graph)
    for a,b in zip(coords[1:5],coords[2:6]):
        rod(a+Z*.0034,b+Z*.0034,.00104,tarnish,8)
    for k in range(3):
        a=V((-.368,-.114-k*.039,.00369))
        box(a,(.181,.011,.00084),slate if k else anod,.0,rz(4))
    loc=rz(j*22.5)@V((1.372,0,.012-j*.0071))
    ob=rig(name,loc,holder)
    leaves.append(ob)
part('Cam gear')
for r,m in [(1.075,anod),(1.092,tarnish),(1.112,graph)]:
    ring((0,0,.146),Z,r,.012,.021,m,156,.002)
for j in range(88):
    a=rz(j*360./88)
    box(a@V((1.09,0,.157)),(.023,.029,.013),zinc if j%4 else line,.001,a)
gear=rig('Cam gear',O,holder)
for j in range(8):
    a=rz(45*j)
    p=a@V((1.146,0,.233))
    plate_label('I' if j else '07',p,a@rz(-90),.043,soot,holder,.00026)

def surface_material():
    m=B.materials.new('Terra / Rayleigh and city relief')
    m.use_nodes=True;nt=m.node_tree;nt.nodes.clear()
    g=node(nt,'NewGeometry')
    co=node(nt,'TexCoord')
    rec=node(nt,'VectorMath',operation='DOT_PRODUCT')
    plug(nt,g.outputs['Normal'],rec.inputs[0]);rec.inputs[1].default_value=(-.816,.499,-.354)
    d=rec.outputs['Value']
    def tex(label,z):
        path=Path(os.environ['PP_PLATES'])/('8k_earth_'+label+'.jpg')
        tl=node(nt,'TexImage',-1820,z)
        tl.image=B.images.load(str(path));plug(nt,co.outputs['UV'],tl.inputs[0])
        return tl.outputs[0]
    def map_(v,u1,u2):
        a=node(nt,'MapRange')
        plug(nt,v,a.inputs[0])
        a.inputs[1].default_value=u1;a.inputs[2].default_value=u2
        return a.outputs[0]
    day=tex('daymap',380);city=tex('nightmap',80);cloud=tex('clouds',-260)
    clouds=op(nt,'POWER',cloud,.693)
    sun=map_(d,-.148,.719)
    shadow=mix2(nt,city,(.232,.119,.043,1),1.,'MULTIPLY')
    landscape=mix2(nt,day,(.896,.981,1.0,1.),op(nt,'MULTIPLY',clouds,1.51))
    luminous=mix2(nt,shadow,landscape,op(nt,'POWER',sun,.839))
    shade=mix2(nt,luminous,(.00021,.00047,.0019,1.),.877,'ADD')
    f=node(nt,'VectorMath',operation='DOT_PRODUCT')
    plug(nt,g.outputs['Normal'],f.inputs[0]);plug(nt,g.outputs['Incoming'],f.inputs[1])
    glow=op(nt,'POWER',op(nt,'MAXIMUM',op(nt,'SUBTRACT',1.,f.outputs['Value']),.0),3.474)
    shade=mix2(nt,shade,(.038,.218,.553,1),op(nt,'MULTIPLY',glow,map_(d,-.61,.22)),'ADD')
    out=node(nt,'OutputMaterial',680,0);em=node(nt,'Emission',430,0)
    plug(nt,shade,em.inputs['Color']);em.inputs['Strength'].default_value=2.174
    plug(nt,em.outputs[0],out.inputs[0]);return m
def scatter():
    m=B.materials.new('Terra / tangent column')
    m.use_nodes=True;nt=m.node_tree;nt.nodes.clear()
    g=node(nt,'NewGeometry')
    f=node(nt,'VectorMath',operation='DOT_PRODUCT')
    plug(nt,g.outputs['Normal'],f.inputs[0]);plug(nt,g.outputs['Incoming'],f.inputs[1])
    v=op(nt,'SUBTRACT',f.outputs['Value'],.3021)
    limb=op(nt,'POWER',2.71828,op(nt,'MULTIPLY',op(nt,'ABSOLUTE',v),-26.))
    incidence=node(nt,'VectorMath',operation='DOT_PRODUCT')
    plug(nt,g.outputs['Normal'],incidence.inputs[0]);incidence.inputs[1].default_value=(-.816,.499,-.354)
    glow=op(nt,'MULTIPLY',limb,op(nt,'MAXIMUM',.003,op(nt,'ADD',incidence.outputs['Value'],.371)))
    em=node(nt,'Emission');em.inputs[0].default_value=(.061,.322,.957,1.)
    plug(nt,op(nt,'MULTIPLY',glow,4.7),em.inputs[1])
    clear=node(nt,'BsdfTransparent');add=node(nt,'AddShader')
    plug(nt,em.outputs[0],add.inputs[0]);plug(nt,clear.outputs[0],add.inputs[1])
    out=node(nt,'OutputMaterial');plug(nt,add.outputs[0],out.inputs[0])
    return m
# The perspective is optical magnification, with the local reference frame
# compressed uniformly. The atmosphere is a sphere outside the day/night surface.
for i,(r,m) in enumerate([(19.38,surface_material()),(20.33,scatter())]):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=256,ring_count=128,radius=r,location=(-2.91,-10.874,-72.47))
    globe=bpy.context.object;globe.name=['Terra','Blue hours'][i]
    globe.data.materials.append(m)
    for p in globe.data.polygons:p.use_smooth=True
    globe.rotation_euler=(1.416,.193,.421)
    kv(globe,'rotation_euler',(1.416,.193,.421),1);kv(globe,'rotation_euler',(1.416,.193,.437),212)
part('Stars')
far=[vivid('Magnitude / %d'%j,h,(2.1,4.1,.74,1.67)[j]) for j,h in enumerate(['e6eeff','ffe2c6','c0d0ff','d2e4ff'])]
for j in range(1077):
    p=V((rng.uniform(-90,90),rng.uniform(-52,52),-127.74))
    r=rng.triangular(.016,.089,.022)
    face([p+V((0,r,0)),p+V((-r,-r*.41,0)),p+V((r,-r*.41,0))],rng.choice(far))
rig('Stars')
# The work cart slides through the shaft while the point source on its head
# blooms across the sunlit edge. The cut follows this same travel direction.
part('Contact head')
for z,r,w,d,m in [(0,.079,.036,.76,iron),(-.302,.103,.038,.036,slate),
                   (-.337,.087,.014,.046,copper),(-.394,.052,.031,.122,anod),
                   (-.398,.031,.013,.121,graph),(-.443,.019,.012,.123,zinc)]:
    ring((0,0,z),Z,r,w,d,m,40,.003)
for j in range(8):
    v=rz(j*45)
    tube([v@V((.084,0,.21)),v@V((.093,0,-.174)),v@V((.067,0,-.342)),v@V((.032,0,-.43))],.0061,brass,9)
cyl((0,0,-.511),Z,.008,.048,torch,18)
# Camera rides the track as the pressure weld reaches its datum.
saddle=group('06  /  Lamp skate')
weld=rig('Contact head',parent=saddle,angles=(.0,.92,1.278))
part('Test coupon')
piece('Seam and sacrificial aluminium strips')
for z in [-.071,.064]:
    box((0,-.116,z),(4.53,.223,.124),slate,.012,I,2)
    box((0,-.014,z),(4.491,.026,.118),tarnish,.006)
for j in range(34):
    x=-2.214+j*.13
    box((x,-.183,.135),(.114,.074,.018),graph,.006)
    box((x,-.131,.128),(.081,.014,.019),anod,.003)
    cyl((x,-.046,.129),Z,.012,.011,tarnish,14,.0016)
    cyl((x,-.046,.136),Z,.006,.003,iron,6)
    if j%3==0:box((x,-.207,.141),(.064,.016,.016),line)
for j in range(8):
    x=-2.21+j*.59
    box((x,-.327,0),(.112,.428,.2),graph,.016)
    box((x,-.275,.092),(.104,.204,.027),anod,.007)
    rail((x,-.247,-.022),(x+.47,-.483,-.073),.068,.089,slate)
    box((x+.236,-.287,0),(.251,.057,.102),soot,.012)
    box((x+.236,-.271,.053),(.197,.032,.007),dim)
rig('Test coupon',O,saddle)
part('Plasma seed')
sphere(O,(.017,.013,.016),torch)
plasma=rig('Plasma seed',parent=saddle)
flakes=[]
cinder=vivid('Spatter / cooling metal','ff7821',11.61)
for i in range(76):
    name='Splash / %02d'%i
    part(name)
    rod((0,0,0),(0,0,rng.uniform(.006,.057)),rng.triangular(.00061,.00341,.0013),torch if i%3 else cinder,7)
    grain=rig(name,parent=saddle)
    v=V((rng.uniform(-2.3,2.5),rng.uniform(.316,2.527),rng.uniform(-1.1,1.1)))
    grain.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    start=rng.uniform(180,210)
    flakes.append((grain,v,start,rng.uniform(7.,17.)))
lamp('Race and guide / reflection',(-.683,.716,.549),O,24.4,(.543,.786,1.),1.317,parent=saddle,height=.136)
lamp('Race and guide / narrow rim',(.79,.211,.814),O,11.1,(1.,.674,.329),.283,parent=saddle,height=.821)
lamp('High bay',(-1.,4.7,3.4),O,614.,(.644,.821,1.),3.383,height=.516)
lamp('Alignment strip',(2.37,.64,.436),O,98.,(1.,.514,.163),1.73,height=.083)
lamp('Bounce',(-2.34,-.97,.984),O,272.,(.223,.64,1.),2.646,height=.118)
kick=lamp('Passing clock',(-1.83,-2.18,.757),O,93.,(1.,.635,.433),1.774,height=.341)
arc=lamp('Cutter light',(0.,0.,-.519),O,1.,(.643,.868,1.),.018,'POINT',weld)
for mat in [oxide,tarnish,anod,frost,leaf,graph,slate,greige,zinc,iron,copper,soot,brass]:
    patina(mat.make(),179.,.204,.00039)
cam=camera(s,37,1.9,1.632)
for f in range(1,s.frame_end+1,2):
    u=(f-1)/(s.frame_end-1)
    for j,ob in enumerate(leaves):
        opening=smooth(25+j*.383,108+j*.39,f)
        angle=j*22.5+72.*opening
        kv(ob,'rotation_euler',(0.,0.,radians(angle)),f)
    kv(gear,'rotation_euler',(0.,0.,radians(33.*smooth(8,105,f)-3.*u)),f)
    kv(kick,'location',(-2.9+5.81*smooth(4,102,f),-2.18,.694),f)
    aim(kick,O)
    kv(kick,'rotation_euler',kick.rotation_euler,f)
    kv(kick.data,'energy',165*ease(3,49,f),f)
    glide=smooth(120,204,f)
    kv(saddle,'location',(.303-.304*glide,-2.105+1.963*glide,-2.621),f)
    position=.561-.761*smooth(162,210,f)
    lift=.361*(1.-smooth(141,182,f))
    tip=V((position,.011+lift,.012))
    kv(weld,'location',tip+weld.rotation_euler.to_matrix()@Z*.535,f)
    kv(plasma,'location',tip,f)
    kv(plasma,'scale',V((1.,)*3)*(.0001+ease(177,185,f)),f)
    kv(arc.data,'energy',(.5+39.41*ease(179,186,f))*(1.+.43*sin(f*.99)),f)
    for particle,v,start,duration in flakes:
        dt=(f-start)/duration
        if dt<-.3 or dt>1.4:continue
        brightness=ease(0,.12,dt)*(1.-ease(.31,1.0,dt))
        kv(particle,'location',V((.561-.761*smooth(162,210,start),.014,.012))+v*((f-start)/60),f)
        kv(particle,'scale',V((1.,)*3)*(.00001+brightness),f)
    # The machine advances on its track; the lens changes focus late, well
    # before the rim goes out of view. Shutter integrates the moving blades.
    follow=smooth(32,189,f)
    eye=V((-.396*(1-follow)+.061,-.217*(1-follow)-.128,.041+3.68*(1.-follow)-.827*u))
    kv(cam,'location',eye,f)
    direction=V((.277*(1.-follow)+.091,.133+.104*follow,-3.837))
    kv(cam,'rotation_euler',((-Z).rotation_difference(direction.normalized())@Quaternion(Z,radians(-7.1+13.26*u))).to_euler(),f)
    kv(cam.data,'lens',36.5-4.3*follow,f)
    pull=ease(59,137,f)
    focus=mix(max(.61,eye.z),61.,pull)
    kv(cam.data.dof,'focus_distance',mix(focus,1.717,ease(167,209,f)),f)
    kv(cam.data.dof,'aperture_fstop',1.78+1.72*pull,f)
for grain,v,start,duration in flakes:
    kv(grain,'scale',V((1.e-5,)*3),1)
save(s,Path(sys.argv[-1]))
