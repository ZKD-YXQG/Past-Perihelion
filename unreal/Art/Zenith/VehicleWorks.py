"""High detail survey package, instrument pods and mechanical interfaces.
The saved Blender project retains each system and the actual motion origins.
"""
# SPDX-License-Identifier: MIT
from Fabric import *
import Fabric as F
chrome=Finish('Hard chrome','b7bab4',.181,.887,1)
spun=Finish('Spun fibre / charcoal','27353c',.58,.217,5)
clay=Finish('Seal / ochre','c56836',.47,.178)
tint=Finish('Glass / solar filter','16283d',.134,.46,3)
brake=Finish('Brake and signal strip','fb492e',.326,.217,9)
scan=Finish('Mapping transducer','68f4ed',.326,.217,10)
nacre=Finish('Ceramic / white edge','e0e0d3',.297,.274)
suit=Finish('Maritime / sand','938775',.528,.108)
ac=Finish('Pulse / deep indigo','424354',.311,.613,1)
def attach(name,label):
    F.current=parts[name];piece(label)
def fastener(p,axis,r,mat=slate):
    p,axis=V(p),V(axis)
    cyl(p,axis,r,.329*r,mat,12)
    cyl(p+axis*.25*r,axis,r*.717,.391*r,chrome,6)
    cyl(p+axis*.471*r,axis,r*.317,.101*r,iron,6)
def braid(start,end,r,cover,caps):
    a,b=V(start),V(end)
    d=b-a
    rod(a,b,r,cover,12)
    for factor in [.052,.123,.874,.953]:
        cyl(a+factor*d,d,1.221*r,.674*r,caps,16,.017*r)
def conduit(curve,r,coat):
    tube(curve,r,coat,14)
    for u,v in [(curve[0],curve[1]),(curve[-1],curve[-2])]:
        p,q=V(u),V(v)
        cyl(.75*p+.25*q,q-p,1.45*r,1.75*r,brass,12)
def decal(p,across,up,txt,h,m):
    # Blended Bfont geometry baked to triangles, not mipmapped labels.
    font=bpy.data.curves.new('Serial','FONT')
    font.body=txt;font.size=h;font.align_x='CENTER';font.align_y='CENTER'
    font.space_character=1.16;font.resolution_u=3
    ob=bpy.data.objects.new('Local engraving',font)
    bpy.context.scene.collection.objects.link(ob)
    me=ob.to_mesh()
    try:
        me.calc_loop_triangles()
        pts=[V(p)+V(across)*v.co.x+V(up)*v.co.y for v in me.vertices]
        surface(pts,[tuple(t.vertices) for t in me.loop_triangles],m)
    finally:
        ob.to_mesh_clear()
        bpy.data.objects.remove(ob,do_unlink=True)
        bpy.data.curves.remove(font)
def coil(start,end,r,wire,turns,m):
    a,b=V(start),V(end);u,v,_=axes(b-a);n=turns*14
    tube([mix(a,b,j/n)+r*(cos(tau*j/14)*u+sin(tau*j/14)*v) for j in range(n+1)],wire,m,7)

