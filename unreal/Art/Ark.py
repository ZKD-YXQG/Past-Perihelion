"""PP-07 Asteria | centimetres in ship frame. Crew deck is (0,-4540,190).
The two collections use the same datum. Exported per-module materials can be
edited in the .blend and re-exported with the text block ExportArk.py.
"""
import bpy,math,random,struct,pathlib,collections
from math import pi,tau,cos,sin,sqrt,radians as rad
from mathutils import Matrix as Mat,Vector as V,Euler
bpy.ops.wm.read_factory_settings(use_empty=True)
out=pathlib.Path(__file__).resolve().parents[1]
rng=random.Random(9704)
# 8 IDs shared with UE, plus hull ceramic, ochre primer, red light, solar glass.
palette=[('Mn steel',(.13,.17,.21)),('Ceramic',(.76,.78,.73)),('Petrol',(.14,.24,.31)),('Lifeboat orange',(.95,.29,.038)),('Port light',(1,.19,.03)),('Glaze',(.74,.83,.92)),('Ceramic carbon',(.03,.04,.05)),('Cool LED',(.31,.91,1)),('Heat tile',(.37,.43,.49)),('Primer',(.57,.105,.035)),('Flood',(.98,.74,.37)),('Solar',(.046,.105,.155))]
mats=[]
for i,(name,c) in enumerate(palette):
    m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);m.metallic=.64 if i in (0,2,6,8,11) else .35;m.roughness=.36;m['slot']=i
    mats.append(m)
groups=collections.defaultdict(lambda:[[],[],[]])
name='00 longitudinal frames'
stage='common'
def geo(v,f,m):
    vs,fs,ms=groups[stage,name]
    n=len(vs);vs.extend(v);fs.extend(tuple(n+j for j in face) for face in f);ms.extend([m]*len(f))
def hull(v,f,m):
    # orient individual faces of a convex prism
    v=list(map(V,v));c=sum(v,V())/len(v)
    def wind(q):
        a,b,d=(v[x] for x in q[:3])
        return q[::-1] if (b-a).cross(d-a).dot(a-c)<0 else q
    geo(v,[wind(q) for q in f],m)
def join(a,b,m,cap=True):
    n=len(a)
    f=[(j,(j+1)%n,n+(j+1)%n,j+n) for j in range(n)]
    if cap:f+=[tuple(range(n)),tuple(range(n,n+n))]
    hull(a+b,f,m)
def rect(w,h,d):
    w/=2;h/=2;d=min(d,.93*w,.93*h)
    return [(-w+d,-h),(w-d,-h),(w,-h+d),(w,h-d),(w-d,h),(-w+d,h),(-w,h-d),(-w,-h+d)] if d else [(-w,-h),(w,-h),(w,h),(-w,h)]
def box(p,d,m,b=0,r=None):
    # chamfer the extrusion parallel to longest axis
    a=max(range(3),key=lambda j:d[j]);u=(a+1)%3;v=(a+2)%3
    R=Euler(r).to_matrix() if type(r) in (tuple,list) else r
    def face(t):
        pts=[]
        for y,z in rect(d[u],d[v],b):
            w=V();w[a]=t;w[u]=y;w[v]=z
            pts.append(V(p)+(R@w if R else w))
        return pts
    join(face(-d[a]*.5),face(d[a]*.5),m)
def beam(a,b,w,h,m,cut=0):
    a,b=V(a),V(b);l=b-a
    box((a+b)*.5,(l.length,w,h),m,cut,l.to_track_quat('X','Z').to_matrix())
def pipe(a,b,r,m,n=8):
    a,b=V(a),V(b);u=(b-a).normalized();v=u.orthogonal().normalized();w=u.cross(v)
    q=[r*(v*cos(tau*k/n)+w*sin(tau*k/n)) for k in range(n)]
    join([a+x for x in q],[b+x for x in q],m)
def path(pts,r,m,n=7):
    for a,b in zip(pts,pts[1:]):pipe(a,b,r,m,n)
def collar(x,y,z,w,ry,rz,t,m,n=24,start=0,span=tau):
    def section(j):
        a=start+span*j/n
        return [V((x+s*w/2,y+(ry-t*k)*cos(a),z+(rz-t*k)*sin(a))) for k,s in [(0,-1),(0,1),(1,1),(1,-1)]]
    for j in range(n):join(section(j),section(j+1),m)
