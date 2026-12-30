"""Flight hardware, in SI units. One articulated nozzle per actual thrust axis.
The exporter scales each nozzle station about its own socket, never the ship.
"""
# SPDX-License-Identifier: MIT
from Fabric import *
from Soundings import ship,top
from functools import lru_cache

faceplate=Finish('Ablative / silicon carbide','6f797e',.39,.61,1)
lilac=Finish('Interference film / niobium','5c5976',.273,.81,1)
radiance=Finish('Induction vanes','65dfff',.31,.461,6)
hot=Finish('Heat pipe / tellurium','ea7341',.39,.32,6)
cold=Finish('Cobalt shield','21445b',.213,.557,1)
graphite=Finish('Slotted composite','262b34',.62,.35,5)
hazard=Finish('Warning band','ffb747',.3,.43)
group='28  /  Field collar'
part('ZSocket',group=group)
piece('Toroid and mixed ceramic shroud')
# Datum X=0 at the lip. The motor master has its first rim between .1
# and .3 m inside this datum. No moving element travels into the bell.
lathe(O,X,[(-.514,10.162),(-.457,10.334),(-.21,10.561),(.128,10.571),
           (.223,10.438),(.223,9.267),(.084,9.142),(-.318,9.15),(-.51,9.494)],
    [iron,slate,midnight,iron,iron,slate,cold,zinc,iron],104,True)
for x,r,w,d,m in [(-.501,9.481,.251,.11,lilac),(-.537,9.369,.071,.093,radiance),
            (-.508,10.031,.099,.078,copper),(-.275,10.571,.138,.114,brass)]:
    ring((x,0,0),X,r,w,d,m,104,.023)
piece('Sixteen locks')
for j in range(16):
    rot=rx(j*22.5)
    def pos(x,y,z):return rot@V((x,y,z))
    # The coaxial bearing remains centred on the root of the moving sector.
    for side in [-1,1]:
        box(pos(-.556,9.742,1.567*side),(.73,.796,.412),slate,.103,rot)
        cyl(pos(-.869,9.735,1.562*side),rot@Z,.291,.468,zinc,16,.046)
        cyl(pos(-.868,9.732,1.806*side),rot@Z,.153,.087,iron,10)
    box(pos(-.244,10.463,0),(.927,.341,2.34),greige if j%4 else paint,.126,rot,2)
    box(pos(-.292,10.656,0),(.426,.083,1.87),soot,.026,rot)
    for s in range(4):
        box(pos(-.295,10.713,-.638+s*.426),(.34,.031,.267),zinc,0,rot)
    cyl(pos(-.607,10.048,0),rot@Z,.108,2.798,copper,12)
    neighbour=rx(j*22.5+11.25)
    cyl(neighbour@V((-.381,10.427,0)),X,.153,.626,iron,8,.025)
    cyl(neighbour@V((-.708,10.426,0)),X,.083,.049,zinc,6)
part('ZVane',(-.869,9.735,0),group)
piece('Variable expansion petal')
# Vertex coordinates around the hinge axis Z. Narrow enough at the
# inner stop that adjacent sectors never fold through one another.
loft([(-4.657,.312,-1.214,1.214,.091,-.013),
      (-4.426,.459,-1.388,1.388,.122,0),
      (-3.746,.584,-1.403,1.403,.137,-.037),
      (-1.314,.712,-1.484,1.484,.147,-.021),
      (-.642,.612,-1.342,1.342,.128,0),
      (-.047,.419,-.853,.853,.101,0)],
     [iron,faceplate,slate,lilac,iron],2)
cyl(O,Z,.275,2.734,iron,20,.039)
cyl(O,Z,.118,3.177,copper,14)
# Raised manganese rib, two forked leads and tantalum liner.
plate([(-4.37,.245,-.357),(-1.367,.359,-.482),(-.874,.347,0),
       (-1.367,.359,.482),(-4.37,.245,.357)],Y,.134,iron)
box((-2.746,.483,0),(2.538,.061,.182),zinc,.023,rz(2.11))
for s in [-1,1]:
    rail((-.47,.099,.733*s),(-1.44,.322,1.053*s),.214,.211,iron)
    rod((-1.477,.315,1.053*s),(-3.994,.216,.984*s),.101,brass,12)
    box((-2.528,-.369,1.17*s),(2.614,.137,.158),radiance,.026,rz(-2.08))
    for j in range(6):
        box((-1.344-j*.479,-.388+j*.029,.58*s),(.437,.093,.863),
            cold if j%2 else graphite,.023,rz(-3.1))
