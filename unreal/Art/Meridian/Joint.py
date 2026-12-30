"""The three cooperative works stand on the vacant services apron.
Geometry in metres. The anemometer and wind runner rotate together about Z."""
# SPDX-License-Identifier: MIT
from Fabric import *

def footing(key, group):
    part(key,group=group)
    piece('Flood piles and vibration beds')
    for x in (-8.64,8.64):
        for y in (-5.87,5.87):
            cyl((x,y,-1.19),Z,.84,8.5,iron,14)
            cyl((x,y,2.04),Z,1.09,1.41,greige,16,.29)
            cyl((x,y,.89),Z,.951,.34,paint,16)
            rail((x,y,1.8),(x*.41,y*.7,3.33),.46,.31,slate)
    box((0,0,3.04),(21.72,15.64,1.023),iron,.402)
    box((0,0,3.61),(21.43,15.36,.365),greige,.131)
    for side in (-1,1):
        steps((-10,side*7.63,3.77),(10,side*7.63,3.77),1.15,paint)
        for j in (-1,0,1):
            box((9.653*j,side*7.793,3.06),(1.341,.106,.141),nav)
    for k in (-1,1):
        tube([(-10,k*3,3.79),(-10.73,k*3,4.68),(-11.7,k*3,4.68),(-11.7,k*3,-3)],.14,copper,10)

footing('Seaclock','19  /  Seaclock')
piece('Dual hauling winches')
for sign in (-1,1):
    x=sign*6.861
    for j in (-1,1):
        box((x,2.39*j,5.41),(4.29,.81,3.52),sea,.18)
        ring((x,2.16*j,7.67),Y,3.49,.517,.502,paint,34)
        cyl((x,2.411*j,7.67),Y,.963,.717,iron,24,.112)
        for k in range(8):
            a=ry(45*k);origin=V((x,2.28*j,7.67))
            rail(origin,origin+a@(X*3.18),.19,.37,greige)
    cyl((x,0,7.67),Y,2.194,4.352,rubber,36)
    for j in range(9):ring((x,(j-4)*.42,7.67),Y,2.61,.53,.41,copper,26,.103)
    tube([(x,-2.02,5.17),(x-1.05*sign,-3.14,4.22),(0,-3.14,4.22),(0,-.18,4.22)],.24,rubber)
piece('Clock stack')
for z,r,d,m in [(4.88,3.78,2.17,sea),(6.06,3.13,.34,nav),(10.78,2.49,9.26,midnight),
                (15.8,2.87,.84,pearl),(16.65,2.83,.78,slate),(19.03,1.45,4.63,sea)]:
    cyl((0,0,z),Z,r,d,m,24,.116)
for i in range(12):
    a=rz(30*i)
    box(a@V((2.47,0,10.862)),(.422,.589,8.882),pearl,.113,a)
    box(a@V((2.52,.603,11.09)),(.082,.131,6.527),nav if i%3 else warm,.017,a)
for k in range(4):
    ring((0,0,10.345+1.53*k),Z,2.958,.323,.179,brass,32)
piece('Horizon dish and cryogenic receiver')
nose=V((.243,-.477,.846)).normalized()
centre=V((0,0,20.91))
axis1,axis2,_=axes(nose)
def bowl(r,t):
    return centre+nose*(.046*r*r)+r*(cos(t)*axis1+sin(t)*axis2)
for i in range(30):
    t=tau*i/30;u=t+tau/30
    for r in range(1,10):
        p=[bowl(r,t+.003),bowl(r+1,t+.003),bowl(r+1,u-.003),bowl(r,u-.003)]
        plate(p,-nose,.113,greige if (r*11+i)%13==2 else pearl)
    tube([bowl(r,t)-.17*nose for r in range(1,11)],.087,slate,8)
    if i%5==0:
        rod(bowl(8,t),centre+7.26*nose,.072,iron)
    rod(bowl(10,t),bowl(10,u),.16,sea)
