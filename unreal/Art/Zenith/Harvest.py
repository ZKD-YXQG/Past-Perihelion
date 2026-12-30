"""Dawn's power grid. Broken-ship thermoelectric packs, orbit-to-surface
collectors and a shared reference clock. No atmospheric wind generation."""
# SPDX-License-Identifier: MIT
from Fabric import *
cobalt=Finish('Metasurface / doped silica','183c5a',.236,.527,3)
iris=Finish('Metasurface / violet','433c5f',.276,.398,3)
alloy=Finish('Clad aluminium / vapour','8aa09d',.331,.63,1)
reed=Finish('Braid / ceramic','ccbaa0',.297,.277)
thermal='35  /  Emergency thermal skid'
part('ZThermion',group=thermal)
piece('Salvage sled and buffer')
for sign in (-1,1):
    box((sign*3.07,0,.104),(1.269,9.145,1.379),iron,.196)
    box((sign*3.05,0,.637),(1.431,8.491,.597),paint,.129)
    collar((sign*3.071,-4.593,.627),(sign*3.071,4.622,.627),.123,zinc)
    for k in [-1,1]:
        cyl((sign*3.714,k*3.944,.61),Z,.398,2.764,slate,12,.052)
        ring((sign*3.714,k*3.944,1.966),Z,.331,.135,.211,warning,12,.023)
box((0,0,1.462),(7.799,7.621,1.978),slate,.264,I,2)
for j in range(3):
    x=(j-1)*2.29
    lathe((x,0,0),Z,[(1.885,.964),(2.437,1.051),(3.317,1.052),
          (3.637,.966),(6.492,.918),(6.776,1.001),(7.041,.781),(7.281,.517)],
          [iron,greige,slate,pearl,iron,slate,copper],40)
    for k in range(12):
        a=rz(30*k)
        box(V((x,0,0))+a@V((.976,0,5.123)),(.162,.272,2.672),iron,.036,a)
        box(V((x,0,0))+a@V((1.067,0,5.322)),(.044,.161,1.87),copper,.016,a)
    for h in [3.372,6.668]:ring((x,0,h),Z,1.047,.184,.235,paint,40,.03)
    tube([(x,0,7.012),(x,0,7.74),(x,.821,7.941),(x,1.181,7.941),(x,1.721,6.441)],.143,brass,12)
    for s in [-1,1]:
        collar((x,.762*s,2.651),(x,3.174*s,2.651),.157,brass,iron)
        box((x,3.183*s,2.442),(1.941,1.038,1.724),ash,.183)
        box((x,3.646*s,2.881),(1.673,.256,.541),midnight,.057)
        box((x,3.814*s,2.901),(1.119,.066,.16),nav,.02)
piece('Cold junction')
for s in [-1,1]:
    for i in range(14):
        x=(i-6.5)*.459
        box((x,s*2.376,4.371),(.23,1.729,3.157),slate,.046,rx(s*9))
        box((x,s*3.111,4.21),(.237,.119,2.893),alloy,.031,rx(s*9))
    cyl((0,s*2.37,5.957),X,.24,6.711,iron,20,.038)
    tube([(s*2.961,0,4.817),(s*3.646,0,4.817),(s*3.743,s*1.88,4.841),
          (s*3.71,s*2.361,5.711),(s*3.362,s*2.37,5.952)],.181,copper,12)
    rail((3.292*s,-2.91,2.192),(3.496*s,1.57,8.143),.24,.27,greige)
    rail((3.292*s,3.121,2.),(3.495*s,1.57,8.281),.24,.27,iron)
cyl((0,1.57,8.16),X,.367,7.737,slate,30,.091)
part('ZColdSide',(0,1.57,8.16),thermal)
piece('Deployable heat sink')
for i in range(8):
    x=(i-3.5)*.917
    box((x,-2.431,0),(.886,4.922,.274),iron,.061)
    for j in range(7):
        y=-.383-j*.664
        box((x,y,.176),(.786,.591,.11),cobalt if (j+i)%4 else iris,.022)
        box((x,y,.242),(.082,.578,.048),copper)
    box((x,-4.961,0),(.884,.192,.318),paint,.042)
    if i in [0,7]:
        box((x,-4.872,.176),(.226,.246,.159),warm,.041)
