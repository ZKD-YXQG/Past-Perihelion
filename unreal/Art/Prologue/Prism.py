"""A spatialised process scheduler. No other intelligence has been booted."""
load('Deck');load('Lattice');load('Kernel')
broken=shot in ('rupture','disconnect')
s.cycles.max_bounces=5;s.cycles.diffuse_bounces=1;s.cycles.transmission_bounces=3
s.cycles.glossy_bounces=3;s.cycles.transparent_max_bounces=7
s.render.use_motion_blur=False;s.view_settings.exposure=-.37
s.world=bpy.data.worlds.new('Noon');s.world.use_nodes=True
n,wire=graph(s.world);environment=s.world.node_tree.nodes['Background']
height=n('SeparateXYZ',{0:n('TexCoord').outputs['Generated']}).outputs[2]
gradient=n('MapRange',{0:height,1:-.31,2:.631},clamp=True).outputs[0]
r=n('ValToRGB',{0:gradient});r.color_ramp.interpolation='EASE'
r.color_ramp.elements[0].color=(.309,.498,.891,1.);r.color_ramp.elements[1].color=(.09,.111,.183,1.)
r.color_ramp.elements.new(.303).color=(.939,.97,1.,1.)
r.color_ramp.elements.new(.51).color=(.492,.633,.936,1.)
wire(r.outputs[0],environment.inputs[0]);environment.inputs[1].default_value=1.5
# Warm, hard key and large cyan fill. Incoming radiation cuts to scattered red failsafe light.
def cutenv(t):
    if not broken:return 1.
    return (1.-.996*smooth((t-.243)/.178))+8.24*exp(-((t-.238)/.027)**2)
def emissive7(node,value):
    kcurve(node,'default_value',lambda t:value*cutenv(t),65)
if broken:
    emissive7(environment.inputs[1],1.5)
    for material7 in [OPAL,PEARL,PRISM,PURPLE,AQUA,APRICOT,BEAM,GLASS]:
        socket=emiss(material7);emissive7(socket,socket.default_value)
for lamp7 in [sun((-.341,.426,.921),(.991,.851,.716),3.93,1.26),light('Ice',(-2.1,-1.83,4.0),(0,0,1.62),(.67,.89,1.),80,2.82,'AREA',.51),light('Pink',(2.8,.641,2.1),(0,0,.963),(1.,.39,.42),69.,1.74,'AREA',.29)]:
    if broken:
        value=lamp7.data.energy
        fade(lamp7.data,lambda t:value*cutenv(t),n=71)
if broken:
    pulse=light('Emergency',(-1.6,-1.,1.94),(0.,.172,1.2),(1.,.069,.01),0,1.617,height=.431)
    fade(pulse.data,lambda t:smooth((t-.31)/.12)*(19.8+9.11*sin(22*t)),n=64)
    pulse=light('Core power',(1.5,.63,3.8),(0,0,1.),(.074,.33,1.),0,3.17,'AREA',.72)
    fade(pulse.data,lambda t:smooth((t-.31)/.12)*69.,n=28)
    pulse=sun((.176,.671,-.583),(.176,.435,1.),.0,7.)
    fade(pulse.data,lambda t:smooth((t-.29)/.185)*.431,n=32)
base=well7();walk=path7();door=door7();heartbeat=gateheart7();monolith=spire7()
chair=source7();halo=horizon7()
who,banks,trail7=lens7(False,selection!='manifest')
if not broken:
    tint=APRICOT.node_tree.nodes['Principled BSDF'].inputs
    tint['Emission Color'].default_value=(1.,.192,.021,1.)
    tint['Emission Strength'].default_value=2.95