def pod(x0,x1,y,z,w,h,w2,h2,m,c=.205,z2=None):
    def profile(x,w,h,Z):
        return [V((x,y+a,Z+b)) for a,b in rect(w,h,c*min(w,h))]
    join(profile(x0,w,h,z),profile(x1,w2,h2,z if z2 is None else z2),m)
def tube(profile,y,z,m,n=36):
    for (x,r),(X,R) in zip(profile,profile[1:]):
        q=lambda a,b:[V((a,y+b*cos(tau*j/n),z+b*sin(tau*j/n))) for j in range(n)]
        join(q(x,r),q(X,R),m,False)
def mosaic(p,w,h,cols,rows,m,slope=0):
    for i in range(cols):
        for j in range(rows):
            box((p[0]+w*(i-(cols-1)/2),p[1]+j*slope,p[2]-j*h),(w*.74,12,h*.51),m if rng.random()>.19 else 11)
def digits(p,h,text,m,side=-1):
    # stencil numbers face the long side
    glyph={'0':'abcdef','7':'abc','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','8':'abcdefg','9':'abcdfg'}
    for i,ch in enumerate(text):
        for j,(x,z) in enumerate(((0,.5),(.28,.25),(.28,-.25),(0,-.5),(-.28,-.25),(-.28,.25),(0,0))):
            if 'abcdefg'[j] not in glyph[ch]:continue
            w,l=(.49,.082) if j in (0,3,6) else (.09,.42)
            box((p[0]+side*h*((i-(len(text)-1)/2)*.82+x),p[1],p[2]+h*z),(h*w,6,h*l),m)
# Spine runs continuously under detachable modules.
pod(-20600,15500,0,0,4280,3800,4060,3390,0)
for j in range(14):
    x=-18300+2420*j
    box((x,0,1840),(2375,1420,581),8,95)
    for s in (-1,1):
        beam((x-1160,s*2010,700),(x+1160,s*1990,1740),173,230,1,35)
        box((x,s*1860,1990),(2360,245,200),3 if j%4==1 else 2,40)
# Fore shield. Deep stepped bridge and external ranging array.
name='01 ablation shroud and bridge'
for x,X,w,h,W,H,z,Z,m in [(11200,14200,5300,4700,7900,6100,0,130,2),(14200,18850,7900,6100,8130,5580,130,45,1),(18850,22200,8130,5580,6200,3850,45,-370,8),(22200,24500,6200,3850,3950,2340,-370,-605,1),(24500,25200,3950,2340,2400,1350,-605,-704,6)]:
    pod(x,X,0,z,w,h,W,H,m,.22,Z)
for i in range(6):
    x=14750+710*i
    pod(x,x+662,0,110-i*12,8030+i*42,6080-70*i,8066+i*42,6014-70*i,3 if i==1 else 1)
    for s in (-1,1):
        box((x+326,s*(4027+i*21),270),(565,36,520),2,14)
        for k in range(4):box((x+100+147*k,s*(4060+i*21),266),(75,55,374),6,10,(0,.36,0))
for s in (-1,1):
    beam((13550,2830*s,2180),(21200,s*2420,1190),456,384,2,105)
    beam((17800,3710*s,-1060),(23780,s*2360,-1180),310,288,3,67)
    pod(12800,18230,1250*s,2820,1670,1480,1550,1260,1)
    box((15930,s*2066,3350),(3690,105,435),6,42)
    mosaic((15930,s*2123,3420),157,135,23,2,7)
    box((15800,s*1230,3635),(4220,1860,211),2,87,(0,.035,0))
    for i in range(3):pipe((19600,1920*s,2330-i*90),(24620-i*766,1450*s,1100-i*85),54,0)
for j in range(6):
    box((13700+j*274,0,3860),(112,128,1100-j*119),0,21,(0,.21,0))
    box((13802+j*261,0,4400-j*57),(80,85,63),4)
