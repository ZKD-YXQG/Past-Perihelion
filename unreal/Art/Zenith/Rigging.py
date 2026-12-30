"""Field rig. Four non-interchangeable bearing plates and eight oil/gas legs.
Mount coordinates come from the rendered ship. +Y is always outboard on a pod.
"""
# SPDX-License-Identifier: MIT
from Fabric import *
from Soundings import ship,side,top
bay='10  /  Rescue gantry'
part('Lifter',group=bay)
piece('Compressed gas plenum')
lathe(O,Z,[(-8.74,15.34),(-5.29,15.62),(-1.234,17.456),(6.147,16.987),(10.938,15.227),
           (14.696,13.88),(18.974,8.997),(19.418,6.82)], [iron,slate,sea,pearl,pearl,greige,iron],72)
for h,r,m in [(-6.11,15.923,paint),(.132,17.269,slate),(5.313,17.226,slate),(10.899,15.627,paint),
              (16.83,11.711,iron),(19.441,6.611,sea)]:
    ring((0,0,h),Z,r,.78,.956,m,72,.146)
for j in range(24):
    a=rz(15*j)
    v=a@V((17.611,0,2.845))
    box(v,(.573,3.631,4.47),pearl if j%3!=0 else ash,.171,a)
    if j%3!=0:
        for k in range(3):
            box(v+a@V((.33,0,k*.827-.88)),(.093,2.445,.258),iron,0,a)
    else:
        box(v+a@V((.34,0,0)),(.117,2.48,.515),nav,0,a)
    if j%2==0:
        tube([a@V(p) for p in [(11.72,0,-12.662),(16.223,0,-8.28),(16.986,0,-4.381),
            (17.936,0,-2.72),(17.936,0,2.121)]],.441,copper)
        collar(a@V((15.767,0,8.533)),a@V((10.929,0,17.203)),.37,slate)
piece('Expansion skirt')
lathe(O,Z,[(-18.199,14.34),(-17.717,14.93),(-14.17,13.191),(-11.667,10.56),(-8.724,11.812),
       (-8.723,8.377),(-11.77,8.792),(-14.426,11.711),(-18.12,13.28)], [iron,slate,iron,iron,iron,soot,soot,soot,iron],76,True)
for j in range(4):ring((0,0,-16.871+j*1.472),Z,14.991-1.112*j,.92,.294,slate,76,.03)
cyl((0,0,-9.439),Z,8.679,.697,rubber,72)
ring((0,0,-10.221),Z,7.117,1.59,.487,nav,72)
for j in range(3):grill((0,(j-1)*3.2,19.912),8.73,3.033,slate,I,11)

piece('Outboard knee journals')
for d in (-1,1):
    x=21.37*d
    # Each pin is outside the maximum 17.94 m radius of the plenum.
    box((d*17.334,.87,-1.61),(3.286,13.692,6.37),iron,.763,I,2)
    box((d*17.731,.89,1.456),(3.474,13.213,1.33),ash,.46)
    for y in (-.913,5.913):
        rail((16.33*d,y,1.221),(x,y,-2.93),1.919,3.269,slate)
        rail((15.23*d,y,-5.821),(x,y,-2.93),1.92,2.463,iron)
        cyl((x,y,-3.08),Y,2.53,1.758,slate,36,.262)
        cyl((x,y+(1. if y>2 else -1.),-3.08),Y,1.953,.475,greige,36,.146)
        ring((x,y+(1.212 if y>2 else -1.212),-3.08),Y,1.627,.39,.27,paint,40,.031)
        bolts((x,y+(1.297 if y>2 else -1.297),-3.08),Y,1.06,.132,iron,12)
    for a in [-1,1]:
        p=V((x,2.5+a*2.99,-3.08))
        rail(p+V((-d*3.65,3.042*a,-2.37)),p,1.348,1.433,ash)
        cyl(p,Y,.793,1.21,zinc,20)
    # Fixed service eye for the diagonal fold cylinder.
    rod((d*16.8,5.189,-4.19),(d*24.1,6.84,-1.12),.731,iron,18)
    cyl((d*23.93,6.84,-1.124),Y,1.133,2.126,iron,22,.154)
    cyl((d*23.93,7.889,-1.124),Y,.651,.477,paint,20)
    tube([(x,6.711,-3.026),(x,8.84,-3.026),(d*19.251,9.21,-2.71),
          (d*15.287,8.906,-.912),(d*15.,8.94,4.516)],.286,copper,14)
