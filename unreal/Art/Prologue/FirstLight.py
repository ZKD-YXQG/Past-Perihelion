"""Commissioning inside the primary. Six packet trains write one shared clock.
Metres and seconds. Sensors, filaments and reflections all occupy the same room.
"""
# SPDX-License-Identifier: MIT
load('Deck');load('Lattice');load('Kernel')
s.cycles.max_bounces=4;s.cycles.transmission_bounces=3
s.cycles.diffuse_bounces=1;s.cycles.glossy_bounces=2
s.view_settings.exposure=-.54;s.cycles.sample_clamp_indirect=3
s.render.use_motion_blur=False
optics(1.37,.32,.043)
ROOM=('NAVIGATION','POWER','SHIELD','RESERVE','LIFE','ECHO')
ARRIVALS=(1.05,1.72,2.43,3.18,3.95,4.68)
LOCK=5.5
assert sec==7 and sum(x<LOCK for x in ARRIVALS)==6
def wind(t,begin,end):return smooth((t-begin)/(end-begin))
def clock(o,k,fn,n=58):
    kcurve(o,k,lambda q:fn((sec-1/fps)*q),n)
def slip(t):return .03+.32*wind(t,.13,2.7)+.27*wind(t,2.5,4.7)+.38*wind(t,4.6,5.95)
def event(t):return sum(exp(-((t-i)/.126)**2) for i in ARRIVALS)
def copy_tree(src):
    item=src.copy();s.collection.objects.link(item)
    for child in src.children:copy_tree(child).parent=item
    return item
def fan(src,count):return [src]+[copy_tree(src) for j in range(count-1)]
def polar8(t,d,h):return V((-d*sin(t),d*cos(t),h))
def pose(item,t,d,h):
    item.location=polar8(t,d,h);item.rotation_euler.z=t
    return item
def power8(socket,v):
    clock(socket,'default_value',lambda t:v*(slip(t)+.049*event(t)),86)
s.world=bpy.data.worlds.new('The unlit clock');s.world.use_nodes=True
n,wire=graph(s.world)
bg=s.world.node_tree.nodes['Background']
alt=n('SeparateXYZ',{0:n('TexCoord').outputs['Generated']}).outputs['Z']
elev=n('MapRange',{0:alt,1:-.31,2:.681},clamp=True).outputs[0]
hue=n('ValToRGB',{0:elev}).color_ramp
hue.elements[0].color=(.219,.393,.63,1.)
hue.elements[1].color=(.119,.146,.24,1.)
hue.elements.new(.31).color=(.89,.961,1.,1.)
hue.elements.new(.66).color=(.39,.548,.823,1.)
wire(next(o for o in s.world.node_tree.nodes if o.type=='VALTORGB').outputs[0],bg.inputs[0])
power8(bg.inputs[1],1.43)
for m in (OPAL,PEARL,PRISM,APRICOT,BEAM,AQUA,PURPLE,GLASS):
    socket=emiss(m);power8(socket,socket.default_value)
for lamp8 in [sun((-.341,.426,.921),(.991,.851,.716),3.24,1.23),
    light('Ceiling',(-1.7,-2.,4.1),(0,0,1.76),(.711,.919,1.),83.,3.12,'AREA',.682),
    light('Pearlescent return',(3.5,.9,2.77),(0,0,1.3),(1.,.371,.332),72.,1.63,'AREA',.38)]:
    energy=lamp8.data.energy
    clock(lamp8.data,'energy',lambda t:energy*slip(t))