# Habitation section. Ribbed, modular pressure shells on both sides of the truss.
name='02 habitation cylinders'
pod(-7810,9920,0,0,6090,4990,6090,4990,6)
for i in range(11):
    x=-7070+i*1540
    pod(x-726,x+726,0,0,6380,5300,6380,5300,1 if i not in (1,9) else 3,.225)
    for s in (-1,1):
        box((x,s*3160,0),(1380,228,2350),8,72)
        box((x,s*3307,724),(1360,170,544),6,71)
        mosaic((x,s*3397,822),103,153,12,2,7)
        box((x,s*3370,1041),(1444,215,53),1)
        if s<0 and -1800<x<2400:continue
        for k in range(3):
            box((x+(k-1)*451,s*3290,-319),(430,167,1030),1 if i!=2 else 2,31)
            box((x+(k-1)*451,s*3380,-133),(366,27,337),2)
            for t in (-1,1):box((x+(k-1)*451+t*126,s*3399,-438),(39,19,194),0)
        box((x,s*3270,-1040),(1390,201,231),2,42)
        if i not in (0,3,4,5,6):
            beam((x-693,s*2950,1420),(x+692,s*1980,2430),191,134,0)
    box((x,0,2640),(1256,2660,309),2,62)
    for k in range(9):box((x-498+124*k,0,2810),(76,2380,116),0)
for i in range(12):
    x=-7840+1540*i
    pod(x-39,x+39,0,0,6780,5510,6780,5510,0,.232)
    for s in (-1,1):
        box((x,s*3420,-12),(132,227,2650),1,28)
        for z in (815,526,-737,-1200):
            box((x,s*3555,z),(206,95,126),3 if z==815 else 0,23)
# Massive clamping rings, compression bolts and tangential feed pipes.
name='03 orbital collars'
for x in (-8020,-4380,3810,9970):
    for k,offset in enumerate((-254,0,254)):
        collar(x+offset,0,0,(97,390,97)[k],4080-k%2*126,3710-k%2*126,737,2 if k==1 else 1,40)
    for i in range(32):
        a=i*tau/32
        p=(x,4065*cos(a),3690*sin(a))
        box(p,(731,266,322),3 if i%8==0 else 0,45,(a,0,0))
        for j in (-1,1):
            box((x+j*231,4210*cos(a),3835*sin(a)),(105,74,248),8,18,(a,0,0))
        if i%4==2:box((x,4210*cos(a),3835*sin(a)),(114,42,174),10)
# Long radiator fins with interlaced framework; damaged left wing in the wreck.
for side in (-1,1):
    for lane in range(3):
        name='04 solar collectors'
        x=-14920+1850*lane
        stage='flight' if side==-1 else 'common'
        for j in range(8):
            name="04 outboard" if side<0 and j>lane else "04 solar collectors"
            y=side*(4260+j*1320);z=2270+j*310
            box((x,y,z),(1670,1325,108),11,23,(side*.232,0,0))
            for q in range(5):
                box((x,y+side*(q-2)*242,z+(q-2)*57),(1590,10,153),8)
            for k in (-1,1):box((x+k*827,y,z),(74,1400,173),1,32,(side*.232,0,0))
        if side<0:
            stage='wreck'
            for j in range(1+lane):
                y=-4160-j*1213;z=2190+j*248
                box((x,y,z),(1650,1375,146),6,24,(-.23+.072*j,.06*lane,0))
                for k in (-1,1):beam((x+k*770,y+640,z-220),(x+k*770,y-750,z+132),65,114,3)
        stage='common'
        name="04 collectors root"
        beam((x,side*844,1122),(x,side*4010,2240),560,430,2,97)
# Service trunk, inboard reserve tanks and exposed plumbing.
name='05 transfer piping'
for s in (-1,1):
    for z in (-914,614):
        y=s*2190
        tube([(-17820,49),(-17490,729),(-16720,998),(-10100,998),(-9050,764),(-8720,182)],y,z,8)
        for x in range(-16400,-9120,1375):collar(x,y,z,132,1107,1107,134,3 if x==-16400 else 0)
    for j in range(5):
        z=-1520+j*224
        path([(-20500,s*1660,z),(-16600,s*3520,z),(-9420,s*3520,z),(-8160,s*2510,z)],76,3 if j==2 else 1,10)
    for j in range(13):
        x=-16750+j*627
        beam((x,s*3440,-1600),(x+570,s*3160,1540),98,119,2)
# Strike point y -3900 x -11100 z 380. The skin plate is supplied by the fracture solver.
name='06 shear bay'
box((-11100,-3170,380),(4060,856,2560),6,104)
for i in range(16):
    box((-12962+i*244,-3630,380),(115,102,2290),0,20)