box((-4.376,.219,0),(.193,.138,2.341),greige,.055)
box((-4.493,-.235,0),(.21,.109,1.969),hot,.031)
piece('Hydraulic witness')
for x,y in [(-1.412,.344),(-3.914,.235)]:
    for side in [-1,1]:cyl((x,y+.043,side*.671),Y,.117,.112,soot,8)
part('ZFocus',group=group)
piece('Inner focus winding')
for j,(x,r) in enumerate([(-.116,8.69),(.118,8.551),(.431,8.404)]):
    ring((x,0,0),X,r,.289,.184,[copper,iron,lilac][j],88,.041)
ring((-.267,0,0),X,8.394,.133,.106,radiance,92,.024)
for j in range(32):
    rot=rx(j*11.25)
    box(rot@V((.052,8.44,0)),(.981,.823,.337),iron,.092,rot)
    box(rot@V((-.472,8.442,0)),(.126,.617,.217),radiance if j%4 else hazard,.046,rot)
    if not j%2:rod(rot@V((.423,8.421,0)),rot@V((2.849,8.386,0)),.104,zinc,10)
# The opposite side of each trim flange is embedded in the slot on the ship.
part('ZValve',group='29  /  Cold gas divergence')
piece('RCS couple')
for x,r,w,d,m in [(0,1.082,.213,.19,slate),(-.135,1.028,.142,.17,iron),
                  (-.221,1.034,.072,.093,zinc),(-.166,.918,.076,.067,copper)]:
    ring((x,0,0),X,r,w,d,m,48,.017)
for j in range(12):
    rot=rx(j*30.)
    box(rot@V((-.069,1.018,0)),(.436,.183,.124),paint if j%3==0 else iron,.042,rot)
    cyl(rot@V((-.311,1.026,0)),X,.039,.095,zinc,8)
# Dorsal recovery loop. These are separate hinged covers across a recessed run.
ridge='30  /  Primary heat rejection'
part('ZFin',group=ridge)
piece('Honeycomb panel')
loft([(-6.93,7.657,-.112,.162,.069),(-6.476,8.137,-.196,.269,.158),
      (-.886,8.29,-.213,.343,.156),(-.193,7.931,-.163,.227,.082)],slate,2)