def shellpos(t):return (0,0,1.881+.051*sin(t*5.)-.407*(smooth((t-.41)/.461) if broken else 0))
for field in [who,halo]:kcurve(field,'location',shellpos,n=33)
kcurve(halo,'rotation_euler',lambda t:(.18*sin(4*t),.243+.115*t,-1.722*t),n=31)
kcurve(who,'rotation_euler',lambda t:(.179+.127*sin(t*4),.34*t,2.*t),n=35)
kcurve(trail7,'rotation_euler',lambda t:(.621*t,.14,1.263*t))
if broken:
    kcurve(halo,'scale',lambda t:(1+.71*smooth((t-.24)/.171),1-.9999*smooth((t-.29)/.182),1-.9999*smooth((t-.283)/.151)),61)
    for j,bank in enumerate(banks):
        kcurve(bank,'location',lambda t:(cos(j*2.094)*4.1*smooth((t-.29-.043*j)/.32),sin(j*2.094)*4.3*smooth((t-.311-.042*j)/.33),-2.64*smooth((t-.39-.046*j)/.31)),48)
        kcurve(bank,'scale',lambda t:(1.-.9999*smooth((t-.372-.041*j)/.38),)*3,57)
    kcurve(who,'scale',lambda t:(1.-.62*smooth((t-.348)/.302),)*3,42)
    remnant=Parts()
    for k in range(251):
        d=glob7(tau*k/251,pi*(k%21/21-.5),.31+.012*cos(k))
        netnode7(remnant,d,.004+(k%7)*.002,RED)
    abort7=remnant.put('Surviving bus',who)
    kcurve(abort7,'scale',lambda t:(.0003+smooth((t-.246)/.179),)*3,26)
else:
    for j,bank in enumerate(banks):
        kcurve(bank,'rotation_euler',lambda t:(.031*sin(7*t+j),.021*cos(11*t+j),t*(.33+.046*j)),39)
radiance=light('Core caustic',(0,0,1.86),None,(1.,.34,.079),0,.287,'POINT')
fade(radiance.data,lambda t:(18.6+4*sin(9.36*t))*cutenv(t),n=51)
def dup7(src):
    o=src.copy();s.collection.objects.link(o)
    for obj in src.children:
        item=dup7(obj);item.parent=o
    return o
def facing7(o,t,d,z):
    o.rotation_euler=(0,0,t)
    o.location=(-d*sin(t),d*cos(t),z)
    return o
def echo7(src,count):
    return [src]+[dup7(src) for i in range(count-1)]
ways,gates,buses=[echo7(proto,6) for proto in (walk,door,heartbeat)]
for i,name in enumerate(['NAVIGATION','POWER','SHIELD','RESERVE','LIFE','ECHO']):
    a=(i+.5)*tau/6
    way=facing7(ways[i],a,0,0)
    gate=facing7(gates[i],a,13.3,0)
    gatepulse=facing7(buses[i],a,13.3,0)
    text7=font('Sector',(0,-.783,5.278),name,.297,INK,(pi/2,0,0),gate)
    font('Node',(0,-.78,4.821),'0'+str(i+1),.523,INK,(pi/2,0,0),gate)
    if not broken:
        kcurve(gatepulse,'location',lambda t:gate.location+V((0.,0.,.233*sin(7*t+i))),26)
    else:
        lag=.369+.055*sin(i*17)+.116*(i in (0,4))
        kcurve(gatepulse,'scale',lambda t:(1.-smooth((t-lag)/.083),1.,1.-smooth((t-lag-.033)/.172)),48)
        kcurve(gate,'location',lambda t:V((-13.3*sin(a),13.3*cos(a),-29.*(max(t-lag-.006,0.)**1.62))),44)
        kcurve(gate,'rotation_euler',lambda t:((t-lag)*.961 if t>lag else 0,smooth((t-lag)/.58)*(.7 if i%2 else -.7),a))
        kcurve(way,'rotation_euler',lambda t:(-.492*smooth((t-lag+.023)/.418),.765*smooth((t-lag-.066)/.317),a))
        kcurve(way,'location',lambda t:(0.,0.,-22.*(max(t-lag-.021,0.)**1.61)),31)
        if i<3 or i==5:
            scar=Parts()
            for v in (-1.,1.):
                scar.box((1.662*v,-.722,3.101),(.061,.121,6.219),RED)
                scar.rod((1.662*v,-.722,6.213),(0.,-.722,7.37),.076,RED)
                scar.box((.981*v,-.74,2.761),(.087,.041,5.103),RED,(0.,v*.36,.0))
            severed=scar.put('Island',gate)
            kcurve(severed,'scale',lambda t:(1.,1.,smooth((t-.281)/.043)),52)
            flare=light('Disconnect',(0,-.1,3.04),None,(1.,.047,.011),0,.421,'POINT',parent=gate)
            fade(flare.data,lambda t:2868.*exp(-((t-lag-.095)/.068)**2),n=43)
for j,item in enumerate(echo7(monolith,40)):
    t=j*tau/40
    facing7(item,t,rng.uniform(22.,36.),rng.uniform(-7.,6.44))
    item.scale=(rng.uniform(.48,1.38),1.,rng.uniform(.366,2.73))
    if broken:
        origin=item.location.copy();speed=rng.uniform(11.,27.)*(-1 if j%3 else 1.)
        kcurve(item,'location',lambda t:origin+V((0.,0.,speed*smooth((t-.31)/.6))))
