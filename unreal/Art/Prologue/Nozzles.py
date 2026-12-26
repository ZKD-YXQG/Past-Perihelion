"""Sequence six ignitions with ionised exhaust, magnet sheath and luminous erosion products."""
s.view_settings.exposure=.014
s.cycles.transparent_max_bounces=25
s.cycles.volume_biased=True
s.cycles.volume_step_rate=3.1
s.cycles.volume_max_steps=32
nozzle=Parts()
for idx,(x,y,z,r) in enumerate(bell):
    node=axis('Field coil · %02d'%idx,(x,y,z),ship)
    start=.151+[.09,.135,0,.038,.194,.232][idx]
    def openValve(t):return smooth((t-start)/.137)
    power=emiss(bpy.data.materials['Magnetic pinch %02d'%idx])
    kcurve(power,'default_value',lambda t:.08+23.*smooth((t+.097-start)/.19)*(1+.036*sin(81*t)),90)
    light1=light('Ignition %02d'%idx,(-2,0,0),None,(.091,.439,1.),0,r*.69,'POINT',parent=node)
    fade(light1.data,lambda t:(openValve(t)*376.+456.*exp(-((t-start-.106)/.032)**2))*r**2,n=63)
    m=material('Xenon • sonic expansion',(.08,.322,1.))
    m.cycles.emission_sampling='NONE'
    n,wire=graph(m)
    def op(kind,a,b):return n('Math',{0:a,1:b},operation=kind).outputs[0]
    def add(a,b):return op('ADD',a,b)
    def mul(a,b):return op('MULTIPLY',a,b)
    co=n('TexCoord').outputs['Generated']
    ray=n('SeparateXYZ',{0:co})
    u,v,w=ray.outputs[0],ray.outputs[1],ray.outputs[2]
    d=op('SUBTRACT',1,u)
    radial=n('VectorMath',{0:n('CombineXYZ',{0:0,1:v,2:w}).outputs[0],1:(0,.5,.5)},operation='DISTANCE').outputs[1]
    flow_time=n('Value').outputs[0];kcurve(flow_time,'default_value',lambda t:4.3*t+idx*.27)
    offset=n('VectorMath',{0:co,1:(5.,1.,1.)},operation='MULTIPLY').outputs[0]
    offset=n('VectorMath',{0:offset,1:n('CombineXYZ',{0:flow_time}).outputs[0]},operation='ADD').outputs[0]
    grain=n('TexNoise',{'Vector':offset,'Scale':3.49,'Detail':3.2,'Distortion':.33,'Roughness':.71}).outputs[0]
    plume_width=add(.16,add(mul(.193,d),mul(.031,op('SINE',mul(44.,op('POWER',d,.78)),0.))))
    surf=op('DIVIDE',mul(radial,add(.84,mul(.44,grain))),plume_width)
    profile=op('POWER',math.e,mul(-3.47,mul(surf,surf)))
    value=mul(mul(op('POWER',u,4.8),add(.26,mul(1.57,grain))),profile)
    # The volume emits along the full flight axis. Its length and field intensity are independently keyed.
    intensity=n('Value').outputs[0];kcurve(intensity,'default_value',lambda t:4.73/r*openValve(t)**.64*(.96+.042*sin(71*t+.78*idx)),72)
    curve=n('ValToRGB',{0:add(mul(.78,surf),mul(.43,d))})
    cr=curve.color_ramp;cr.elements.remove(cr.elements[1]);cr.interpolation='EASE'
    for i,(pos0,c) in enumerate([(.0,(.86,1.,1.)),(.27,(.213,.685,1.)),(.55,(.08,.243,1.)),(.83,(.165,.017,.502)),(1.,(.041,.0,.084))]):
        e=cr.elements.new(pos0) if i else cr.elements[0];e.position=pos0;e.color=(*c,1.)
    vol=n('VolumePrincipled',{'Density':0.,'Emission Color':curve.outputs[0],'Emission Strength':mul(intensity,value)})
    output=m.node_tree.nodes['Material Output']
    for link in list(output.inputs['Surface'].links):m.node_tree.links.remove(link)
    wire(vol.outputs[0],output.inputs['Volume'])
    B=Parts()
    B.lathe((0,0,0),X,[(-12.61*r,r*1.61),(-.07*r,r*1.17),(.21*r,r*.81)],m,48)
    plume=B.put('Ionised jet',node)
    kcurve(plume,'scale',lambda t:(.025+(.97+.045*sin(47*t+idx))*openValve(t),1.,1.),82)
    # Fine edge vanes and concentric reflectors carry the hot side into the dark face.
    for a in np.arange(0,tau-.0001,tau/60.):
        p=lambda dx,f:(x+dx,y+r*f*cos(a),z+r*f*sin(a))
        nozzle.rod(p(-.49,1.018),p(7.91,.982),.083,steel,6)
        nozzle.box(p(-.46,1.018),(1.96,.34,.38),D if int(100*a)%4 else H,(a,0,0))
        if int(99*a)%4==0:nozzle.box(p(-1.51,1.019),(.178,.171,.234),led,(a,0,0))
    ion=sphere('Ion trail',(0,0,0),0,actinic,node,8)
    for j in range(96):
        t=rng.uniform(start+.033,.998)
        a=tau*rng.random();rho=r*rng.uniform(.141,.873)
        y0=rho*cos(a);z0=rho*sin(a)
        o=clone(ion,(0,y0,z0),node);o.rotation_euler=(0,-pi/2,0)
        f=1+t*N;df=rng.uniform(8.5,34.);k=rng.uniform(1.,2.16)
        pos(o,(.0,y0,z0),f);pos(o,(-df*6.91,k*y0,k*z0),f+df)
        w=rng.uniform(.014,.038)
        for p0,a0 in [(0,0),(.13,1),(.646,.41),(1,0)]:
            kv(o,'scale',(w*a0,w*a0,w*33*a0),f+p0*df)
nozzle.put('Vector ends',ship)
camera(lambda t:((-372-209*t,-142.-165*t,48.+62.*t),(-204.+18*t,3.,-2.-4*t),33+6*t,11.-8*t))