platform=well7();emitter=source7()
# Recessed waveguides and radial contact bores. The same six-bit pattern
# appears along the rim of the systems display in the preceding cut.
marks=Parts();boards=Parts()
for j in range(96):
    th=tau*j/96
    tangent=V((-sin(th),cos(th),0.))
    start=1.42+.296*((j*19)%7)/7
    end=3.45-.017*(j%9)
    color=GILT if j%4 else INK
    pts=[]
    for u,r in enumerate([start,2.17,2.31,2.54,end]):
        bend=(1 if j%2 else -1)*(.011 if u>=2 else 0.)
        pts.append(glob7(th+bend,0.,r)+V((0,0,.009)))
    trace7(marks,pts,.006 if j%8 else .014,color)
    for k in range(4):
        q=pts[-1]+tangent*(k-1.5)*.031
        marks.rod(q,q+V((0.,0.,.013)),.009,BEAM if (k+j)%6==0 else MIRROR,6)
    segment7(boards,3.603,3.826,th+.004,th+.059,.017,.027,SILK if j%4 else INK,4)
    for k in range(3):
        a=th+.011+.015*k
        segment7(marks,3.619,3.706+.083*((k+j)%3==1),a,a+.0065,.021,.005,MIRROR if k%2 else GILT,2)
    if j%4==0:
        p=glob7(th+.03,0.,2.9)+V((0.,0.,.084))
        marks.ring(p,Z,.095,.017,.032,GILT,24)
        marks.rod(p-V((0,0,.081)),p,.081,DARK,18)
        marks.rod(p,p+V((0,0,.058)),.024,BEAM,8)
marks.put('Optical backplane / bond traces')
boards.put('Isolated sensor windows')
under=axis('Phase offsets / shell')
q=Parts()
for j in range(9):
    z=-1.68-j*.525;r=5.9+j*.78
    for k in range(24):
        th=k*tau/24+j*.083
        segment7(q,r,r+.105,th,th+.231,z,.124,PRISM if k%5 else MIRROR,8)
        segment7(q,r+.103,r+.118,th+.017,th+.199,z-.036,.029,BEAM if k%4 else APRICOT,7)
for j in range(490):
    a=tau*rng.random();r=rng.uniform(4.63,15.73)
    v=polar8(a,r,rng.uniform(-7.6,-.52))
    netnode7(q,v,rng.uniform(.005,.033),BEAM if j%4 else AQUA)
    if j%13==0:trace7(q,[v,v+V((0,0,rng.uniform(.381,2.91)))],.0044,BEAM)
q.put('Deep archive',under)
clock(under,'rotation_euler',lambda t:(0.,0.,-.085*t))

portals,mirrors,ways=[fan(obj,6) for obj in (door7(),gateheart7(),path7())]
# Alternating sides turn on before the golden reference beam.
order=(1,4,0,3,5,2)
anchors=[.5*tau/6+tau*j/6 for j in range(6)]
spectrum=[(.076,.716,1.),(.99,.508,.099),(.238,.346,1.),
          (.137,1.,.831),(.751,.283,1.),(1.,.612,.199)]
trains=[lumen7(ROOM[i]+' / packet',spectrum[i],7.2) for i in range(6)]
needle=lumen7('Clock edge',(1.,.825,.581),16.1)
edge=lumen7('Trace / ice',(.258,.771,1.),5.44)
for i,obj in enumerate(fan(spire7(),42)):
    theta=tau*i/42
    pose(obj,theta,rng.uniform(20.,36.),rng.uniform(-8.,4.))
    obj.scale=(rng.uniform(.6,1.32),1.,rng.uniform(.58,2.9))
# Paths are actual splines. The luminous head and tail travel different
# sections of each Bezier-like arc. They do not rotate along with the camera.
def strand(label,points,diameter,paint,when,duration=.86,length=.17,settle=False):
    c=bpy.data.curves.new(label,'CURVE');c.dimensions='3D'
    c.resolution_u=1;c.bevel_resolution=0;c.bevel_depth=diameter;c.fill_mode='FULL'
    c.bevel_factor_mapping_start='SPLINE';c.bevel_factor_mapping_end='SPLINE'
    q=c.splines.new('POLY');q.points.add(len(points)-1)
    for slot,v in zip(q.points,points):slot.co=(*v,1.)
    item=ob(label,c);c.materials.append(paint)
    for key,delay in (('bevel_factor_end',0.),('bevel_factor_start',length)):
        if settle and delay:continue
        for k in range(17):
            u=k/16
            kv(c,key,.58*u+.42*u*u,1+fps*(when-duration+duration*u+delay))
    return item
