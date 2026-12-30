"""Optical reference 07 | three inserts on one practical bench.
1..243   coast: lock the receiver to the ship clock
261..445 blackout: solar pickup sheds the main circuit
461..718 restart: the local reference has not missed a second
"""
# SPDX-License-Identifier: MIT
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CameraLab import *
import Chronometry as clock
s=fresh('03  /  Master time and the second source',718)
s.cycles.glossy_bounces=3;s.cycles.max_bounces=4
s.render.motion_blur_shutter=.36
s.view_settings.exposure=.037
for j,label in [(1,'Trip time'),(261,'Overload'),(461,'Battery time')]:
    s.timeline_markers.new(label,frame=j)
clock.kit(True)
rng=random.Random(73479)
carrier=group('Sterile bench    •    P07')
oven=rig('ZChrono',parent=carrier)
bezel=rig('ZIndex',parent=oven)
cool=clock.spots;orange=clock.radio
def emit(mat,energy=1.):
    nod=mat.make().node_tree.nodes.get('Principled BSDF')
    sock=nod.inputs['Emission Strength']
    nod.inputs['Emission Color'].default_value=(*mat.linear,1.)
    sock.default_value=energy
    return sock
active=emit(cool);pilot=emit(clock.bus);atom=emit(clock.atom);off=emit(orange)
white=vivid('Frosted engraving','a7d9db',.78)
night=Finish('Eclipse shroud','0e171d',.316,.41)
insulation=Finish('Bakeout','42515c',.664,.412)
scale=vivid('Pupil / marker','f0e5cd',.43)
blueInk=vivid('Phosphor / reference','83ffed',1.)
alert=Finish('Phosphor / backup','ff8834',.3,.37)
run=emit(blueInk)
hold=emit(alert)
part('Comb teeth')
for j in range(180):
    a=rz(2*j)
    box(a@V((.385,0,.2318)),(.009 if j%5 else .013,.0018,.0018),scale,.00052,a)
for i in range(8):
    a=rz(-45*i)
    p=a@V((0,.373,.248))
    plate_label('%02d'%(i*8),p,a,.016,white,oven,.00026,1.16)
for j in range(30):
    a=rz(12.*j)
    for k in [-1,1]:
        pegpos=a@V((.242,.017*k,.259))
        cyl(pegpos,Z,.0033,.0074,zinc,9)
for j in range(9):
    a=rz(40*j)
    rod(a@V((.128,0,.252)),a@V((.032,0,.26)),.00093,clock.bus,10)
for j in range(6):
    a=rz(60*j+30)
    for k in range(9):
        p=a@V((.093+(.0017*k),0,.225))
        box(p,(.00066,.061,.00167),brass,.00025,a)
rig('Comb teeth',parent=oven)
# Reference mark floats on a deposited quartz plate just short of the cell.
part('Indicator')
ring((0,0,.319),Z,.112,.0041,.0047,clock.lip,176,.0006)
for j in range(12):
    a=rz(j*30)
    box(a@V((.108,0,.326)),(.007,.0027,.0014),blueInk,.00061,a)
    if j%3==0:rod(a@V((.105,0,.318)),a@V((.111,0,.257)),.002,zinc,10)
