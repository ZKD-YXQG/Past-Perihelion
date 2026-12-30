"""Shore silhouettes. Each receives a separate field address and footprint."""
# SPDX-License-Identifier: MIT
from Fabric import *
salt=Finish('Glass ceramic / salt dome','497c80',.183,.417,3)
pond=Finish('Coastal ceramic / mint','388583',.238,.317)
azurite=Finish('Stabiliser / deep ocean','174258',.22,.533)
algae=Finish('Impeller / reed','437c56',.576,.173)
def base(name,folder,r,h):
    part(name,group=folder)
    piece('Foundation')
    lathe(O,Z,[(-9.,r*.866),(.61,r*.969),(1.11,r),(h*.741,r),
          (h-.17,r*.973),(h,r*.942)],[iron,slate,ash,greige,pearl],56)
    for z,c in [(h*.53,sea),(h*.867,slate)]:
        ring((0,0,z),Z,r*1.016,.69,.629,c,64,.071)
    for j in range(12):
        a=rz(30*j)
        cyl(a@V((r*.906,0,-1.4)),Z,.861,15.76,iron,14,.14)
        box(a@V((r,0,h*.491)),(1.061,1.077,h*.86),slate,.151,a)
        box(a@V((r*1.039,0,h*.851)),(.257,1.031,.339),warm,.061,a)
        for i in [-1,1]:
            rail(a@V((r*.951,i*1.676,h*.286)),a@V((r*.938,0,h*.867)),.45,.38,iron)
def radome(centre,r,m):
    centre=V(centre)
    lathe(centre,Z,[(r*sin(j*pi/40.),r*cos(j*pi/40.)) for j in range(20)],m,60,False,True)
    for j in range(6):
        z=r*sin(pi*(j+1)/14.)
        radius=r*cos(pi*(j+1)/14.)
        ring(centre+Z*z,Z,radius+.074,.16,.134,iron if j%2 else zinc,56,.017)
    for j in range(24):
        a=rz(j*15)
        pts=[centre+a@V((r*cos(pi*t/20.),0,r*sin(pi*t/20.))) for t in range(11)]
        tube(pts,.121,zinc,8)
    cyl(centre+Z*r,Z,r*.121,.34,ash,16)
base('ZObservatory','36  /  Vigil optical aperture',17.77,7.19)
piece('Transit drum')
for h,r,d,m in [(11.311,13.791,10.81,iron),(15.666,14.87,.91,paint),
               (17.23,14.661,2.637,ash),(16.49,15.13,.72,midnight)]:
    cyl((0,0,h),Z,r,d,m,48,.233)
for j in range(24):
    a=rz(j*15)
    box(a@V((13.661,0,10.061)),(1.141,2.711,6.331),greige,.31,a)
    box(a@V((14.211,0,10.791)),(.446,2.412,3.726),azurite,.083,a)
    box(a@V((14.451,0,11.927)),(.171,2.171,.411),warm,.036,a)
piece('Open dome, two sliding halves')
centre=V((0,0,18.481))
for s in [-1,1]:
    def horizon(longitude,latitude):
        return centre+V((14.213*cos(latitude)*cos(longitude),
                    s*(3.17+14.213*cos(latitude)*sin(longitude)),14.213*sin(latitude)))
    for j in range(18):
        for k in range(10):
            ll=[horizon(u*pi/18,w*pi/20.2) for u,w in [(j,k),(j+1,k),(j+1,k+1),(j,k+1)]]
            plate(ll,(sum(ll,O.copy())*.25-centre).normalized(),.11,pearl if j%6 else greige)
    for j in range(0,19,3):tube([horizon(j*pi/18,k*pi/20.2) for k in range(11)],.221,iron)
    for k in [1,4,8]:tube([horizon(j*pi/18,k*pi/20.2) for j in range(19)],.111,slate)
    for x in [-1,1]:
        rail(centre+V((x*10,s*5.373,-1.78)),centre+V((x*14.2,s*3.18,.39)),1.21,1.26,slate)
        box(centre+V((x*13.96,s*3.06,.88)),(.773,.916,.777),nav,.11)
