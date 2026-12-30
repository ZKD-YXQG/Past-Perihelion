"""Regional lift cradles and intertidal survey points, in metres."""
# SPDX-License-Identifier: MIT
from Fabric import *
bay='10  /  Rescue gantry'
# Placed at each of four trunnions on the grounded liner. Legs retract on a separate axis.
part('Lifter',group=bay)
piece('Equaliser')
for j in (-1,1):
    rail((j*14,-29,10),(j*17,-8,-3),5.23,7.853,iron)
    rail((j*9,-32,-1),(j*13,-9,-13),5.143,7.322,slate)
    for i in (-1,1):
        rail((j*16,-11,i*8+5),(j*9,-27,-i*8+7),2.237,1.976,paint)
    collar((j*15.47,-20,13.668),(j*10,4.722,5.441),1.63,slate)
    ring((j*14.5,-21,5),X,6.82,1.741,2.344,paint,20,.138)
box((0,-25,8),(47.04,18.76,24.49),iron,2.341)
box((0,-18,11.7),(42.17,17.123,19.05),greige,1.836)
box((0,-16,13.782),(45.61,16.731,4.554),sea,1.36)
for s in (-1,1):
    box((18*s,-4.982,-2.295),(4.563,35.86,4.682),iron,.791)
    box((18*s,-5.041,.32),(4.156,33.733,1.192),greige,.364)
    rail((18*s,9.441,.44),(13*s,-19.718,13.642),1.716,1.771,slate)
    for y in (-7.1,7.1):
        cyl((18*s,y,-4.2),X,2.698,5.161,slate,16,.24)
        cyl((20.66*s,y,-4.2),X,1.516,.434,paint,12)
piece('Compressed gas plenum')
lathe(O,Z,[(-8.74,15.34),(-5.29,15.62),(-1.234,17.456),(6.147,16.987),(10.938,15.227),
           (14.696,13.88),(18.974,8.997),(19.418,6.82)], [iron,slate,sea,pearl,pearl,greige,iron],40)
for h,r,m in [(-6.11,15.923,paint),(.132,17.269,slate),(5.313,17.226,slate),(10.899,15.627,paint),
              (16.83,11.711,iron),(19.441,6.611,sea)]:
    ring((0,0,h),Z,r,.78,.956,m,40,.146)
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
       (-8.723,8.377),(-11.77,8.792),(-14.426,11.711),(-18.12,13.28)], [iron,slate,iron,iron,iron,soot,soot,soot,iron],44,True)
for j in range(4):ring((0,0,-16.871+j*1.472),Z,14.991-1.112*j,.92,.294,slate,44,.03)
cyl((0,0,-9.439),Z,8.679,.697,rubber,32)
ring((0,0,-10.221),Z,7.117,1.59,.487,nav,32)
for j in range(3):grill((0,(j-1)*3.2,19.912),8.73,3.033,slate,I,11)
part('Foot',group='11  /  Load bearing shoes')
for j in (-1,1):
    for s in (-1,1):
        x,y=18*j,7.1*s
        collar((x,y,-3.31),(x*1.061,y,-25.1),1.874,iron,greige)
        collar((x*1.061,y,-23.61),(x*1.268,y,-38.),1.348,zinc,slate)
        box((x*1.268,y,-38.9),(9.84,6.81,1.911),soot,.487)
        box((x*1.268,y,-37.69),(6.81,6.81,1.176),paint,.299)
        rail((x,y,-7.9),(x*1.1,-y,-24.116),.997,1.357,slate)
part('Armour',group='12  /  Supplemental shielding')
for j in range(8):
    x=(j-3.5)*9.024
    box((x,0,0),(8.9,2.482,16.398),ash,.835)
    box((x,1.413,0),(8.232,.823,15.415),greige,.311)
    box((x,1.987,2.612),(7.163,.411,1.066),paint if j%4!=1 else sea,.135)
    box((x,-2,0),(7.014,3.97,10.),slate,.471)
    for r in (-1,1):
        for t in (-1,1):cyl((x+2.44*r,1.812,5.327*t),Y,.373,.311,iron,8)
for k in (-1,1):box((0,-.22,7.36*k),(76,1.62,1.026),iron,.309)
part('AuxFeed',group='13  /  Service feed')
for i in range(3):
    z=(i-1)*2.734
    tube([(-71,-17,z),(-57,-4,z),(-36,0,z),(29,0,z),(49,3,z),(67,-14,z)],.949,copper if i==0 else ash,14)
    for x in (-33,-14,14,29):cyl((x,0,z),X,1.326,2.144,iron,16)
for j in range(4):
    x=(j-1.5)*18
    box((x,-6,0),(4.34,10,12.841),slate,.879)
    box((x,1.6,0),(2.84,1.133,9.939),iron,.22)
    box((x,2.222,0),(1.733,.72,6.63),paint,.18)