rig('Indicator',parent=oven)
# Label mounted alongside the cell and spaced clear of the gimbal.
part('Mobile desk')
piece('Ceramic shell')
box((0,0,-.359),(3.06,1.813,.398),clock.lip,.076)
box((0,0,-.196),(2.776,1.124,.132),night,.059)
box((.914,0,.027),(.384,.964,.376),clock.primer,.061,I,3)
box((.914,0,.22),(.319,.86,.046),clock.metal,.016)
box((.914,0,.244),(.287,.821,.014),clock.acrylic,.004)
for side in [-1,1]:
    for j in range(3):
        x=.914+.101*(j-1)
        cyl((x,side*.537,.072),Y,.038,.263,iron,28,.012)
        cyl((x,side*.592,.072),Y,.046,.066,clock.foil if j==1 else zinc,28,.009)
        tube([(x,side*.674,.072),(x,side*.913,.072),(x+.031,side*.981,.018),
              (x+.032,side*1.136,-.291)],.029,clock.primer,13)
    box((0,side*.59,-.103),(1.464,.139,.104),iron,.039)
    for i in range(28):
        box(((i-14)*.05,side*.593,-.023),(.017,.146,.128),slate,.009)
    for i in range(6):
        a=V((i*.215-.531,side*.749,.083))
        box(a,(.192,.261,.427),insulation if i%3 else clock.dye,.018)
        box(a+Z*.216,(.159,.201,.019),iron,.008)
        for j in range(6):
            box(a+Z*.232+X*(j-2.5)*.022,(.014,.169,.024),iron,.003)
        box(a+V((.013,-.109*side,.213)),(.107,.015,.016),cool if i%3 else orange,.002)
    for j in range(5):
        a=V((-.86-.106*j,side*.312,.019))
        box(a,(.086,.732,.27),night,.031)
        box(a+Z*.138,(.056,.689,.02),slate,.006)
        for k in range(19):
            box(a+V((0,(k-9)*.031,.154)),(.069,.014,.022),zinc if k%3 else clock.primer,.004)
        for k in [0,1]:
            tube([[a.x,side*(.337+.119*k),.155], [a.x+.022,side*(.357+.119*k),.237],
                  [a.x+.082,side*(.35+.119*k),.238], [a.x+.106,side*(.337+.119*k),.153]],.008,clock.foil,12)
    for j in range(12):
        t=side*(.031+j*.024)
        tube([(-.462,t,.021),(-.521,t,.067),(-.563,t,.098),(-.596,t,.096),
              (-.676,t,.033),(-.719,t,.016),(-.794,t,.016)],.0081,copper if j%3==1 else clock.dye,9)
    if side<0:box((-.718,0,-.026),(.075,.727,.19),clock.metal,.016)
    box((-.675,side*.187,.114),(.087,.324,.049),clock.case,.014)
# Engraved panel with separate main and holdover telltales. A protective
# bridge guides the deck eye through the instrument at the last cut.
box((.917,.249,.259),(.243,.21,.011),clock.primer,.004)
for dy in [-.004,-.146]:
    box((.916,dy,.258),(.237,.101,.008),clock.lip,.003)
    box((.82,dy,.262),(.007,.062,.004),blueInk if dy>-.1 else alert,.001)
for j in range(31):
    x=.799+.0079*j
    box((x,-.273,.259),(.006 if j%4 else .004,.087 if j%3 else .065,.008),
        clock.metal if j%4 else night,.00071)
for j in range(4):
    box((.797+.079*j,-.36,.26),(.037,.013,.0016),clock.metal,.0003)
rig('Mobile desk',parent=carrier)
for msg,loc,height,ink in [
    ('A   /   07',(.917,.292,.267),.064,scale),('PRIMARY  TIME',(.917,.221,.267),.0227,white),
    ('OPTICAL   •   T 1',(.917,.174,.267),.0181,white),
    ('SYNC',(.922,-.004,.266),.038,blueInk),
    ('HOLDOVER',(.923,-.146,.266),.0283,alert)]:
    plate_label(msg,loc,I,height,ink,carrier,.00042,1.08)
for key,v in materials.items():
    if v.blend and v not in [clock.atom,clock.bus,cool,clock.radio,scale,white,blueInk,alert]:
        patina(v.blend,91. if v==clock.chest else 231.,.227,.000164)

key=lamp('17 / hatch',(-.8,-.66,1.864),O,46.2,(.746,.854,1),1.628,height=.31)
catch=lamp('Tungsten strip',(.722,.953,.672),(.1,.2,0),19.3,(1,.669,.317),1.426,height=.106)
signal=lamp('Master pilot',(-.654,.828,.463),(.03,.11,.273),12.66,(.093,.537,1.),.531,height=.177)
under=lamp('Atomic relay',(.034,.001,.325),(.02,0,.25),.729,(.078,.717,1.),.065,'POINT')
spill=lamp('Guard bus',(.653,-.318,.532),(.81,0,.103),11.,(1.,.176,.046),.451,height=.06)
flare=lamp('Overload',(-.897,.046,1.232),O,228.,(.579,.721,1.),.131)
cam=camera(s,54.,2.352,1.474)
# Low thermal debris in the air after the cryo deck strikes. Lit by
# the moving flag. No post cards pasted in over a finished image.
part('Fine debris')
for j in range(483):
    p=V((rng.uniform(-1.11,1.241),rng.uniform(-1.11,1.133),rng.uniform(.36,2.311)))
    rad=rng.triangular(.00037,.0028,.00098)
    sphere(p,(rad*.632,rad*.88,rad),rng.choice([greige,zinc,clock.chest]),5,3)