piece('Double tongue')
for d in (-1,1):
    # Capture tongues enter a window between the tapered rails. No solid
    # box is translated into the hull to make the joint disappear.
    x=12.8*d
    box((x,-15.36,4.7),(5.715,12.183,4.367),iron,.675)
    box((x,-24.813,4.7),(4.148,6.484,3.299),slate,.511)
    for z in [-1,1]:
        box((x,-22.42,4.7+1.53*z),(3.291,8.885,.587),brass,.223)
    rail((x,-19.407,4.896),(d*16.883,4.682,-.871),2.459,2.652,slate)
    rail((x,-20.139,5.127),(d*7.283,-11.456,13.224),2.36,2.488,greige)
    cyl((x,-18.826,6.761),Z,1.12,.619,paint,20,.089)
    for b in [-.67,.67]:
        collar((x+b,-19.566,7.34),(x+b,-11.342,10.119),.398,iron,brass)
    tube([(x,-21.244,3.552),(x,-16.038,.261),(12.862*d,-12.51,-3.28),(d*14.1,-9.81,-4.1)],.414,copper,14)
    for r in (-1,1):
        a=rz(45*r+90*d)
        eye=a@V((12.25,0,14.386))
        box(eye,(2.426,3.349,1.726),slate,.427,a,2)
        ring(eye+Z*1.032,a@Y,.777,.356,.676,paint,24,.073)
piece('Dorsal intake')
for h,r,m in [(19.537,6.19,iron),(19.981,5.486,ash),(20.327,5.112,slate)]:
    ring((0,0,h),Z,r,.694,.677,m,64,.147)
for d in range(24):
    a=rz(d*15.)
    box(a@V((3.021,0,20.262)),(3.44,.281,.366),zinc,.081,a@rx(34))
    cyl(a@V((5.141,0,20.592)),Z,.101,.171,iron,8)
cyl((0,0,20.188),Z,1.522,.941,iron,42,.176)
ring((0,0,20.642),Z,1.26,.307,.241,paint,46,.07)
piece('Purge jackets')
for j in range(12):
    a=rz(15+30*j)
    tube([a@V(p) for p in [(14.851,-.16,-7.33),(13.14,.421,-10.94),(13.124,.671,-13.631),
           (14.56,1.16,-15.341)]],.274,iron,12)
    box(a@V((14.896,1.16,-15.817)),(1.418,2.588,1.914),slate,.358,a@ry(-14))
    box(a@V((15.516,1.16,-15.766)),(.343,1.978,.462),paint,.093,a@ry(-14))
# The three sleeves telescope over each other. Nothing contracts by
# squashing the whole mesh and every rail retains its original diameter.
shoes='11  /  Oil gas undercarriage'
part('ZStrut',group=shoes)
piece('Clevis')
cyl(O,Y,1.739,3.416,iron,40,.23)
ring(O,Y,1.996,.485,1.961,paint,38,.12)
lathe(O,-Z,[(.251,1.473),(2.342,1.861),(2.849,1.637),
        (12.697,1.531),(13.174,1.711),(16.92,1.727),(17.427,1.613),(17.43,1.306),
        (16.62,1.264),(1.763,1.264)], [iron,slate,greige,iron,slate,iron,zinc,iron,soot,soot],40,True)
for i in range(8):
    a=rz(45*i)
    box(a@V((1.625,0,-7.86)),(.251,.628,8.938),iron if i%2 else pearl,.09,a)
    if i%2:
        tube([a@V(v) for v in [(1.433,0,-3.913),(1.851,0,-4.439),(1.839,0,-12.64),(1.681,0,-13.2)]],.101,copper,10)
for h,r,m in [(2.94,1.793,slate),(4.22,1.728,paint),(11.772,1.767,zinc),(15.288,1.851,paint),(16.838,1.783,zinc)]:
    ring((0,0,-h),Z,r,.239,.479,m,34,.068)
cyl((0,2.298,-9.16),Y,1.177,1.695,iron,24,.211)
cyl((0,3.338,-9.16),Y,.863,1.19,brass,24,.122)
part('ZPiston',group=shoes)
piece('Extension sleeve')
lathe(O,-Z,[(.06,1.207),(.36,1.247),(15.917,1.227),(16.238,1.319),
       (17.02,1.319),(17.274,1.205),(17.278,.945),(.261,.944)],
    [iron,zinc,slate,iron,slate,brass,soot,soot],40,True)
for i in [4,6,8,10,12,14]:
    ring((0,0,-i),Z,1.241,.052,.143,soot,40,0.)
for i in [16.34,16.86]:ring((0,0,-i),Z,1.377,.234,.32,paint if i<16.6 else iron,40,.041)
part('ZRam',group=shoes)
piece('Floating spindle')
cyl((0,0,-8.36),Z,.913,16.72,zinc,32,.151)
for i in range(5):ring((0,0,-14.94+i*.46),Z,1.067,.236,.251,iron,32,.049)
sphere((0,0,-16.41),(1.213,1.213,1.163),slate,30,12)
part('ZLink',group=shoes)
# Normalised axial run, not a telescoping boot. The two clevis pivots
# determine the final angle and length of the shank.
cyl((.49,0,0),X,.399,.976,zinc,16)
cyl((.235,0,0),X,.634,.47,iron,20,.023)
for x,m in [(.119,greige),(.413,paint),(.453,slate),(.936,iron)]:
    cyl((x,0,0),X,.662 if x<.5 else .456,.028,m,20)