for z in (-861,1621):
    box((-11100,-3740,z),(4210,349,293),3,56)
for i in (-1,1):
    box((-11100+i*1905,-3760,380),(361,310,2410),2,93)
    for j in range(6):box((-11100+i*1905,-3934,1170-j*331),(210,49,105),1)
stage='wreck'
for j in range(49):
    a=tau*j/49
    x=-11100+1580*cos(a);z=380+916*sin(a)
    box((x,-3940-rng.random()*296,z),(rng.uniform(109,445),rng.uniform(390,941),164),rng.choice((0,6,8,1,6,9)),32,(sin(a)*.9,rng.uniform(-.38,.41),cos(a)))
for i in range(7):
    path([(-12900+211*k,-4060-484*sin(pi*k/15),1190-114*i-1420*sin(pi*k/15)) for k in range(16)],48,9 if i%2 else 6)
stage='common'
# Split overhead truss above the habitation wing, plating reveals and cooling fins.
name='06 rail caps'
for i in range(11):
    x=-7070+i*1540
    for side in (-1,1):
        for j in range(4):
            a=V((x-655,side*(2870-268*j),1767+261*j))
            b=a+V((1310,0,0))
            beam(a,b,83,79,2 if j in (0,3) else 8)
            for k in (0,1,2):
                # Seams, sealant beads and heat blanket strips
                box((x+(k-1)*442,side*(2793-269*j),1840+j*262),(434,340,49),1 if i not in (1,9) else 3,10,(-side*.773,0,0))
        for k in range(2):
            beam((x-626+k*1252,side*3070,1542),(x-626+k*1252,side*1800,2813),47,42,0)
        for k in range(7):
            box((x-492+k*164,side*3190,1210),(137,115,101),0 if k%3 else 8,17)
for x in (-7480,-5090,-2700,4470):
    for k in (-1,1):
        for i in range(9):
            box((x+k*793,-4200,571-i*94),(66,24,64),0,8)
            if i%3==1:box((x+k*796,-4217,571-i*94),(46,19,25),10)
        box((x+k*586,-4200,110),(178,53,731),8,16)
        for i in range(7):
            box((x+k*586,-4235,380-i*88),(154,53,57),0,8,(-.44,0,0))
    box((x,-4205,786),(1570,57,102),2,18)
    for i in range(24):box((x-683+i*59,-4240,786),(29,13,84),3 if i%3 else 0,0,(0,-.39,0))
for j in range(4):
    for side in (-1,1):
        box((-18420+j*810,side*4622,1512),(738,427,1184),2 if j%3==0 else 8,123,(0,.13,0))
        for k in range(6):
            box((-18420+j*810,side*4845,1930-k*181),(576,84,91),0,26)
# Engine cradle, vectoring bells and turbine vanes
name='07 drive pack'
pod(-21300,-16400,0,0,7450,6060,5020,4430,2)
for s in (-1,1):
    beam((-20180,s*6430,1590),(-16000,s*2100,310),1670,1710,8,319)
    beam((-20600,s*5880,1670),(-18760,s*2440,2230),635,482,3,93)
    pod(-21710,-16590,s*4040,1100,3220,3700,1950,2100,2,.18,110)
    for i in range(13):
        x=-20700+242*i
        box((x,s*4230,2840-i*88),(174,2030,510),8,63,(0,.29,0))
for en,(x,y,z,r) in enumerate([(-25000,0,1360,1990),(-24650,0,-1810,1460),(-24100,-3930,970,1550),(-24100,3930,970,1550),(-23330,-2860,-1910,1030),(-23330,2860,-1910,1030)]):
    name='08 thrust chamber %02d'%en
    tube([(x,r),(x+1170,r*.84),(x+2130,r*.90),(x+2740,r*1.08),(x+4210,r*1.08),(x+5280,r*.7)],y,z,0,40)
    # Bell interior uses the interior normals of a reversed profile
    def wall(xa,ra,xb,rb):
        def arc(x,r):return [V((x,y+r*cos(i*tau/40),z+r*sin(i*tau/40))) for i in range(40)]
        geo(arc(xa,ra)+arc(xb,rb),[(i,i+40,(i+1)%40+40,(i+1)%40) for i in range(40)],6)
    wall(x,.95*r,x+1200,.72*r)
    wall(x+1200,.72*r,x+2070,.41*r)
    pipe((x+2012,y,z),(x+2300,y,z),r*.45,6,40)
    for t in (0,182,1100,1630,2450,3690,4160):
        R=r*(1.015 if t<300 else .95 if t<2100 else 1.116)
        collar(x+t,y,z,119 if t!=3690 else 285,R,R,161,1 if t in (0,2450) else 3 if t==3690 else 8,28)
    for i in range(20):
        a=i*tau/20
        def point(offset,dr):return (x+offset,y+r*dr*cos(a),z+r*dr*sin(a))
        beam(point(42,1),point(1215,.87),r*.18,87,8,20)
        beam(point(1240,.87),point(2740,1.07),r*.12,57,1)
        if i%2==0:
            beam(point(2780,1.11),point(4040,1.11),137,172,2)
            pipe(point(580,.99),point(2850,1.14),37,3)
            box(point(2980,1.16),(391,43,44),7 if en%2 else 10)