for seq,i in enumerate(order):
    a=anchors[i];hit=ARRIVALS[seq];tone=trains[i]
    portal=pose(portals[i],a,13.3,0)
    text0=font('Channel',(0,-.78,5.27),ROOM[i],.281,INK,parent=portal)
    font('Channel address',(0,-.78,4.83),'0'+str(i+1),.47,INK,parent=portal)
    pose(ways[i],a,0.,0.)
    heart=pose(mirrors[i],a,13.3,0)
    clock(heart,'scale',lambda t:(.0003+.9997*wind(t,hit-1.02,hit-.76),1.,1.))
    gate_lamp=light('Relay '+str(i),polar8(a,11.74,2.51),None,spectrum[i],0,1.5,'POINT')
    clock(gate_lamp.data,'energy',lambda t:595.*wind(t,hit-1.04,hit-.78)*(1.-.889*wind(t,hit-.78,hit)),77)
    # A physical return with tiny secondary tendrils and a closed return line.
    for j in range(11):
        u=(j-5.)/5.
        phase=rng.uniform(0,tau)
        def fibre(x):
            env=sin(pi*x)
            radius=13.008-12.91*x
            theta=a+(.23+.042*u)*env+.029*u+.012*sin(14*x+phase)*env
            z=2.79*(1-x)+1.886*x+(.713*u-1.061)*env+.084*sin(18*x+phase)*env
            return polar8(theta,radius,z)
        samples=[fibre(v) for v in np.linspace(0,1,51)]
        strand('Receive / '+ROOM[i],samples,.031 if j==5 else .0104 if j%2 else .0053,
               needle if j==5 else tone,hit+.021*abs(j-5),.944+j*.019,.066+.027*(j%5))
        if j==5:
            strand('Latch / '+ROOM[i],samples,.0036,tone,hit,.877,.11)
    packet=light('Travelling data / '+ROOM[i],(0,0,0),None,spectrum[i],0,.271,'POINT')
    def send(t):
        v=clamp((t-hit+.921)/.921)
        return polar8(a+.205*sin(pi*v),12.91-12.88*v,.37+.055*cos(14*v)+1.47*v**3)
    clock(packet,'location',send,132)
    clock(packet.data,'energy',lambda t:89*wind(t,hit-.987,hit-.813)*(1.-wind(t,hit-.063,hit+.083)),130)
    # Channel indicators inlaid in the deck between the well and the bridge.
    group=Parts()
    for j in range(25):
        r=1.43+.114*j
        for k in (-1,1):
            arc=a+pi/2+k*(.016+.37/(r+.06))
            segment7(group,r-.035,r+.032,arc-.031,arc+.031,.026,.012,tone,4)
    reg=group.put('Write '+ROOM[i])
    clock(reg,'location',lambda t:(0,0,-.19*(1.-wind(t,hit-.263,hit+.054))))
    print('FIRST_LIGHT',ROOM[i],int(round(hit*fps))+1,flush=True)
# The nucleus remains at the focal point. The optical shell is written in
# six separate banks. It can never be mistaken for a second human operator.
brain,banks,sparks=lens7(False,True)
rim8=horizon7()
for obj in (brain,rim8):obj.location=(0,0,1.886)
# Use the rotation paired with the inverse basis in Kernel.lens7. Otherwise
# the rotating silicate tiles close the forward aperture on the last beat.
kcurve(brain,'rotation_euler',lambda t:(.179+.127*sin(t*4),.34*t,2.*t),49)
clock(rim8,'rotation_euler',lambda t:(.183+.135*sin(t*1.47),.612-.077*t,-.79*t))
clock(sparks,'rotation_euler',lambda t:(.27*t,.081*t,.394*t))
for j,bank in enumerate(banks):
    hit=ARRIVALS[j]
    clock(bank,'scale',lambda t:(.0001+wind(t,hit-.019,hit+.39),)*3)
    clock(bank,'rotation_euler',lambda t:(0,.04*sin(3*t+j),2.3*(1.-wind(t,hit,hit+.84))+.169*t))