box((-3.547,0,.307),(5.531,7.679,.137),graphite,.057,ry(-.789))
for side in [-1,1]:
    box((-3.672,side*3.548,.448),(6.166,.277,.152),copper,.059)
    for k in range(7):
        x=-1.128-k*.742
        box((x,side*1.793,.417),(.649,3.113,.141),cold if (k//2)%2 else iron,.049)
        for i in [-1,1]:
            box((x+i*.137,side*1.767,.499),(.055,3.013,.031),slate)
    for k in range(6):
        box((-1.11-k*.904,1.742*side,-.224),(.813,2.87,.097),hot,.023)
    box((-6.663,3.115*side,.197),(.237,.948,.231),hazard,.034)
cyl((0,0,0),Y,.272,9.455,iron,22,.044)
for y in [-3.631,-1.824,1.824,3.631]:cyl((0,y,0),Y,.334,.485,greige,22,.045)

skin=ship()
@lru_cache(None)
def deck(x,y=0):return top(skin,x,y)
# Small embedded saddles transfer the pipe loads to the measured armour
# surface. All survey coordinates are the original Blender world metres.
part('ZSpine',group='31  /  Conduction run')
piece('Feed and return')
for s in (-1,1):
    for j in range(2):
        y=(5.071+j*.613)*s
        pts=[V((x,y,deck(x,y)+.592)) for x in range(-152,84,3)]
        tube(pts,.261 if not j else .201,copper if not j else zinc,16)
        for k,p in enumerate(pts[:-1:3]):
            box(p+Z*(-.383),(.692,.652,.654),soot,.065)
            cyl(p,pts[k*3+1]-p,.299,.392,iron if j else greige,18,.039)
            if not j and k%4==1:cyl(p+.27*X,X,.281,.131,paint,18)
    for x in [-143,-112,-81,-49,-21,12,43,73]:
        piece('Cutoff and pressure bypass')
        y=s*5.39;z=deck(x,y)
        box((x,y,z+.572),(1.628,1.877,1.402),iron,.19,I,2)
        box((x,y,z+1.09),(1.45,1.446,.603),ash,.133)
        ring((x,y,z+1.422),Z,.662,.154,.176,brass,26,.039)
        cyl((x,y,z+1.418),Z,.447,.128,soot,22)
        box((x,y,z+1.528),(.197,.655,.164),paint,.039,rz(s*23))
        tube([(x,y+s*.562,z+.893),(x+.344,y+s*1.312,z+.929),(x+1.124,y+s*1.76,z+.971),
              (x+3.178,y+s*2.177,deck(x+3.178,y+s*2.177)+.131)],.162,copper,12)
# Align actuated blades and landing lamps to an exact sample of each rib.
for k in range(17):
    x=-134.+k*11.65
    piece('Actuator cradles')
    z=max(deck(x+j,y) for j in (-6.81,-4.8,-2.,0.) for y in [-4.25,0.,4.25])+.531
    for s in (-1,1):
        y=4.393*s
        padZ=deck(x,y)
        box((x,y,(padZ+z)*.5),(.991,.593,z-padZ+.356),iron,.117)
        cyl((x,y,z),Y,.421,.522,zinc,18,.083)
        cyl((x,4.695*s,z),Y,.203,.177,iron,10)
        box((x-8.428,3.445*s,deck(x-8.428,3.445*s)+.184),(1.718,1.231,.427),soot,.15)
        box((x-8.428,3.445*s,deck(x-8.428,3.445*s)+.414),(.365,1.169,.078),warm if k%4==0 else nav,.033)
    for dx in (2.93,3.489):
        a=V((x-dx,-4.928,z-.461))
        rod(a,a+Y*9.856,.113,hot,10)
    # Hinge pivots imported directly via m11; no second hand-entered height list.
    part('ZPivot%02d'%k,(x,0,z),ridge)
    cyl(O,Y,.173,9.385,iron,12)
    import Fabric as F
    F.current=parts['ZSpine']
# Dorsal inspection is often at grazing angles. Expose recessed junctions,
# overhead cables, panel changes and scale references near the camera.
piece('Manifolds')
for s in (-1,1):
    for k,(x,w) in enumerate([(-144.,7.87),(-128.,12.4),(-108.,9.44),(-66.,14.25),
                               (-30.,7.8),(3.,14.),(44.,9.35),(91.,7.)]):
        y=s*(14.1 if x<40 else 12.93)
        a=(deck(x+w*.5,y)-deck(x-w*.5,y))/w
        b=(deck(x,y+1.5)-deck(x,y-1.5))/3
        rot=ry(-math.degrees(math.atan(a)))@rx(math.degrees(math.atan(b)))
        p=V((x,y,deck(x,y)+.234))
        def loc(p0):return p+rot@V(p0)
        box(p,(w,4.02,.735),iron,.229,rot,2)
        box(loc((0,0,.49)),(w-.45,3.776,.584),ash,.237,rot,2)
        for side in [-1,1]:
            box(loc((0,side*1.644,.914)),(w-.962,.16,.287),zinc,.046,rot)
        grill(loc((-.86,0,.829)),w-3.19,2.518,slate,rot,round(w*2.34))
        for j in [-1,1]:
            box(loc((w*.5-1.257,j*.759,.935)),(1.656,1.121,.463),pearl,.112,rot)
            box(loc((w*.5-1.257,j*.759,1.187)),(.31,.914,.097),paint,.017,rot)
            for s1 in [-1,1]:
                cyl(loc((w*.5-1.257+s1*.577,j*.759,1.192)),rot@Z,.091,.084,iron,8)
            tube([loc((w*.5-1.291,j*1.24,.831)),loc((w*.5-1.416,j*2.021,.998)),
                  loc((w*.5-2.,j*2.391,.93)),loc((-w*.5+.99,j*2.461,.764)),
                  loc((-w*.5+.281,j*2.249,-.242))],.086,copper,10)
# The tracker is ahead and to starboard of the optical mast.
piece('Navigation cameras')
for j,(x,y) in enumerate([(-132.6,19.13),(-91.,-19.17),(-12.,21.6),(63.,-21.4)]):
    z=deck(x,y)
    cyl((x,y,z+.263),Z,1.662,1.173,iron,44,.147)
    for h,r,m in [(.83,1.42,slate),(1.01,1.26,greige),(1.179,1.12,brass)]:
        cyl((x,y,z+h),Z,r,.236,m,40,.06)
    for s in [-1,1]:
        rail((x,y+s*.963,z+1.22),(x,y+s*1.081,z+2.3),.374,.451,slate)
        cyl((x,y+s*1.136,z+2.19),Y,.441,.253,pearl,20,.061)
        cyl((x,y+s*1.32,z+2.19),Y,.241,.136,copper,16)
    lathe((x,y,z+2.24),X,[(-1.41,.39),(-1.12,.817),(-.636,.952),(.33,.941),(.79,.77),(.953,.84)],pearl,36)
    lens((x+.99,y,z+2.24),X,.779)
    lens((x-.111,y,z+3.137),Z,.38,blue)
    cyl((x-.99,y,z+2.738),Z,.105,.733,iron,16)
    cyl((x-.99,y,z+3.177),Z,.094,.174,led,16,.038)