# Interlocking cargo carriers, deck supports and exposed machine labels on the port side.
name='09 outer service row'
for j in range(6):
    x=-7480+2390*j
    if abs(x)<2360:continue
    box((x,-3660,-366),(1850,850,2336),2,123)
    box((x,-4110,161),(1720,165,1010),1,53)
    digits((x,-4196,150),612,'%02d'%(j+4),0)
    for k in (-1,1):
        box((x+k*930,-4110,40),(120,390,2020),3,25,(.17,0,0))
        beam((x+k*969,-4090,-1113),(x+k*969,-2660,-2350),167,172,0,39)
    for i in range(8):
        box((x-739+209*i,-4116,-806),(158,159,640),8,31)
        box((x-739+209*i,-4209,-667),(100,33,231),6)
for x in (-1340,-690,-35,620,1275,1930,2585):
    beam((x,-4420,629),(x,-2840,1663),228,264,0,45)
    beam((x,-4020,132),(x,-2940,-1310),261,325,2,47)
    beam((x,-4040,646),(x+555,-3300,1060),176,125,3,26)
    box((x,-3590,278),(315,940,411),8,72)
for i in range(5):
    pipe((-1770,-3870+i*80,913+i*71),(3050,-3870+i*80,913+i*71),47,3 if i==2 else 0,10)
# Local cabin geometry is logically separate so the whole room can roll.
deckOrigin=V((0,-4540,190))
name='10 service cabin'
stage='deck'
for i in range(13):
    x=-662+224*i
    box((x,0,358),(215,823 if x<1390 else 416,58),2,18)
    box((x,-252 if x<1390 else -106,394),(178,204,24),5 if i%3==1 else 8,10)
    box((x,0,-54),(226,835 if x<1390 else 390,85),0,17)
    if x<=420 or x>=1500:
        y=-393 if x<=420 else -208
        box((x,y,150),(217,67,312),8,17)
        box((x,y-37,126),(196,17,150),1,8)
        box((x,y-49,194),(180,12,9),2)
        for j in range(9):box((x-71+18*j,y-54,98),(10,13,56),0)
    box((x,405 if x<1390 else 168,175),(222,57,428),0,43)
    box((x,-290 if x<1390 else -145,-116),(167,139,107),2,21)
# No rear cover over the playable walk-through.
box((-722,0,132),(63,796,385),0,28)
box((2380,0,113),(57,377,371),1,21)
box((814,-394,55),(496,35,70),2,16)
box((814,-401,281),(480,64,94),8,13)
for x in (625,858,1045):
    box((x,-418,166),(14,46,211),0,4,(0,-.11,0))
for k in (0,1):
    path([(-725,-460,278+k*23),(324,-460,278+k*23),(550,-432,248+k*23),(950,-432,248+k*23)],9,3 if k else 6)
for i in range(16):
    box((-567+i*66,-456,255),(39,31,148),0,7,(0,-.17,0))
digits((-224,-466,114),113,'07',0)
# Surviving pressure collar with a ripped-out transfer lock. No rail, parallel
# wall, LED door jamb or level landing outside. Shape clearances are capsule tested.
stage='breach'
name='11 broken pressure ring'
def torn(t,depth,R):
    return V((1221+R*cos(t)+.083*depth,-389-depth,127+1.04*R*sin(t)-.23*depth))