part('Foot',group=shoes)
piece('Rocker and crush pad')
# World contact surface is 1.842 m below the spindle.
loft([(-5.731,6.741,-1.482,-.921,.191),(-4.61,9.29,-1.842,-.567,.23),
    (3.976,9.29,-1.842,-.567,.23),(5.871,7.151,-1.351,-.737,.263)],[soot,rubber,soot],3)
box((0,0,-.593),(9.73,8.841,.646),slate,.276,I,2)
ring((0,0,-.154),Z,2.631,1.466,.825,iron,38,.135)
ring((0,0,.278),Z,2.177,.833,.253,greige,38,.071)
bolts((0,0,.427),Z,1.893,.167,iron,12)
for a in [-1,1]:
    for b in [-1,1]:
        rail((1.282*a,1.173*b,-.129),(4.24*a,3.648*b,-.318),.46,.549,iron)
        box((4.111*a,2.54*b,-.191),(.827,3.24,.247),paint,.068)
        box((3.378*a,2.61*b,-.227),(.472,2.91,.202),greige,.071)
        cyl((3.833*a,3.92*b,.074),Z,.171,.319,nav,12)
    for i in [-1,0,1]:
        box((a*3.916,i*1.746,-1.727),(1.79,.671,.187),tyre,.051)

shell=ship()
saddle='12  /  Conformal load bridge'
for i in range(4):
    # Geometric centre is the centre of the lift pod, not a shared origin.
    # The port fitting faces 180° from the starboard unit.
    at=-115. if i<2 else 98.
    s=1 if i%2 else -1
    part('ZBridge'+str(i),group=saddle)
    piece('Double shear sockets')
    for d in [-1,1]:
        x=d*12.8
        # Outboard open box. Inner dimensions 4.54 x 3.96 m for a
        # 4.148 x 3.646 m tongue. End stop just inside the tip.
        box((x,-29.155,4.7),(6.411,1.862,7.131),iron,.31)
        for j in [-1,1]:
            box((x+2.726*j,-25.195,4.7),(.884,6.792,6.792),slate,.18)
            box((x,-25.117,4.7+2.665*j),(4.499,6.79,1.352),greige,.22)
            box((x,-22.61,4.7+3.447*j),(4.131,1.043,.42),paint,.136)
            for m in (-1,1):
                cyl((x+1.29*m,-24.28,4.7+3.39*j),Z,.247,.192,iron,8)
        # Each bonded pad lands at a measured station on the surviving
        # rib below the fairings. The two sides need different stand-offs.
        for j in [-1,1]:
            z=17.6 if j>0 else -19.41
            x1=x*1.11
            bearing=side(shell,at+s*x1,z,s)-86.
            assert -68.<bearing<-28.,(i,x1,z,bearing)
            box((x1,bearing+.514,z+13.6),(7.86,3.61,5.127),iron,.651,I,2)
            box((x1,bearing+2.244,z+13.6),(7.281,1.427,4.619),ash,.35)
            a=V((x1,bearing+2.77,z+13.6));b=V((x,-29.263,4.7+2*j))
            rail(a,b,3.713,2.721,slate)
            for sign in (-1,1):
                u=X*(1.661*sign)
                collar(a+u,b+u,.557,greige if j>0 else iron,brass)
            for t in [.137,.787]:
                cyl(mix(a,b,t),b-a,2.275,.916,iron,8,.062)
            for e in [-1,1]:
                cyl((x1+e*2.821,bearing+3.007,z+13.6),Y,.413,.477,brass,12,.093)
                cyl((x1+e*2.821,bearing+3.281,z+13.6),Y,.196,.192,soot,8)
    piece('Longitudinal pickup')
    box((0,-29.793,4.79),(26.692,3.371,3.988),iron,.661)
    box((0,-28.477,5.341),(17.631,1.741,2.18),ash,.514)
    for j in (-1,1):
        rail((0,-30,5.),(12.957*j,-35.5,12.32),1.28,1.324,slate)
        if j==1:tube([(-12.,-26.45,8.31),(-7.98,-28.17,8.672),(1.,-28.83,8.5),
              (7.77,-28.332,8.73),(12.404,-26.28,8.321)],.346,copper,14)
        box((6.731*j,-27.501,5.454),(2.948,.442,.812),paint,.147)
    number((-2.039,-27.526,4.374),X,Z,'0'+str(i+1),1.668,pearl)
