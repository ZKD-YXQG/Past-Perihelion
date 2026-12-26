"""Thermal bow layer, vortices, incandescent spall and ground-driven snow.
Earthlike atmosphere over the cold hemisphere; motion is expressed in ship space."""
entry=shot=='fall'
crash=shot in ('plough','strikeice')
weather_rng=random.Random(89652)
def ramp_heat(t):
    if entry:return (.14+.86*smooth((t+.6)/4.))*(1-.85*smooth((t-6.3)/5.8))
    return .15*(1-smooth(t/2.3))
def bow_material(layer):
    name='Ablation • '+str(layer)
    m=material(name,(.064,.011,.003))
    n,L=graph(m);node=m.node_tree
    node.nodes.remove(node.nodes.get('Principled BSDF'))
    def calc(typ,a,b):return n('Math',{0:a,1:b},operation=typ).outputs[0]
    def cut(t,a,b):return n('MapRange',{'Value':t,'From Min':a,'From Max':b},interpolation_type='SMOOTHSTEP').outputs[0]
    uv=n('TexCoord').outputs['Generated']
    posx=n('SeparateXYZ',{0:uv}).outputs[0]
    p=n('Mapping',{'Vector':uv,'Scale':(3.7,15.+3*layer,17.+layer)})
    kv(p.inputs['Location'],'default_value',(0.,0.,2.*layer),1)
    kv(p.inputs['Location'],'default_value',(sec*1.917,.4,2.*layer+.16),N)
    vort=n('TexNoise',{'Vector':p.outputs[0],'Scale':1.12,'Detail':4.,'Roughness':.59,'Distortion':.362}).outputs[0]
    bands=n('TexNoise',{'Vector':p.outputs[0],'Scale':3.88,'Detail':2.1,'Roughness':.445,'Distortion':.31}).outputs[0]
    h=calc('ADD',calc('MULTIPLY',vort,.762),calc('MULTIPLY',bands,.238))
    scale=cut(posx,.09,1.)
    edge=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    density=cut(calc('ADD',h,calc('MULTIPLY',.14,scale)),.451+.028*layer,.822)
    core=calc('MULTIPLY',calc('POWER',density,1.7),calc('ADD',.156,calc('POWER',edge,1.41)))
    temp=calc('ADD',calc('MULTIPLY',posx,.441),calc('MULTIPLY',density,.644))
    palette=n('ValToRGB',{0:temp})
    palette.color_ramp.elements[0].position=.23;palette.color_ramp.elements[0].color=(.54,.028,.002,1)
    palette.color_ramp.elements[1].position=.94;palette.color_ramp.elements[1].color=(1.,.81,.61,1)
    palette.color_ramp.elements.new(.537).color=(1.,.133,.012,1)
    palette.color_ramp.elements.new(.8).color=(1.,.38,.061,1)
    power=n('Value')
    for j in range(60):
        t=sec*j/59
        kv(power.outputs[0],'default_value',ramp_heat(t)*(6.6-layer*2.3)*(1+.066*sin(19*t)),1+(N-1)*j/59)
    heat=calc('MULTIPLY',power.outputs[0],calc('MULTIPLY',core,calc('POWER',scale,1.22)))
    flare=n('Emission',{0:palette.outputs[0],1:heat})
    add=n('AddShader',{0:n('BsdfTransparent').outputs[0],1:flare.outputs[0]})
    L(add.outputs[0],node.nodes.get('Material Output').inputs[0])
    return m
def flowing_skin(label,curve,centre,material,thickness):
    verts=[];faces=[];steps=80
    for i,(x,ry,rz,z0) in enumerate(curve):
        for j in range(steps):
            a=tau*j/steps
            amp=1+thickness*(.477*sin(a*5+i*.61)+.279*cos(a*11+i*.63)+.123*cos(a*17-i*.55))
            verts.append(centre+V((x,cos(a)*ry*amp,z0+sin(a)*rz*amp)))
            if i:
                k=(i-1)*steps+j;right=(i-1)*steps+(j+1)%steps
                faces.append((k,right,right+steps,k+steps))
    o=mesh(label,verts,faces,[material],parent=hull,smooth=True)
    o.visible_shadow=False;o.visible_diffuse=False;o.visible_glossy=False;o.visible_transmission=False