for i in range(32):
    t=i*tau/32
    if sin(t)<-.67 or i in (2,3,13,14):continue
    u=t+.187
    for k in (0,1):
        R=144+21*k
        pts=lambda v:[torn(v,z,R2) for z,R2 in [(8,R),(8,R+17),(44+k*23,R+17),(44+k*23,R)]]
        join(pts(t),pts(u),2 if k else 8)
    if i%2:
        pipe(torn(t,71,171),torn(t,84,171),7,3 if i%3 else 0,7)
    if 5<i<12:continue
    length=rng.uniform(74,248)
    p=torn(t,36,175)
    q=torn(t,length,211+rng.random()*63)
    beam(p,q,31,13,rng.choice([0,6,2,1]),3)
    a=[p,torn(u,36,182),q+V((0,rng.uniform(-65,74),0)),q+V((11,39,17))]
    hull(a,[(0,1,2),(0,1,3),(2,3,0),(2,3,1)],rng.choice([1,2,6,9]))
for side in (-1,1):
    for j in range(6):
        pts=[]
        for i in range(14):
            t=i/13
            pts.append((1221+side*(174+j*6+76*t)+43*t,-456-260*t,251-215*t*t-(j*15+20)*sin(pi*t)))
        path(pts,3.5+j*.6,3 if j==2 else 6,6)
    for k in range(7):
        box((1221+side*(272+19*k),-474-k*28,93-k*12),(23,158,133),rng.choice((0,1,2,6,9)),7,(-.51,.2*side,-.31*side))
for k in range(22):
    x=1052+15*k
    box((x,-455,345+20*cos(k)),(14,64+rng.random()*81,67+rng.random()*75),6 if k%3 else 0,5,(rng.uniform(-.69,.3),.2,.1))
# Before impact the outer lock is a sealed circular docking collar.
stage='whole'
name='11 docking tube'
pipe((1221,-390,132),(1221,-1250,132),190,2,20)
for y in (-450,-610,-955,-1130,-1250):pipe((1221,y,132),(1221,y-37,132),226,1,20)
pipe((1221,-1287,132),(1221,-1295,132),171,0,20)
# Static pieces of the collapsed lock fan out downhill from the bay.
# Coordinates for this section alone are in terrain space. The broken upper
# deck plate is the footing. Its individual triangles carry real collision.
name='12 sheared deck plates'
stage='rubble'
Q=Mat.Rotation(rad(7.5),3,'Y')@Mat.Rotation(rad(10.5),3,'X')
tr=V((1221,-500,320))-Q@V((1221,-370,0))
def slope(u,k):
    # k across the broken panel, u along; centreline bends where the outer tube sheared.
    return V((1221+48*sin(u*pi*1.3)+k,-486-u*1144,320-361*u+24*sin(2*pi*u)+k*(.18*sin(u*7)-.13)))
for j in range(7):
    u=j/7
    L=-155+rng.uniform(-52,18)
    H=148+rng.uniform(-19,51)
    for i,(a,b) in enumerate([(L,-75),(-75,75),(75,H)]):
        top=[slope(t,k) for t,k in [(u-.003,a),(u-.003,b),(u+.146,b),(u+.146,a)]]
        join([v-V((0,0,24)) for v in top],top,8 if j in (0,1,4) else 0 if j<5 else 5)
    for x in (L+4,H-4):
        if x<0 and j>1:continue
        beam(slope(u,x),slope(u+.14,x),23,28,3 if j%3 else 6,4)
        if j%2==0:beam(slope(u,x),slope(u+.12,x*1.44)+V((0,0,96-j*9)),12,17,0)
    for i in range(4 if j<=4 else 1):
        t=u+.027*i
        if j==2 or (j==3 and i<2):continue
        beam(slope(t,L+32),slope(t+.014,H-30),6,6,2 if i%2 else 0)
for s in (-1,1):
    for j in range(28):
        u=rng.uniform(.11,.99)
        p=slope(u,s*rng.uniform(242,490));p.z*=.44
        box(p,(rng.uniform(57,179),rng.uniform(80,338),rng.uniform(9,34)),rng.choice([6,6,8,2,0,1,9]),5,(rng.uniform(-1.6,1.5),.45,rng.uniform(-1.1,1.1)))
    for j in range(4):
        path([slope(i/15,s*(198+j*17+54*sin(j+i*.34)))+V((0,0,22*sin(i*.65)-18)) for i in range(16)],9 if j==2 else 5,3 if j==1 else 6,6)