def badger():
    attach('Badger','Wide-field navigation bar')
    # Raised optical head above the forward pressure seal. Slender
    # bridge members return to the structural windshield rails.
    for s in [-1,1]:
        tube([(.638,1.363*s,4.031),(.619,1.412*s,4.174),(.797,1.429*s,4.244),
            (2.206,1.411*s,4.213),(2.422,1.367*s,4.127),(2.583,1.307*s,3.891)],.038,iron,14)
        box((2.057,s*1.35,4.128),(.361,.236,.247),slate,.047,I,2)
        for j in range(3):
            cyl((2.376,s*(.523+.225*j),4.264),X,.098,.231,iron,22,.016)
            lens((2.51,s*(.523+.225*j),4.264),X,.09,light if j==0 else glass)
        conduit([(2.408,1.107*s,4.233),(2.513,1.329*s,4.277),(2.292,1.49*s,4.286),
              (1.633,1.483*s,4.269),(1.522,1.413*s,4.109)],.021,clay)
        for j in range(5):
            fastener((.853+j*.279,s*1.419,4.262),Z,.023)
    loft([(2.113,2.511,4.052,4.223,.041),(2.21,2.926,4.141,4.381,.067),
          (2.378,2.771,4.141,4.387,.064),(2.435,2.432,4.175,4.348,.044)],iron,3)
    box((2.246,0,4.392),(.324,1.765,.069),nacre,.021,ry(-4))
    for j in range(13):
        box((2.473,(j-6)*.057,4.256),(.104,.039,.128),scan if j%3 else midnight,.008)
    piece('Dorsal service port')
    cyl((.933,0,4.124),Z,.591,.095,slate,48,.028)
    ring((.933,0,4.171),Z,.538,.074,.073,pearl,56,.022)
    ring((.933,0,4.202),Z,.454,.046,.063,iron,48,.013)
    bolts((.933,0,4.217),Z,.499,.023,iron,16)
    cyl((.933,0,4.191),Z,.408,.044,sea,46,.013)
    box((.933,0,4.23),(.174,.366,.072),paint,.019)
    for sign in [-1,1]:
        box((1.477,.221*sign,4.192),(.21,.172,.143),ash,.031)
        cyl((1.442,.222*sign,4.252),Y,.051,.233,iron,18)
    piece('Cargo pod / circulation and pressure')
    # Rear power cubicles have different sized doors and caught straps.
    for k in range(2):
        x=-2.64+k*1.014
        for sign in (-1,1):
            y=sign*.547
            box((x,y,3.524),(.839,.868,.083),slate,.021)
            topC=clay if k and sign<0 else greige
            box((x,y,3.582),(.787,.793,.083),topC,.031)
            box((x,y,3.62),(.617,.633,.027),iron,.009)
            for j in range(8):
                box((x+.0685*(j-3.5),y,3.641),(.037,.533,.049),ash,.008,ry(-32))
            for sy in (-1,1):
                box((x+.337,y+sy*.292,3.632),(.057,.143,.047),iron,.012)
                for dx in [-1,1]:cyl((x+dx*.341,y+sy*.339,3.656),Z,.018,.021,zinc,8)
    for s in [-1,1]:
        a=V((-2.04,1.416*s,3.652))
        braid(a-X*1.201,a+X*1.338,.063,soot,brass)
        for j in range(13):
            x=-3.107+.168*j
            cyl((x,s*1.417,3.646),X,.073,.058,chrome,14)
        for y in [1.192,1.617]:
            conduit([(-3.611,y*s,3.414),(-3.484,y*s,3.719),(-2.939,y*s,3.718),
                    (-1.44,y*s,3.814),(-1.27,1.314*s,3.704),(-1.122,1.04*s,3.537)],.036,copper if y>1.4 else rubber)
        for j in range(4):
            x=-.668-j*.731
            box((x,s*1.991,2.312),(.537,.029,.071),slate,.011)
            for q in [-1,1]:
                box((x+.23*q,s*2.021,2.357),(.047,.021,.247),zinc,.007)
                fastener((x+.23*q,s*2.042,2.341),s*Y,.023)
        # Human scale inspection grips and capillary hose mounted to the hull.
        for j in range(7):
            x=-3.196+j*.416
            cyl((x,s*1.947,3.241),Z,.037,.562,slate,12)
            cyl((x,s*1.947,3.518),X,.057,.105,paint,12)
        braid((-3.463,1.997*s,2.696),(-.39,1.997*s,2.696),.047,iron,brass)
        for j in range(10):
            box((-3.291+j*.302,1.998*s,3.022),(.229,.093,.035),chrome,.011)
    piece('Tail ramp, interlocks and level sensing')
    for s in (-1,1):
        box((-4.14,s*.944,2.792),(.132,.123,1.214),slate,.021)
        for z in [2.288,3.169]:
            cyl((-4.189,.927*s,z),Z,.075,.239,chrome,16)
            for u in [-1,1]:cyl((-4.189,.927*s,z+.091*u),Z,.088,.039,soot,16)
        box((-4.137,1.277*s,2.779),(.096,.379,.827),soot,.027)
        for k in range(8):
            box((-4.207,s*1.278,2.477+k*.085),(.061,.312,.042),brake if k<5 else greige,.008)
        conduit([(-3.464,s*1.522,1.276),(-3.667,s*1.686,1.447),(-4.012,s*1.712,1.722),
                (-4.089,s*1.719,2.284),(-4.072,1.698*s,3.079),(-3.914,1.667*s,3.417)],.033,iron)
        # Larger silhouette at the cargo deck: upright harness, side lamps.
        tube([(-3.891,s*1.382,3.459),(-3.844,s*1.52,3.77),(-3.606,s*1.529,3.928),
             (-2.926,s*1.542,3.89),(-2.73,s*1.493,3.43)],.06,iron,16)
        box((-3.789,s*1.534,3.754),(.172,.128,.127),paint,.032)
        for j in range(5):
            box((-4.24,s*(1.098+j*.12),1.915),(.08,.049,.173),paint if j%2 else soot,.012,rx(s*23))
        fastener((-4.231,s*1.5,1.747),-X,.066)
        braid((-4.069,.53*s,1.244),(-3.478,1.429*s,1.233),.064,iron,zinc)
    box((-4.114,0,3.353),(.198,2.971,.118),iron,.046)
    for k in [-1,1]:box((-4.219,k*.614,3.351),(.037,.857,.064),brake,.011)
    box((-4.129,0,2.526),(.043,1.235,.136),midnight,.018)
    decal((-4.159,0,2.525),-Y,Z,'MORROW    /    RM  36',.096,nacre)
    box((-4.161,0,1.418),(.192,1.366,.448),soot,.06)
    for j in range(3):
        lens((-4.262,(j-1)*.384,1.471),-X,.094 if j!=1 else .148,glass if j else scan)
    piece('Puncture-resistant side pads')
    for row,(x,y) in enumerate(((2.943,1.993),(-.723,2.021),(-2.929,2.015))):
        for s in [-1,1]:
            for side in [-1,1]:
                p=V((x+.637*side,s*(y+.039),1.747))
                box(p,(.246,1.022,.102),slate,.032)
                box(p+Y*s*.478+Z*.044,(.121,.141,.114),paint,.021,ry(31*side))
                for j in range(5):box(p+V((0,.19*(j-2),.064)),(.084,.093,.039),rubber)
            braid((x-.614,s*(y+.412),1.819),(x+.614,s*(y+.412),1.819),.027,iron,chrome)
            for j in range(15):
                box((x+(j-7)*.068,s*y,1.814),(.028,.611,.025),greige)
            box((x-.931,s*y,.703),(.177,.846,.126),soot,.023)
            for j in (-1,1):cyl((x-.942,s*y+.353*j,.704),X,.047,.199,chrome,10)
            rail((x+.171,1.049*s,.989),(x+.438,1.661*s,1.516),.147,.116,slate)
            coil((x+.172,1.416*s,1.148),(x+.457,1.607*s,1.623),.115,.031,6,paint)
    attach('Badger','Timebase / shock isolation rack')
    for x in (-3.09,-2.07):
        for y in (-.373,.373):
            box((x,y,3.524),(.197,.21,.037),iron,.008)
            cyl((x,y,3.556),Z,.079,.045,rubber,16,.009)
            cyl((x,y,3.589),Z,.073,.034,chrome,16,.004)
        box((x,0,3.62),(.217,1.111,.052),iron,.012)
        for side in (-1,1):
            box((x,.551*side,3.694),(.111,.078,.157),paint,.011)
            cyl((x,.593*side,3.72),Y,.036,.041,chrome,12)
    box((-2.601,0,3.659),(1.437,.968,.028),midnight,.009)
    for y in [-.55,.55]:
        tube([(-2.261,y,3.616),(-1.857,y,3.663),(-1.678,y,3.671),(-1.453,y,3.617),
            (-1.233,y,3.589)],.034,spun,12)
    attach('BadgerEye','Launch ferrule')
    for z,r,h,m in [(.431,.221,.091,chrome),(.531,.17,.11,iron),(.593,.211,.044,paint)]:
        cyl((0,0,z),Z,r,h,m,32,.012)
    ring((0,0,.627),Z,.193,.064,.051,iron,32,.007)
    cyl((0,0,.643),Z,.126,.011,scan,32)
    attach('BadgerEye','Twin monochromators')
    for side in [-1,1]:
        ring((0,.581*side,0),Y,.244,.076,.063,iron,24)
        lens((0,.631*side,.002),Y*side,.166)
        for j in range(11):
            a=rz(16.36*j+90.*side)
            box(a@V((.324,0,.267)),(.082,.028,.114),slate,.008,a)
        rod((-.222,side*.437,.21),(-.261,side*.463,.517),.014,iron)
        cyl((-.26,side*.465,.538),Z,.023,.055,brake if side<0 else scan,10)
    for k,s in enumerate((-1,1)):
        attach('Wheel'+str(k),'Bead locks and tyre pressure regulator')
        for r,y,m in [(.679,.297,rubber),(.643,.334,soot),(.532,.373,rubber),(.486,.423,iron),
                      (.424,.462,brass),(.312,.496,chrome)]:
            ring((0,y*s,0),Y,r,.029,.026,m,72,.006)
        for j in range(18):
            a=ry(j*20.)
            cyl(a@V((0,s*.464,.381)),Y,.027,.049,iron,10)
            cyl(a@V((0,s*.498,.381)),Y,.018,.021,zinc,6)
            box(a@V((0,s*.517,.262)),(.043,.046,.123),iron,.009,a@ry(18))
            box(a@V((0,s*.358,.573)),(.074,.029,.019),ash if j in [0,1] else soot,0,a)
        ring((0,s*.559,0),Y,.19,.038,.047,copper,40,.009)
        bolts((0,s*.572,0),Y,.163,.019,iron,9)
        number((-.08,.611*s,-.037),-s*X,Z,'36',.082,ash)
    part('ZArm',group=parts['Badger'].group)
    rod((0,0,0),(1,0,0),.077,chrome,18)
    cyl((.331,0,0),X,.117,.616,iron,18,.026)
    cyl((.112,0,0),X,.173,.149,paint,18,.023)
    for x in [.536,.581,.626]:cyl((x,0,0),X,.142,.022,slate,16)
    for x in [.019,.981]:sphere((x,0,0),(.117,.121,.12),iron,14,7)