piece('Oversnow conditioning')
for s in [-1,1]:cyl((3.498*s,.0,.0),X,.382,.521,pearl,24,.041)
# Independent steering deck. The gimbal follows a relay with finite
# elevation above the horizon, and stows horizontally during an outage.
group='09  /  Cape Auster receiving field'
part('ZPlinth',group=group)
piece('Pylon')
lathe(O,Z,[(-16.,4.51),(1.,4.61),(2.824,4.13),(3.751,3.652),
           (11.371,2.883),(13.417,3.131),(14.04,3.13),(18.811,1.659),(20.564,1.557)],
           [slate,ash,sea,greige,iron,paint,pearl,iron],24)
for j in range(6):
    r=rz(j*60)
    c=r@V((6.561,0,2.83))
    cyl(c,Z,1.126,15.31,iron,10,.167)
    cyl(c+8.241*Z,Z,1.046,1.723,ash,12,.16)
    rail(r@V((6.461,0,4.247)),r@V((2.281,0,13.918)),1.45,1.07,slate)
    box(r@V((4.141,0,5.991)),(1.886,2.776,4.934),ash,.311,r)
    box(r@V((5.23,0,6.791)),(.477,2.221,1.986),sea,.136,r)
    box(r@V((5.52,0,7.339)),(.166,1.82,.318),light,.0,r)
    rod(c+Z*6.831,r@V((1.117,0,19.713)),.439,copper)
    if not j%2:
        tube([r@V(p) for p in [(5.77,.761,1.11),(5.83,.743,4.031),
              (3.031,.731,10.474),(3.051,.711,13.121),(1.447,.291,18.651)]],.219,greige)
ring((0,0,16.713),Z,2.69,.416,.648,brass,32)
sphere((0,0,20.75),(1.996,1.996,1.996),slate,32,16)
def cell(at,rad,eff,j):
    x,y,z=at
    r=rad
    cyl((x,y,z),Z,r,.497,alloy,6)
    cyl((x,y,z+.336),Z,r*.946,.276,midnight,6)
    cyl((x,y,z+.513),Z,r*.885,.17,eff,6)
    ring((x,y,z+.611),Z,.86*r,.052,.139,copper if j%4 else brass,6,0)
    for k in range(3):
        a=rz(k*60)
        box(V((x,y,z+.633)),(1.667*r,.089,.072),iron,0,a)
        if k==0:box(V((x,y,z+.664)),(1.638*r,.048,.054),nav)
    cyl((x,y,z+.699),Z,r*.179,.19,slate,12)
    cyl((x,y,z+.836),Z,r*.088,.179,nav if j%4 else warm,10)
    cyl((x,y,z-.254),Z,r*.713,.33,iron,6)
def array(rad,span):
    R=rad+.051
    for i in range(-span,span+1):
        for j in range(-span,span+1):
            if max(abs(i),abs(j),abs(i+j))>span:continue
            x=R*sqrt(3.)*(j+i*.5);y=1.5*R*i
            cell((x,y,3.927),rad,iris if (i-2*j)%5==0 else cobalt,i+j)
    for j in range(6):
        a=rz(60*j)
        pos=a@V((span*sqrt(3.)*R,0,3.367))
        rail((0,0,1.09),pos,.592,.54,iron)
        rail((0,0,2.16),pos,.389,.327,copper)
        box(pos,(1.243,1.243,.634),slate,.142,a)
    ring((0,0,2.063),Z,3.278,.408,.731,slate,28,.038)
    cyl((0,0,1.478),Z,2.339,1.628,iron,28,.144)
    ring((0,0,1.281),Z,2.49,.31,.356,paint,24)
part('ZReceiver',(0,0,20.75),group)
piece('Cavity array')
array(3.484,2)
# Phase reference mast and aerial for the two cooperating coastal regions.
part('PilotArray',(0,0,14.9),'20  /  Two clocks')
piece('Timing sextant')
array(2.154,1)
cyl((0,0,7.629),Z,.419,8.899,iron,22,.051)
cyl((0,0,11.989),Z,.417,1.927,nav,22,.16)
for j in range(3):
    a=rz(120*j)
    rod(a@V((3.72,0,4.549)),(0,0,10.477),.193,slate,12)
    c=a@V((2.217,0,9.613))
    ring(c,a@Y,2.241,.239,.186,greige,48,.027)
    ring(c,a@Y,2.029,.099,.114,nav,42,.017)