# Torn triple skins, gasket strips and foreshortened internal truss webs.
for side in (-1,1):
    for j in range(11):
        u=.055+.085*j
        a=slope(u,side*(188+50*u));b=slope(u+.074,side*(218+80*u))
        if j<7 or side==-1:
            beam(a,b,32,22,2 if j%3 else 8)
            q=b+V((side*(89+20*j),rng.uniform(-18,18),rng.uniform(-185,-52)))
            beam(b,q,13,39,0 if j%3 else 9)
            beam(a,q,15,8,8)
            for g in range(3):
                off=V((side*12*g,8,16*g-16))
                path([a+off,b+off,q+off],3.5,6 if g else 1)
for i in range(4):
    a=slope(.242+i*.157,-152)
    beam(a,a+V((-212,-129,66-i*37)),114,8,8)
# Half a broken connector ring, jammed in the snow with the rest of the former hatch.
for j in range(16):
    t=pi*j/16
    a=lambda v: V((1844+254*cos(v),-1428+117*sin(v),207*sin(v)+44*cos(v)))
    beam(a(t),a(t+pi/16),84,49,1 if j%4 else 3,9)
    beam(a(t)+V((0,0,-42)),a(t+pi/16)+V((0,0,-42)),61,24,0)
box((1869,-1408,74),(376,273,27),2,16,(.39,.35,-.24))
for s in (-1,1):
    for j in range(15):
        u=rng.uniform(.18,.96)
        x=slope(u,s*(204+124*rng.random()))
        x.z=x.z*.26-13.
        q=V((rng.uniform(34,95),rng.uniform(73,145),rng.uniform(38,121)))
        a=[x+V((cos(k*pi/4)*q.x,sin(k*pi/4)*q.y,-.5*q.z)) for k in range(8)]
        b=[x+V((cos(k*pi/4)*q.x*.7,sin(k*pi/4)*q.y*.6,.6*q.z*rng.uniform(.5,1.3))) for k in range(8)]
        join(a,b,5)
detail=out/'Art/FlightDetail.py'
exec(compile(detail.read_bytes(),str(detail),'exec'))
trimfile=out/'Art/TrimVolumes.py'
exec(compile(trimfile.read_bytes(),str(trimfile),'exec'))
# Protect the two habitable volumes from any later external kitbashing.
# Keep all outer brace faces and their collisions outside the pressure walls.
for (st,label),(verts,faces,slots) in groups.items():
    if st not in ('common','wreck'):continue
    for face in faces:
        q=[V(verts[v])-deckOrigin for v in face]
        for lo,hi in [((-628,-343,0),(1350,343,307)),((1340,-118,0),(2340,118,245)),((674,353,0),(920,1288,267)),((-2888,1230,0),(1304,2568,510))]:
            if all(max(p[k] for p in q)>lo[k] and min(p[k] for p in q)<hi[k] for k in range(3)):
                raise ValueError('Deck obstruction in %s: %s'%(label,q))
# Compact groups, not one combined mesh. The same file is the edit source.
scene=bpy.context.scene
scene.unit_settings.scale_length=.01
for kind in ('common','deck','flight','whole','breach','wreck','rubble'):
    coll=bpy.data.collections.new(kind);scene.collection.children.link(coll)
    coll.hide_viewport=kind in ('flight','whole')
    coll.hide_render=coll.hide_viewport
    for (st,label),(v,f,m) in groups.items():
        if kind!=st:continue
        me=bpy.data.meshes.new(label);me.from_pydata(v,[],f);me.update()
        for mat in mats:me.materials.append(mat)
        me.polygons.foreach_set('material_index',m)
        ob=bpy.data.objects.new(label,me);coll.objects.link(ob)
        if kind!='rubble':
            ob.rotation_euler=Q.to_euler()
            ob.location=tr if kind in ('deck','breach','whole') else tr-Q@deckOrigin
scene['vessel_axis_cm']=list(tr-Q@deckOrigin)
scene['hull_basis']=[x for row in Q for x in row]
bpy.context.view_layer.update()
bpy.context.preferences.filepaths.save_version=0
src=out/'Art/ExportArk.py'
bpy.data.texts.load(str(src))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Art/Asteria.blend'))
exec(compile(src.read_bytes(),str(src),'exec'))