p=centre+Z*1.61
tube_axis=V((.574,0,.822)).normalized()
lathe(p,tube_axis,[(-6,2.619),(8.986,2.37),(11.663,2.844),(15.884,2.861),
    (18.708,2.613),(18.726,2.131),(13.47,1.841)],[iron,slate,greige,pearl,paint,soot],52)
for j,r in [(4.,2.62),(9.,2.63),(11.,2.91),(14.,2.981),(17.,2.899)]:
    ring(p+tube_axis*j,tube_axis,r,.327,.427,slate,46,.097)
lens(p+tube_axis*15.67,tube_axis,2.331,salt)
base('ZNursery','37  /  Terraces climate bank',31.17,6.71)
piece('Mist tiers')
for i in range(3):
    c=rz(i*120.)@V((14.781,0,6.517))
    cyl(c,Z,12.386,3.616,sea,48,.312)
    radome(c+Z*1.807,12.1,salt)
    ring(c+Z*1.681,Z,12.613,.479,.69,brass,48)
    for j in range(9):
        a=rz(j*40.)
        box(c+a@V((12.416,0,1.914)),(.473,3.611,.316),warm,.076,a)
for j in range(18):
    a=rz(20*j)
    box(a@V((29.92,0,7.017)),(1.282,9.164,.827),slate,.141,a)
    box(a@V((29.953,0,7.513)),(.881,8.633,.591),algae,.116,a)
    if j%3==0:cyl(a@V((29.7,0,10.)),Z,.146,6.616,nav,10)
p=Z*8.713
cyl(p,Z,3.41,11.183,pearl,20,.413)
cyl(p+Z*7.14,Z,2.223,9.628,iron,20)
ring(p+Z*10.698,Z,2.492,.981,.811,paint,24)
base('ZExchange','38  /  Morrow atomic switch',19.171,4.33)
piece('Isolation gallery')
for d in range(6):
    r=rz(d*60.)
    c=r@V((11.771,0,10.))
    box(c,(6.921,10.661,11.931),sea,.866,r,2)
    for k in range(3):
        p=c+r@V((3.674,0,-3.181+k*3.427))
        box(p,(.773,10.387,2.893),greige,.247,r)
        box(p+r@V((.521,0,0)),(.421,9.72,1.471),glass,.097,r)
        box(p+r@V((.712,0,.624)),(.187,8.819,.217),nav,.052,r)
    for j in [-1,1]:
        rail(c+r@V((3.13,4.982*j,-5.97)),c+r@V((2.951,4.911*j,7.228)),.392,.426,iron)
    box(c+Z*6.436,(7.618,10.517,.83),pearl,.249,r,2)
    grill(c+Z*6.86,4.,7.733,slate,r,15)
cyl(Z*16.212,Z,8.33,22.614,slate,40,.43)
for j in range(7):
    z=15.+j*1.903
    ring(Z*z,Z,9.744,1.277,.864,greige if j%3 else pearl,56,.194)
    ring(Z*(z+.593),Z,8.565,.487,.248,warm,56)