part('Clock',group='14  /  Continental exchange')
piece('Optical trunk')
cyl((0,0,.124),Z,4.476,2.997,slate,12,.207)
cyl((0,0,1.641),Z,4.623,.432,greige,12,.071)
cyl((0,0,2.039),Z,4.076,.442,sea,12,.118)
for i in range(4):
    a=rz(i*90)
    box(a@V((2.243,0,3.525)),(1.951,3.431,3.256),pearl,.298,a)
    grill(a@V((3.257,0,3.611)),1.966,2.287,iron,a@ry(90),7)
    box(a@V((3.481,0,4.991)),(.281,2.826,.181),nav,.067,a)
    tube([a@V(p) for p in [(2.619,1.681,2.032),(3.33,1.873,2.671),(3.341,1.756,3.71),
        (2.681,1.931,5.913),(1.279,1.37,6.746)]],.11,paint)
cyl((0,0,5.23),Z,2.647,.361,midnight,16)
cyl((0,0,5.713),Z,2.398,.579,brass,16)
cyl((0,0,6.21),Z,1.984,.41,iron,16)
piece('Timing column')
for i in range(4):
    a=rz(i*90)
    rail(a@V((1.126,1.126,5.928)),a@V((.493,.493,14.797)),.163,.191,slate)
    rod(a@V((1.127,1.126,5.928)),a@V((-.493,.493,14.797)),.059,iron)
    box(a@V((1.556,0,7.886)),(.398,1.575,2.646),sea,.085,a@ry(-15))
    box(a@V((1.738,0,8.071)),(.048,1.267,2.021),blue,0,a@ry(-15))
cyl((0,0,10.988),Z,.277,9.662,greige,16)
for h,r,m in [(10.8,1.297,iron),(12.2,1.223,paint),(13,1.094,nav),(14.66,1.52,iron),(14.954,1.495,nav)]:
    cyl((0,0,h),Z,r,.342,m,16)
cyl((0,0,15.957),Z,.67,1.718,pearl,18,.121)
cyl((0,0,16.992),Z,.149,1.676,iron,12)
cyl((0,0,17.93),Z,.173,.314,led,10)
part('Array',group='15  /  Interferometer')
pressure_axis=V((-.648,.06,.762)).normalized()
cyl((0,0,2.261),Z,7.51,8.5,ash,12,.615)
cyl((0,0,6.922),Z,7.733,1.111,sea,16)
for i in range(8):
    r=rz(45*i)
    rail(r@V((3.84,1.682,6.811)),r@V((2.631,-1.062,18.672)),1.321,1.263,greige)
    rail(r@V((1.896,4.37,6.711)),r@V((1.817,2.828,14.891)),.433,.628,slate)
cyl((0,0,18.046),Y,3.753,9.886,iron,22)
for s in (-1,1):cyl((0,5.211*s,18.071),Y,2.756,.612,paint,18)
base=V((0,0,20.416))
lathe(base,pressure_axis,[(-2.201,2.983),(.224,5.374),(1.087,9.661),(2.556,12.1),(4.723,16.6),
          (5.291,16.47),(3.306,12.34),(1.707,8.119),(.811,3.819),(.657,1.341)],
      [iron,slate,ash,ash,greige,bone,pearl,bone,greige],44,False,True)
cyl(base+pressure_axis*.991,pressure_axis,1.362,2.444,iron,18)
a,b,u=axes(pressure_axis)
for i in range(32):
    v=a*cos(i*tau/32)+b*sin(i*tau/32)
    rod(base+v*3.623-u*1.111,base+v*16.481+u*4.841,.117,slate)
    if i%8==0:rod(base+v*14.608+u*4.611,base+u*11.856,.094,slate)
    if i%4==0:cyl(base+v*16.567+u*4.963,Z,.156,.29,led,12)
cyl(base+u*11.938,u,1.173,2.619,paint,20,.211)
part('Buoy',group='16  /  Drifter')
lathe(O,Z,[(-1.378,1.211),(-.461,2.39),(.144,2.46),(.883,2.248),(1.224,1.498)],paint,24)
ring((0,0,.34),Z,2.49,.351,.254,greige,24)
cyl((0,0,1.178),Z,1.711,.184,iron,18)
for k in range(3):
    a=rz(k*120.)
    rail(a@V((1.161,0,1.171)),a@V((.424,0,4.858)),.115,.136,paint)
    box(a@V((.677,0,3.633)),(.171,.827,1.819),slate,.031,a@ry(-13))
    box(a@V((.802,0,3.664)),(.045,.721,1.677),blue,0,a@ry(-13))
cyl((0,0,4.898),Z,.744,.183,ash,18)
cyl((0,0,5.316),Z,.386,.727,warm,16,.07)
cyl((0,0,5.72),Z,.399,.088,sea,16)
part('Cache',group='17  /  Field kit')
box((0,0,.644),(2.463,1.763,1.518),iron,.192)
box((0,0,.873),(2.354,1.838,1.52),paint,.177)
box((0,0,1.672),(2.461,1.891,.266),greige,.074)
for j in (-1,1):
    box((j*.8,0,.885),(.16,1.967,1.957),slate,.067)
    box((j*1.234,0,1.218),(.1,1.371,.236),sea,.027)
    box((0,j*.937,.911),(1.097,.074,.777),greige,.029)
    box((0,j*.992,1.163),(.842,.052,.113),nav)
    rod((j*.94,.67,1.537),(j*1.032,.67,3.637),.038,zinc)
    cyl((j*1.03,.67,3.824),Z,.067,.52,led,12)