flakes=rig('Fine debris',(-.201,0,-22.))
kv(flakes,'location',(-.201,0,-22.),1);kv(flakes,'location',(-.201,0,-22.),451)
kv(flakes,'location',(.0,.12,.095),458);kv(flakes,'location',(.237,.191,-.113),718)
for f in sorted(set(range(1,719,3))|{243,261,445,461,518,521,718}):
    if f<255:
        u=(f-1)/242.
        # Counter-dolly along the optical axis. Rack from the engraved bezel
        # to the trapped pulse instead of making a turn around the unit.
        at=V((.172-.065*u,-.026-.196*u,2.632-1.616*u))
        point=V((.232-.236*u,.026-.034*u,.257))
        focus=V((.129,-.321,.279)).lerp(V((0.,.0,.279)),ease(18,135,f))
        roll=1.84-.37*u
        mm=36.3+9.72*u;stop=2.6+4.31*u
        freq=1.;lantern=0.;routine=1.;surge=.0
        hand=f*6/60
    elif f<454:
        u=smooth(241,411,f)*.935+.0677*((f-261)/184.)
        # A straight rail across the switching panel. The blackout travels
        # through the three branches in sequence without a camera flash.
        arc=ease(298,320,f)
        at=V((-.133+u*.953,-.712+.549*u,.648+.29*u))
        point=V((.096+.814*u,.017-.159*u,.25))
        focus=V((.159,-.141,.251)).lerp(V((.917,-.113,.267)),ease(300,373,f))
        roll=-12.51+4.91*u;mm=43.+u*4.;stop=3.31+u*1.942
        freq=1.-ease(313,339,f)
        routine=1.-ease(321,361,f)
        surge=exp(-((f-310.)/9.91)**2)
        lantern=ease(343,379,f)
        hand=113.+13.71*u+6.48*arc
    else:
        u=(f-461)/257.
        # After the wreck the transport drawer rolls down its sprung guide.
        # First find the backup cell, then the live centre.
        motion=smooth(491,664,f)
        at=V((.894-.504*u,-.417+.329*u,1.112+.991*u))
        point=V((.88-.727*motion,-.086+.087*u,.267))
        focus=V((.897,-.148,.267)).lerp(V((0,0,.271)),ease(569,646,f))
        roll=4.12-10.12*u;mm=59.-15.9*u;stop=3.917
        lantern=.019+.91*ease(480,528,f)
        routine=.021+.161*ease(541,678,f)
        freq=.013+.687*ease(583,669,f)
        surge=.0;hand=142.+6.*u
    kv(cam,'location',at,f)
    kv(cam,'rotation_euler',((-Z).rotation_difference((point-at).normalized())@Quaternion(Z,radians(roll))).to_euler(),f)
    kv(cam.data.dof,'focus_distance',(focus-at).length,f)
    kv(cam.data,'lens',mm,f)
    kv(cam.data.dof,'aperture_fstop',stop,f)
    kv(bezel,'rotation_euler',(0.,0.,-radians(hand*3.)),f)
    jitter=0. if f<261 or f>445 else exp(-max(0,f-316)*.069)*ease(307,317,f)
    travel=.011*smooth(480,543,f)
    kv(carrier,'location',(jitter*.0141*sin(f*.718),-travel+jitter*.0251*cos(f*.597),
        .0031*jitter*cos(f*.637)),f)
    pulse=.416+.563*exp(-(((f+1)%60-22)/7.761)**2)
    beacon=.362+.618*exp(-(((f+13)%60-30.)/16.)**2)
    for ob,en in [(key,51.3*routine+2.19),(catch,28.*routine+6.74*lantern),
                  (signal,21.71*freq),(under,.437*freq*pulse+.007),
                  (spill,lantern*(5.1+4.87*beacon)),(flare,surge*306.)]:
        kv(ob.data,'energy',en,f)
    for knob,value in [(atom,9.1*freq*(.92+pulse)+.094*lantern),
            (active,3.124*freq),(pilot,8.71*freq*beacon),(run,4.1*(1.-lantern)*freq),
            (hold,(1.27+4.39*beacon)*lantern),(off,.33+(1.21+5.719*beacon)*lantern)]:
        kv(knob,'default_value',value,f)
save(s,Path(sys.argv[-1]))