cyl(centre,nose,1.51,.89,ash)
cyl(centre+7.16*nose,nose,.959,1.849,paint,20,.14)
lens(centre+8.12*nose,nose,.71,nav)
footing('WindHouse','20  /  Brinewind')
piece('Power converters')
for side in (-1,1):
    p=V((side*6.09,0,6.12))
    box(p,(6.72,11.4,4.56),sea,.479)
    box(p+Z*2.31,(6.79,11.31,.416),greige,.14)
    for j in (-1,1):
        grill(p+V((0,j*2.57,2.563)),4.317,4.476,iron,I,12)
        for k in range(6):
            box(p+V(((k-2.5)*1.023,j*5.72,.07)),(.622,.266,3.556),ash,.088)
        box(p+V((0,5.923*j,1.416)),(5.163,.145,.212),warm,.067)
piece('Rotor mount')
for h,r,m,z in [(7,2.83,sea,6.92),(3,2.46,pearl,11.84),(1,2.816,paint,13.72),(.72,2.237,slate,14.54)]:
    cyl((0,0,z),Z,r,h,m,24,.112)
part('WindRunner',(0,0,14.9),'20  /  Brinewind')
piece('Shaft')
cyl((0,0,12),Z,.862,24,sea,20,.18)
for z in (1,12,23):
    cyl((0,0,z),Z,1.29,1.64,slate,20,.14)
    cyl((0,0,z+.68),Z,1.32,.21,nav,20)
piece('Three ceramic helices')
for i in range(3):
    def rib(z):
        turn=rz(120*i+6.2*z)
        return turn,turn@V((6.74,0,z))
    for k in range(40):
        z=1+.55*k
        a,b=rib(z);c,d=rib(z+.55)
        station=[(.0,-1.97),(.317,-1.27),(.309,.77),(.05,2.123),(-.204,.77),(-.236,-1.697)]
        join([[p+t@V((m,n,0)) for m,n in station] for p,t in ((b,a),(d,c))],paint if k<3 or k>36 else pearl)
    for z in (1.,12.,23.):
        t,p=rib(z)
        rail((0,0,z),p,.76,.34,greige)
        rod((0,0,z+.54),p,.093,brass)
sphere((0,0,24.11),(.466,.466,.529),led)
footing('RaftWorks','21  /  Floating gardens')
leaf1=Finish('New leaves','81aa36',.67)
leaf2=Finish('Old leaves','3e732f',.71)
piece('Water return and basalt trellis')
for s in (-1,1):
    for x in (-8.,0.,8.):
        collar((x,5.719*s,3.9),(x,5.719*s,17.6),.324,pearl)
    tube([(-8,s*5.812,16.341),(0,s*5.78,17.183),(8,s*5.812,16.341)],.217,copper)
    for f in range(9):
        p=V((1.953*(f-4),0,17.36))
        a=V((0,s*6.931,-1.327))
        rail(p,p+a,.167,.189,iron)
        box(p+.5*a,(1.841,7.067,.095),jade if f%3 else blue,.047,rx(-s*10.78))
    for k in range(3):
        z=5.2+3.98*k
        box((0,3.68*s,z),(17.67,4.14,1.041),sea,.279)
        box((0,3.68*s,z+.52),(17.42,3.72,.189),soot,.061)
        box((0,5.779*s,z),(16.84,.212,.211),nav,.051)
        for i in range(8):
            root=V(((i-3.5)*2.16,s*3.56,z+.62))
            rod(root,root+Z*1.671,.072,leaf2)
            for j in range(8):
                t=rz(57*i+97*j+39*k)
                h=.151*j
                mid=root+h*Z
                plate([mid,mid+t@V((.78,-.41,.31)),mid+t@V((1.442,0,.74)),mid+t@V((.625,.46,.401))],
                       Z,.043,leaf1 if j%3 else leaf2)