lathe(O,Z,[(25.43,7.151),(28.9,6.91),(29.422,5.629),(32.29,3.27),(37.48,1.12)],pearl,54)
cyl(Z*39.661,Z,.691,6.22,iron,16)
cyl(Z*42.667,Z,.491,.834,led,20,.162)
part('ZFoundry',group='39  /  Cinder magrail')
piece('Inclined cargo carriage')
for s in [-1,1]:
    rail((-32.,8.13*s,15.343),(36.,8.13*s,49.61),4.119,3.723,slate)
    rail((-32.,8.13*s,17.67),(36.,8.13*s,51.951),1.674,1.272,greige)
    for j in range(6):
        t=j*.196
        x=-29.+t*62.3
        y=s*9.4
        height=14.4+t*31.49
        box((x,y,2.),(6.193,8.897,12.31),iron,.737)
        box((x,y,6.),(5.314,7.97,4.313),paint,.42)
        for k in [-1,1]:
            rail((x+2.4*k,y+3.37*s,6.4),(x-1.741*k,y-1.611*s,height),1.384,1.361,ash)
        cyl((x,y,height*.5),Z,1.061,height,slate,16)
        if j:
            rail((x-12.47,y,7.),(x,y,height),1.077,1.187,slate)
            rail((x,y,7.),(x-12.47,y,height-6.113),.83,.83,iron)
    for j in range(34):
        t=j/33.
        box((-31.+t*65.369,8.11*s,19.113+t*33.),(1.574,2.071,.834),iron,.109,ry(-26.74))
        box((-31.+t*65.369,8.11*s,19.557+t*33.),(1.476,1.914,.112),warm,.034,ry(-26.74))
piece('Magnetic accelerator')
beam=V((1,0,.503)).normalized()
for x in [-25.,-18.,-6.,3.,12.,27.,34.]:
    h=27.+(x+25.)*.503
    p=V((x,0,h))
    ring(p,beam,10.992,2.134,2.156,iron,64,.367)
    ring(p+beam*1.004,beam,10.722,1.479,.618,greige,60,.172)
    ring(p,beam,8.886,.461,1.774,nav if x>12 else copper,60,.066)
    for d in range(12):
        a=ry(-26.69)@rx(d*30.)
        box(p+a@V((0,10.947,0)),(2.864,1.729,2.177),slate,.291,a)
        box(p+a@V((0,11.819,0)),(1.821,.422,1.822),paint if d%3==0 else ash,.077,a)
part('ZPens',group='40  /  Brinewater marine laboratory')
piece('Tensioned nursery pontoons')
for h,r,w,d,m in [(-.661,22.484,2.137,2.9,iron),(.771,22.231,2.531,.829,pond),
                 (1.244,21.863,2.241,.342,greige),(2.418,22.406,.182,.237,slate)]:
    ring((0,0,h),Z,r,w,d,m,96,.079)
for j in range(32):
    a=rz(11.25*j)
    box(a@V((22.441,0,.076)),(1.289,2.718,1.866),greige if j%4 else paint,.261,a,2)
    cyl(a@V((22.311,0,1.842)),Z,.191,1.798,slate,12)
    if j%4==0:
        cyl(a@V((22.311,0,2.956)),Z,.276,.626,warm,16)
        p=a@V((4.614,0,2.231))
        rail(a@V((20.774,0,1.23)),p,.421,.31,iron)
        rod(a@V((20.628,0,1.072)),Z*9.471,.104,greige)
    cyl(a@V((19.614,0,.046)),Z,.142,2.478,iron,10)
    rod(a@V((19.412,0,.064)),Z*.236,.04,algae)
cyl(Z*2.34,Z,4.941,6.031,sea,32,.351)
radome(Z*5.37,4.271,pearl)
rod(Z*8.921,Z*14.472,.168,iron)
cyl(Z*14.882,Z,.243,.711,led,14)

# Unit-length weatherproof feeder. X is scaled in the game to the next
# service union on the surveyed path, Y/Z keep their dimensions in metres.
part("ZFeed",group='41  /  Harbour trunk')
piece('Cable tray')
box((0,0,-.29),(1.,2.41,.934),slate,.031)
box((0,0,.211),(1.,2.24,.161),ash,.05)
for side in (-1,1):
    box((0,side*.955,.315),(1,.12,.06),warm,.011)
    box((0,side*.52,.348),(1,.533,.149),iron,.026)
    cyl((0,side*.53,.486),X,.181,1.,azurite if side<0 else sea,16,.012)
    box((0,side*.525,.517),(.083,.616,.341),greige,.036)
    box((0,side*.514,.692),(.051,.224,.035),warm,.009)
for j in (0,1,2,3):
    box((-.35+.21*j,0,.323),(.054,.435,.077),slate,.013)