part('ZDogs',group=saddle)
piece('Throat locking pins')
for j in (-1,1):
    for k in [-1,1]:
        cyl((12.8*j+k*2.492,-22.924,8.651),Z,.415,2.471,zinc,16,.097)
    box((12.8*j,-22.94,9.61),(6.026,1.05,.713),iron,.227)
    box((12.8*j,-22.92,9.995),(3.881,.733,.136),nav,.041)
# Liquid circuit routed over the load bridges. Four anchors and a split
# manifold so both live motors can be fed without crossing the fractured port.
for s in (-1,1):
    part('ZFeed'+str(int(s>0)),group='13  /  Service feed')
    piece('Bypass saddles')
    path=[(-181,29.4),(-167,30.1),(-145.,27.7),(-131.,27.4),(-104.,27.3),
          (-75.,26.6),(-31.,26.2),(13.,25.91),(44.,25.338),(64.,22.37)]
    # Hold the rail high enough to clear the new truss on each side.
    for k,(x,z) in enumerate(path):
        y=side(shell,x,z,s)
        if not 12.<y<68.:continue
        a=V((x,s*(y-.23),z));b=V((x,s*54.,z))
        rail(a,b,2.261,2.661,iron)
        cyl(a+Y*(s*.962),Y,2.316,3.523,slate,18,.174)
        box(b,(2.381,2.157,5.881),iron,.46,I,2)
        box(b+1.124*Y*s,(1.93,.548,4.938),greige,.147)
        box(b+1.451*Y*s,(1.617,.173,1.042),paint,.061)
        for d in [-1,1]:cyl(b+1.441*Y*s+d*1.714*Z,Y,.233,.318,brass,12)
    piece('Forward and return lines')
    for j in [-1,0,1]:
        pts=[(x,s*52.87,z+1.623*j) for x,z in path]
        tube([(-186.479,42.8*s,25.484+j*1.624)]+pts+
             [(68.324,49.344*s,24.287+j*1.624),(72.14,35.77*s,22.621+1.624*j)],.674,
             [copper,slate,greige][j+1],20)
        for k,(a,b) in enumerate(zip(pts,pts[1:])):
            v=V(b)-V(a)
            if v.length<10:continue
            for t in [.219,.298,.776]:
                cyl(mix(V(a),V(b),t),v,.819,1.311,brass if (k+j)%4==0 else iron,20,.143)
    for x in [-163,-49,22]:
        p=V((x,s*52.632,29.611 if x<-100 else 26.431))
        cyl(p,Y,2.652,3.671,iron,28,.32)
        cyl(p+Y*s*1.821,Y,2.296,.761,pearl,28,.147)
        ring(p+Y*s*2.29,Y,1.823,.417,.446,paint,36,.097)
        lens(p+Y*s*2.344,Y*s,1.042,nav,slate)
        bolts(p+Y*s*2.33,Y,2.129,.113,iron,12)
# Load-spreading bonded pads at the actual corners of both tug bridles.
part('ZBollards',group='32  /  Salvage and recovery')
for k,x in enumerate([-115.,116.]):
    for i in range(4):
        xx=x+(17.6 if i//2 else -17.6);yy=23. if i%2 else -23.
        # A reinforced upright clears the local curvature and cable turn.
        feet=[top(shell,xx+u,yy+v) for u in (-1.7,1.7) for v in (-1.51,1.51)]
        peak=max(feet)+1.791
        piece('Lift eye '+str(i+k*4))
        for (u,v),h in zip([(u,v) for u in (-1.7,1.7) for v in (-1.51,1.51)],feet):
            cyl((xx+u,yy+v,h),Z,.778,1.543,slate,14)
            rail((xx+u,yy+v,h),(xx+u*.91,yy+v*.92,peak),.764,.914,iron)
        box((xx,yy,peak),(5.196,4.984,1.147),greige,.231)
        for sign in [-1,1]:
            box((xx+sign*1.993,yy,peak+.937),(.816,3.221,1.712),paint,.243)
        bolt=V((xx,yy,peak+1.883))
        # Leave the throat open until the flying shackle seats.
        for j in [-1,1]:cyl(bolt+X*j*1.999,X,.521,.984,slate,18,.061)
        part('ZCleat%d'%(k*4+i),bolt,'32  /  Salvage and recovery')
        ring(O,X,1.13,.571,1.787,paint,24,.14)
        import Fabric as F
        F.current=parts['ZBollards']
part('ZCatch',group='32  /  Salvage and recovery')
piece('Flying shackle')
cyl(O,X,.513,2.148,zinc,20,.062)
for d in [-1,1]:
    box((d*1.144,0,.853),(.337,1.26,2.641),iron,.156)
    cyl((d*1.286,0,0),X,.494,.483,paint,20,.077)
box((0,0,2.378),(2.817,1.468,.776),slate,.252)
cyl((0,0,3.014),Z,.66,.873,brass,18,.112)