for obj in brain.children:
    if obj in banks:continue
    start=4.684 if 'scrim' in obj.name.lower() else 3.47 if obj==sparks else .889
    clock(obj,'scale',lambda t:(.00001+wind(t,start,5.26 if obj!=sparks else 5.553),)*3)
clock(rim8,'scale',lambda t:(.0001+wind(t,4.57,LOCK),)*3)
# Materialize latitude after latitude. Adjacent fibres have correlated
# colours, but each follows its own 3D path through the optical centre.
for j in range(37):
    b0=math.asin((j+.5)/18.5-1.)
    onset=1.02+.096*j
    for half in range(2):
        pts=[]
        for k in range(36):
            t=k/35.
            a=tau*j/11+pi*half+pi*1.814*t
            r=.888+(.74+.088*sin(j*.77))*(1.-t)**2
            pts.append(glob7(a,b0-.24*(1-t),r)+V((0,0,1.886)))
        strand('Latitude scan',pts,.0042 if half else .0074,trains[(j//6)%6] if half else edge,
               onset+.704,.891,.161+(j%5)*.031)
# Traverse a field of six ascending constellations and leave the last glint
# on the axis that becomes the physical emitter on the next cut.
for j in range(6):
    root8=axis('Charge / '+ROOM[j],(0,0,1.886))
    bits=Parts()
    for k in range(169):
        a=tau*k*.61803398875
        u=(k+.5)/169.
        p=glob7(a,math.asin(u*2-1),rng.uniform(.87,1.479))
        r=rng.uniform(.0021,.0115)
        netnode7(bits,p,r,needle if k%7==0 else trains[j] if k%3==0 else PRISM)
        if k%9==0:trace7(bits,[p,p*1.074],r*.31,BEAM)
    bits.put('Dust of light',root8)
    clock(root8,'rotation_euler',lambda t:(j*.419,-.55*t+.161*j,t*(.78+.07*j)))
    hit=ARRIVALS[j]
    clock(root8,'scale',lambda t:(.0001+wind(t,hit-.04,hit+.5)*(1.47-.74*wind(t,hit+.48,LOCK+.22)),)*3,80)
startlight=light('Zero tick',(0,0,2.043),None,(.926,.601,.311),0,.315,'POINT')
clock(startlight.data,'energy',lambda t:3.8+18.*slip(t)+56.*event(t)+51.*exp(-((t-LOCK)/.231)**2),130)
# Three instruments count phase, compare means and finally run in unison.
for j in range(3):
    orbit=axis('Clock balance %d'%j,(0,0,1.886))
    d=Parts()
    for k in range(16):
        a=tau*k/16.
        segment7(d,1.226+j*.039,1.241+j*.039,a+.04,a+.381,0,.013,[AQUA,GILT,BEAM][j],12)
        netnode7(d,glob7(a,.0,1.251+.039*j),.027 if k%4==0 else .012,APRICOT if j else edge)
    d.put('Escapement',orbit)
    t0=2.1+.82*j
    clock(orbit,'scale',lambda t:(.00001+wind(t,t0,t0+.426)*(1.56-.653*wind(t,t0+.46,LOCK+.064)),)*3)
    clock(orbit,'rotation_euler',lambda t:(.523*(j-1)+.39*sin(.8*t+j),.319*j+1.477*(1-wind(t,t0,LOCK)),t*(1.+.42*j)))
def crane(t):
    # The dolly stays inside the ring of portals. Rise, radius and yaw are
    # coupled so the approach has one continuous optical velocity.
    height=1.87+15.99*(1.-t)**1.81+.379
    a=-.696+.838*t
    back=5.63+4.08*sin(pi*t)**1.46
    return ((back*sin(a),-back*cos(a),height),(.0,0,1.06+.825*t),26.+9.8*t,11.7*(1-t)-.81)
camera(crane,aperture=5.34)