if (entry or crash) and shot!='strikeice':
    bow=bow_material(0); wakefilm=bow_material(1)
    spine=[(261,.028,.028,4),(259,12,10,4),(254,21,16,4),(242,32,23,4),(223,42,32,5),(198,48,39,6),(173,51,43,6),(134,54,47,5),(94,59,51,6),(46,67,59,8),(-10,77,68,9),(-83,91,76,13),(-164,107,92,18),(-273,139,114,26)]
    flowing_skin('Bow shock',spine,V((0,0,0)),bow,.046)
    for sgn in (-1,1):
        wing=[(50,.05,.05,3),(41,4,5,2),(2,8,11,1),(-78,13,15,0),(-191,17,17,8),(-296,24,26,13)]
        for dy,dz in ((48,1),(76,4),(99,12)):
            flowing_skin('Lift vortex',wing,V((-dy*.54,sgn*dy,dz)),wakefilm,.36)
    for loc in [(208,-47,9),(249,-13,27),(109,-42,28),(-67,-68,10)]:
        rim=light('Corona',loc,(0,0,0),(1.,.289,.089),0,19.,'POINT',parent=hull)
        for j in range(41):
            t=j/40
            kv(rim.data,'energy',(87122.+21000*sin(73*t))*ramp_heat(t*sec),1+t*(N-1))
    coal=material('Spall',(.691,.092,.011),.31,.56,4.03)
    core=material('Hot rim',(1.,.431,.091),.14,.62,6.24)
    for i in range(28 if entry else 9):
        rr=weather_rng
        start=rr.uniform(-1.22,10.9 if entry else 1.42)
        span=rr.uniform(.714,1.74)
        debris=Parts()
        point0=V((rr.uniform(144,237),-rr.uniform(31.,51.),rr.uniform(-19.,36.)))
        for j in range(13):
            p=V((rr.uniform(-114,0),rr.gauss(-6.,4),rr.gauss(0,8.1)))
            radius=rr.uniform(.037,.183)
            debris.rod(p,p+V((-rr.uniform(1.,13.),-.14,.29)),radius,coal if j%3 else core,4)
        o=debris.put('Thermal wake',hull);o.visible_shadow=False
        for t in (0,.193,.515,.86,1):
            f=1+(start+span*t)*fps
            pos(o,point0+V((-661.*t,-26.*t-5*sin(4*t),81*t*t)),f)
            kv(o,'scale',(max(.0001,sin(pi*t)**.5),)*3,f)
    soot=field('Turbine smoke',(.051,.037,.029),.076,0,8.8,4.67)
    for i in range(6):
        bloom('Engine trail',(-103.,-38.,7.),(253,41,49),soot,-3.72+i*2.75,4.86,(-533.,-9.,84.),hull)
if crash:
    thrown=field('Aerated ice',(.438,.586,.727),.102,.007,3.923,3.4)
    for i in range(4):
        bloom('Leading apron',(108.+23*i,-1.,-.8),(83.,137.,57.),thrown,2.17+i*.59,6.15,(64.,-64.,42.3+i*2))
    dirt=field('Regolith',(.083,.068,.055),.066,.0,2.47,4.7)
    for i in range(3):
        bloom('Thrown soil',(91.+33*i,-4.,3.1),(95.,66.,47.),dirt,2.517+i*.75,7.12,(24.,-45.,29.7))
if not entry:
    # Distinct near and far wind streaks. Each packet drifts with the same crosswind.
    rr=weather_rng
    thin_ice=material('Blown powder',(.71,.85,1.),.03,.832,.167)
    grain=material('Driven ice',(.742,.833,.855),.13,.63,.251)
    for i in range(21):
        dust=Parts()
        for j in range(169):
            p=V((rr.uniform(-255,524),rr.uniform(-434,33),rr.uniform(-17,161)))
            w=rr.uniform(.013,.059)
            dust.rod(p,p+V((-5.3*w,2.16*w,-1.76*w)),w,grain if j%6==0 else thin_ice,3)
        packet=dust.put('Blowing snow')
        packet.visible_shadow=False
        kcurve(packet,'location',lambda u:(-sec*(17.+i*.336)*u,sec*6.1*u,-sec*2.55*u+1.13*sin(tau*u*2+i)))
    if not crash:
        fog=field('Glacier spray',(.489,.652,.729),.014,.0,1.69,3.4)
        for i in range(8):
            bloom('Katabatic drift',(314-78*i,-55.,3.7),(213.,109.,23.),fog,-16.+2.71*i,24.,(-281,84,13.))