# Data threads and suspended prismatic points. Outages affect both the geometry and the light source.
aether=axis('Packet field')
q=Parts()
for j in range(128):
    t=tau*j/128.;r=rng.uniform(5.1,19.)
    c=V((r*cos(t),r*sin(t),rng.uniform(-6.,9.)))
    v=q.rod(c,c+V((0,0,rng.uniform(.34,4.9))),rng.uniform(.003,.017),[BEAM,AQUA,GILT,PRISM][j%4],6)
    if j%3==0:
        crest(q,c,(.06,.06,.316),PRISM,t)
for j in range(611):
    a=tau*rng.random();r=rng.uniform(1.54,11.83)
    c=V((r*cos(a),r*sin(a),rng.uniform(-2.1,5.49)))
    d=rng.uniform(.003,.022)
    q.box(c,(d,d,1.45*d),[PRISM,AQUA,BEAM,GILT,BEAM,PURPLE][j%6],(a,a*3.,a))
q.put('Queued requests',aether)
kcurve(aether,'rotation_euler',lambda t:(.0,.077*t,.242*t))
kcurve(aether,'location',lambda t:(0.,0.,1.41*t))
# Intercepts are read along six independent rails around the globe.
for side in [-1.,1.]:
    radar=axis('Telemetry',(.0,0,1.883))
    plane=Parts()
    for j in range(3):
        a=side*.91+.052*j
        pts=[glob7(t,-.324+j*.025,1.297) for t in np.linspace(-pi*.5+a-.547,-pi*.5+a+.513,32)]
        trace7(plane,pts,.003,APRICOT if j==1 else INK)
    plane.put('Projection',radar)
    for k in range(2):
        tag=font('Intercept',(side*1.124,-.584,.099+k*.088),'VECTOR  /  A0'+str(k+1) if k else 'K-12   +   '+str(3+int(side)),.052,INK,parent=radar)
        tag.rotation_euler.z=-side*.24
    if broken:kcurve(radar,'scale',lambda t:(max(.0001,1-smooth((t-.263)/.23)),)*3)
    else:kcurve(radar,'rotation_euler',lambda t:(.0,.0,side*.111*sin(t*4)))
if broken:
    for i in range(192):
        a=tau*i/192;r=rng.uniform(1.19,5.819)
        v=V((r*cos(a),r*sin(a),rng.uniform(.126,4.528)))
        w=rng.uniform(.014,.146)
        sp=Parts();crest(sp,(0,0,0),(w,w*.6,w*rng.uniform(1.41,5.419)),rng.choice([RED,PRISM,PEARL,INK,MIRROR]),a,facets=4)
        t0=rng.uniform(.24,.564);o=sp.put('Fracture')
        o.location=v;kcurve(o,'scale',lambda t:(smooth((t-t0)/.046),)*3,n=17)
        vel=V((v.x,v.y,rng.uniform(-1.57,7.1)))*rng.uniform(.23,2.21)
        kcurve(o,'location',lambda t:v+vel*max(0.,t-t0)-V((0,0,1))*17.21*max(0.,t-t0)**2,n=21)
        kcurve(o,'rotation_euler',lambda t:(a+.58*t,11.52*t+v.x,a+7*t))
    camera(lambda t:((.41+1.827*t,-5.431-4.34*t,2.426+3.113*t),(-.14+.202*t,.027,1.976-.631*t),29.84-2.1*t,-1.-6.7*t))
elif shot=='sentience':
    load('WakePulse')
    # The opening frame already holds a sphere. Pan with the inbound
    # request, then pull away so that the outgoing paths remain in shot.
    camera(lambda t:((.63-2.48*t,-5.328-6.237*t,2.318+3.015*t),
        (-1.314*(1.-smooth(t/.338)),0.,1.937-.081*t),31.1-3.41*t,.39+2.08*t),aperture=6.8)
else:
    camera(lambda t:((-1.142+1.833*t,-11.41+5.717*t,4.781-3.162*t),(-.09+.126*t,.013,1.897-.041*t),25.+15.21*t,2.5-2.5*t),aperture=5.62)
if selection=='manifest':
    avatar,_,_=lens7(True,False)
    load('LatticeExport')
    selection='1'