def airfoil(mount,hand,index):
    # Exposed fan blade. Swept leading edge and a continuous twisted chord,
    # tapering to a rounded tip and clearing the blade cage by over 45 mm.
    rings=[]
    for k in range(12):
        f=k/11
        r=.324+1.439*f
        y=hand*(.021+.212*f*f)
        width=.104+.139*math.sin(pi*(.158+.744*f))
        tilt=hand*radians(31.7-15.8*f)
        curve=[]
        for step in range(16):
            a=tau*step/16
            chord=width*.51*cos(a)
            bend=.017*math.sin(pi*step/8)*(1.-.301*cos(a))
            z=.029-.041*f+.017*f*f
            curve.append(mount@V((r,y+chord*cos(tilt)-bend*sin(tilt),z+chord*sin(tilt)+bend*cos(tilt))))
        rings.append(curve)
    join(rings,[iron if index%3 else slate]*10+[paint],smooth=True)
def heron():
    attach('Heron','Inset canopy / pressure hoop')
    for s in [-1,1]:
        # Gaskets, seam fasteners, IR strip, flush mirror pods.
        hoop=[(.094,.742*s,3.363),(.764,.801*s,3.431),(1.826,.911*s,3.416),
             (2.161,1.037*s,3.283),(3.341,.954*s,2.745),(3.908,.767*s,2.266),(4.191,.57*s,1.971)]
        tube(hoop,.028,midnight,12)
        for p in hoop[::2]:cyl(p,Z,.037,.031,chrome,10)
        box((1.317,1.341*s,1.571),(1.356,.138,.163),iron,.042,rz(-s*3.71))
        box((1.312,1.428*s,1.577),(1.127,.052,.043),scan,.009,rz(-s*3.71))
        # External cowl curls under the pressure cell.
        tube([(3.967,s*.916,1.669),(3.582,1.149*s,1.468),(3.167,1.273*s,1.257),
            (2.763,1.321*s,.847),(2.123,1.271*s,.611)],.049,greige,14)
        coil((.432,1.64*s,2.12),(.432,1.99*s,2.12),.354,.023,6,copper)
        for a in [-1,1]:
            for dx in [-.094,.094]:
                pipe=[(.45+a*.48+dx,1.273*s,1.783),(.443+a*.66+dx,1.542*s,1.874),
                     (.456+a*.78+dx,1.862*s,2.122),(.457+a*.89+dx,2.274*s,2.141)]
                tube(pipe,.036,iron if dx>0 else copper,10)
            for j in range(4):
                box((.512+a*.871,s*(1.522+.15*j),2.167),(.256,.067,.078),slate,.011,rz(-s*a*12.))
        # Shape the rear spine around the paired discharge nozzles.
        p=V((-2.93,s*.644,2.481))
        tube([p+V((.941,s*.156,.256)),p+V((-.037,s*.024,.133)),p+V((-.664,-s*.128,-.075)),
              p+V((-1.221,-s*.244,-.23))],.096,iron,16)
        for i in range(3):
            cyl(p+V((.18-.369*i,s*(.031-.061*i),.166-.094*i)),(1,.19*s,.24),.113,.147,paint if i==1 else chrome,16)
        for i in range(9):
            box((-2.78-i*.144,s*(.772-.056*i),2.483-.029*i),(.088,.284,.231),
                slate if i%2 else iron,.019,ry(-16)@rz(21*s))
        # Access panels and gimbal shrouds in the lower skids.
        cyl((.127,s*1.961,.367),X,.138,1.237,sea,24,.04)
        for i in [-1,0,1]:ring((.137+i*.395,s*1.961,.367),X,.154,.029,.064,zinc,24)
        for x in [-.721,1.869]:
            cyl((x,s*1.981,.377),X,.141,.469,slate,24,.04)
            box((x,s*1.981,.241),(.354,.211,.09),rubber,.036)
    piece('Sonic rake / twin nozzle liners')
    for k in [-1,1]:
        p=V((-5.021,k*.357,1.798))
        for j in range(24):
            a=rx(15*j)
            box(p+a@V((-.106,.273,0)),(.241,.069,.036),iron if j%3 else zinc,.009,a@rz(8.))
            if j%3==0:rod(p+a@V((-.17,.268,0)),p+a@V((.224,.321,0)),.016,copper,8)
        ring(p-X*.186,X,.238,.029,.04,scan,44)
        ring(p-X*.083,X,.233,.012,.014,brass,44)
        q=V((-4.214,1.842*k,2.299))
        for i in [-1,1]:
            braid(q+V((.678,.209*k,.033*i)),q+V((-.189,.284*k,.076*i)),.066,iron,zinc)
        cyl(q+V((-.052,.53*k,-.056)),Y,.117,1.702,slate,20,.038)
        # Servo slots on the vertical fins and nav antennae on the tips.
        tube([(-4.3,k*1.854,2.866),(-4.638,k*2.062,3.047),(-5.199,k*2.31,3.417)],.029,iron)
        tube([(-5.345,k*2.333,3.631),(-5.397,k*2.324,3.742),(-5.701,k*2.361,3.836)],.018,slate)
        for i in range(3):
            box((-5.16+.113*i,(2.307-.019*i)*k,3.325-.032*i),(.059,.111,.239),nacre,.008,ry(-27))
    decal((-1.93,0,2.888),-Y,X,'E-14    /    HERON',.109,iron)
    piece('Nose datalink and landing lamps')
    for s in [-1,1]:
        cyl((4.429,.463*s,1.551),X,.222,.391,ash,22,.034)
        ring((4.661,.472*s,1.551),X,.214,.042,.118,slate,26)
        lens((4.681,.472*s,1.551),X,.154)
        box((4.796,.193*s,1.476),(.142,.332,.118),soot,.033)
        for i in range(3):box((4.872,s*(.097+.091*i),1.482),(.04,.063,.066),light,.01)
    for k,s in enumerate((-1,1)):
        attach('Duct'+str(k),'Cover plates and winding bars')
        for z,r,m in [(.363,2.057,chrome),(.39,1.966,iron),(.29,1.872,zinc),(-.33,2.029,slate),(-.384,1.944,copper)]:
            ring((0,0,z),Z,r,.041,.032,m,96,.007)
        for j in range(48):
            rot=rz(7.5*j+3.75)
            p=rot@V((1.992,0,.388))
            box(p,(.071,.193,.033),iron if j%3 else greige,.009,rot)
            box(p+rot@V((-.121,0,-.112)),(.064,.139,.063),scan if j%6==0 else brass,.009,rot@ry(-33))
            if j%2==0:
                cyl(p+rot@V((.076,0,.001)),Z,.024,.033,iron,8)
            if j%3==1:
                a=rot@V((2.211,0,-.109))
                box(a,(.072,.637,.146),midnight,.028,rot)
                for i in range(6):
                    box(a+rot@V((.041,(i-2.5)*.087,0)),(.039,.041,.12),slate,.011,rot@rx(9))
        for j in range(12):
            a=rz(30*j)
            rod(a@V((.301,0,.337)),a@V((1.884,-.291,.334)),.017,zinc,10)
            for i in [-1,1]:
                box(a@V((1.941,i*.101,.397)),(.156,.061,.036),iron,.009,a)
        for r in [.735,1.116,1.536]:
            ring((0,0,.361),Z,r,.021,.026,iron,92,.004)
        ring((0,0,.412),Z,.31,.039,.05,brass,48)
        ring((0,0,.451),Z,.245,.037,.043,nav,48)
        attach('Fan'+str(k),'Twisted aerofoils')
        for j in range(15):airfoil(rz(24*j),s,j)
        ring((0,0,.019),Z,.437,.067,.097,iron,68,.011)
        bolts((0,0,.088),Z,.401,.021,zinc,15)
        attach('Heron','Rear servo clevises')
        for off in (.107,.517,1.054):
            yy=(2.159+off)*s
            xx=-4.179-.292*off
            rail((-3.832,yy,2.148),(xx,yy,2.148),.061,.091,greige)
            cyl((xx,yy,2.146),Y,.083,.128,slate,14)
        part('ZElevon'+str(k),(-4.179,s*2.159,2.149),parts['Heron'].group)
        # All-moving outboard tabs hinged behind the fixed portion.
        plate([(0,.144*s,0),(-.387,s*1.246,0),(-.697,s*1.246,0),
               (-.511,s*.438,0),(-.387,-.17*s,0)],-Z,.078,slate)
        box((-.489,s*1.209,.017),(.261,.129,.079),paint,.011)
        cyl((-.201,.598*s,0),Y,.058,1.17,slate,16)
        for i in range(8):
            box((-.239-i*.026,(.19+i*.116)*s,.033),(.23,.046,.034),zinc,.004)

def petrel():
    attach('Petrel','Hydrophone cages')
    # A towed sensor on a screened stern cradle and recoverable floats.
    for d in (-1,1):
        x,y=-4.684,d*.731
        for j in [-1,1]:
            p=V((x,y+j*.233,1.24))
            box(p,(.514,.137,.146),slate,.037)
            rail(p,p+V((-.061,-j*.083,.303)),.067,.062,iron)
        lathe((x,y,1.491),X,[(-.454,.076),(-.396,.141),(-.216,.171),(.256,.181),(.487,.126),(.611,.071)],
              [soot,greige,paint,greige,slate],36)
        for j in (-1,1):
            ring((x+.218*j,y,1.491),X,.199,.066,.114,iron,30,.021)
        lens((x-.462,y,1.491),-X,.073,scan)
        braid((x+.545,y,1.492),(x+.81,.42*d,1.797),.028,rubber,zinc)
        conduit([(-4.078,d*1.132,1.306),(-4.841,d*1.263,1.273),(-5.143,d*1.344,.967),
            (-5.241,d*1.318,.523),(-5.271,d*1.398,.321)],.055,paint)
        # Maritime rub rail with metal inserts and drain slots.
        for i in range(16):
            h=-3.571+.43*i
            z=.988+(h+4.)*.027
            box((h,2.232*d,z),(.384,.098,.127),iron,.021)
            box((h,2.292*d,z),(.298,.047,.048),ash,.013)
            cyl((h-.157,2.281*d,z+.114),Y,.023,.054,chrome,10)
        for j,(hx,hy,hz) in enumerate([(-2.881,2.124,1.461),(-1.49,2.134,1.492),
             (1.383,2.134,1.558),(3.599,1.986,1.544)]):
            hy*=d
            lathe((hx,hy+.169*d,hz),Z,[(-.394,.061),(-.316,.136),(.143,.139),(.217,.067)],soot if j%2 else suit,22)
            for h in [-.226,-.031]:ring((hx,hy+.169*d,hz+h),Z,.147,.031,.039,slate,22,.006)
            tube([(hx,hy+.169*d,hz+.195),(hx+.091,hy+.144*d,hz+.316),
                  (hx+.189,hy,hz+.347),(hx+.23,hy,hz+.214)],.012,greige,10)
        for j in [0,1]:
            x=2.97+j*.758
            cyl((x,1.661*d,1.413),Z,.161,.167,iron,20,.021)
            box((x,1.65*d,1.526),(.48,.092,.073),chrome,.019)
            bolts((x,1.661*d,1.513),Z,.129,.018,slate,6)
        for i in [-1,1]:
            q=V((-4.317,d*1.419,3.36))
            box(q+V((.076,.087*i,0)),(.369,.153,.286),iron,.023)
            cyl(q+V((.079,.169*i,0)),Y,.096,.068,chrome,16)
            tube([q+V((.044,.078*i,.097)),(-4.063,1.493*d,3.244),(-3.72,1.693*d,2.904),
                  (-3.13,d*1.793,2.426),(-2.911,1.768*d,1.348)],.027,rubber)
    piece('A-frame sheaves')
    for y in [-1.19,-.41,.41,1.19]:
        ring((-4.732,y,3.284),Y,.224,.063,.141,iron,36)
        cyl((-4.732,y,3.283),Y,.119,.186,slate,24,.027)
        for a in [-1,1]:
            box((-4.717,y+.091*a,3.322),(.317,.052,.519),greige,.047,ry(14))
            cyl((-4.732,y+.128*a,3.282),Y,.069,.057,iron,16)
        rod((-4.906,y,3.264),(-4.167,y,2.061),.018,suit,10)
        rod((-4.73,y,3.461),(-3.493,y,2.148),.022,iron,10)
    for t in [-1,1]:
        reel=V((-3.841,1.302*t,2.145))
        ring(reel,Y,.412,.112,.138,ash,42,.024)
        bolts(reel+Y*.088*t,Y,.339,.033,chrome,12)
        for each in range(20):
            a=ry(18*each)
            box(reel+a@V((0,0,.42)),(.073,.133,.064),brass,.012,a)
        tube([(-1.667,1.179*t,1.261),(-1.76,1.231*t,1.654),(-1.982,1.348*t,1.682),
              (-2.691,1.349*t,1.682),(-2.767,1.331*t,1.299)],.039,slate,12)
        p=V((-.417,1.18*t,3.423))
        box(p,(1.227,.193,.09),iron,.034)
        for i in range(6):
            box(p+V((.201*(i-2.5),0,.067)),(.173,.166,.089),greige if i in [0,5] else slate,.028)
        for x in [-.996,.102]:
            cyl((x,t*1.18,3.48),Z,.084,.154,slate,16,.034)
            sphere((x,t*1.18,3.596),(.066,.066,.057),warm if t==1 else led,18,9)
    piece('Gimballed sky eye')
    for y in [-.673,.673]:
        cyl((1.642,y,3.446),Z,.234,.198,iron,26,.027)
        sphere((1.642,y,3.546),(.209,.209,.181),pearl,30,13)
        lens((1.831,y,3.563),X,.071)
    for k in range(4):
        p=V((1.344,0,3.497))
        r=rz(90*k)
        box(p+r@V((.303,0,.017)),(.233,.278,.121),sea,.027,r)
    for s in [-1,1]:
        tube([(.633,.52*s,3.486),(.899,.811*s,3.624),(1.191,.942*s,3.568),
              (1.739,.946*s,3.539),(1.916,.803*s,3.368)],.021,copper,10)
        p=V((2.817,.479*s,2.327))
        rod(p,p+V((-.201,.341*s,.491)),.021,slate)
        rod(p+V((-.219,.37*s,.549)),p+V((-.139,-.464*s,.458)),.029,rubber)
        cyl(p,X,.041,.083,slate,14)
    piece('Transom identification plate')
    box((-4.861,0,.908),(.168,1.52,.333),sea,.043)
    decal((-4.954,0,.911),-Y,Z,'C-08    /    P E T R E L',.116,pearl)
    for d in (-1,1):
        cyl((-4.917,d*.675,.911),X,.048,.121,greige,14)
        box((-4.947,d*1.091,.942),(.103,.391,.136),iron,.029)
        for i in [-1,0,1]:box((-5.013,d*1.091+i*.111,.938),(.044,.087,.093),brake,.013)
    attach('Scanner','Slotted antenna')
    for s in (-1,1):
        for i in range(14):
            box((.198,s*(.142+i*.05),.014),(.026,.017,.1),iron,.003)
        for i in [0,1]:
            cyl((0,s*(.31+.56*i),.109),Z,.038,.063,slate,12)
        box((0,.912*s,0),(.199,.179,.212),greige,.036)
        cyl((0,.927*s,.179),Z,.041,.167,slate,14)
        cyl((0,.927*s,.271),Z,.047,.058,scan,14)
    ring((0,0,.109),Z,.277,.06,.089,brass,30,.02)
    part('ZWaterjet',(-5.973,0,.068),parts['Petrel'].group)
    # Two separately gimballed steering tubes. The screw turns inside the ring.
    lathe(O,X,[(-.491,.364),(-.427,.388),(-.082,.396),(.116,.355),(.117,.298),(-.388,.29),(-.49,.337)],
          [zinc,slate,iron,rubber,soot,iron,chrome],44,True)
    ring((-.162,0,0),X,.416,.078,.097,paint,46,.024)
    ring((-.399,0,0),X,.399,.066,.041,brass,42,.003)
    for d in [-1,1]:
        cyl((-.136,d*.387,0),Y,.127,.117,zinc,18)
        box((-.307,d*.396,-.168),(.258,.051,.368),slate,.034,ry(18))
        rod((-.277,d*.421,.061),(-.426,d*.37,-.316),.028,iron)
    part('ZScrew',(-6.258,0,.068),parts['Petrel'].group)
    cyl(O,X,.094,.271,copper,24,.032)
    for i in range(7):
        r=rx(i*360./7)
        plate([r@V(p) for p in [(-.012,.051,0),(.041,.159,-.046),(.066,.244,-.04),
             (.023,.266,.032),(-.038,.218,.081),(-.062,.091,.044)]],X,.021,chrome)
if 'Badger' in parts:badger()
if 'Heron' in parts:heron()
if 'Petrel' in parts:petrel()
