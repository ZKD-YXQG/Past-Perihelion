"""A volumetric approach display built around the bridge's optical bench."""
def vapor(c,power):
    m=bpy.data.materials.new('Collimated light');m.use_nodes=True
    g,w=graph(m)
    m.node_tree.nodes.remove(m.node_tree.nodes.get('Principled BSDF'))
    em=g('Emission',{0:(*c,1.),1:power})
    w(g('AddShader',{0:g('BsdfTransparent').outputs[0],1:em.outputs[0]}).outputs[0],
      m.node_tree.nodes.get('Material Output').inputs[0])
    return m,em.inputs[1]
fine,int1=vapor((.081,.534,.997),.428)
lat,int2=vapor((.141,.737,1.),.968)
route,int3=vapor((.386,.968,.741),2.8)
warning,int4=vapor((1.,.257,.069),2.64)
dot,int5=vapor((.624,.929,1.),2.06)
# Lines are filmed in world space: they parallax against the glass and its console.
def optic(o):
    o.visible_shadow=False;o.visible_diffuse=False;o.visible_glossy=False;o.visible_transmission=False
    return o
def path(o,pts,radius,pigment,loop=False):
    return optic(polyline('Phase line',pts,radius,pigment,o,loop))
def orb(o,r):
    for k in range(-5,6):
        phi=k*pi/12
        path(o,[(r*cos(phi)*cos(x),r*cos(phi)*sin(x),r*sin(phi)) for x in np.linspace(0,tau,85)[:-1]],
              r*(.0064 if k==0 else .0024),lat if k==0 else fine,True)
    for i in range(8):
        a=pi*i/8.
        path(o,[(r*cos(x)*cos(a),r*cos(x)*sin(a),r*sin(x)) for x in np.linspace(0,tau,75)[:-1]],r*.0018,fine,True)

if not damaged:
    # The ghosted equator, moon and incoming orbit use a different scale from the ship.
    carrier=axis('Mission globe',(2.28,.26,2.328))
    kcurve(carrier,'rotation_euler',lambda t:(.282+.132*t,.144,-.317+.514*t))
    orb(carrier,.231)
    for i,radius in enumerate([.333,.349,.381,.389,.396,.432,.49,.507]):
        path(carrier,[(radius*cos(x),radius*sin(x),0) for x in np.linspace(0,tau,128)[:-1]],.00141 if i in (1,3) else .00069,lat if i in (1,3) else fine,True)
    moon=axis('EOS / rendezvous',(-.32,-.784,.061),carrier)
    orb(moon,.101)
    path(moon,[(.108*cos(q),.108*sin(q),.0) for q in np.linspace(0,tau,83)[:-1]],.00298,route,True)
    for q in np.linspace(0,tau,59):
        path(carrier,[(.7*cos(q+x),.838*sin(q+x),.05+.15*cos(q+x)) for x in (0,.044)],.00091,fine)
    def course(t):
        return (-.247-.192*sin(t*2.84),.845-1.584*t,.19-.25*sin(t*3.69))
    path(carrier,[course(q) for q in np.linspace(0,1,107)],.0028,route)
    rr=random.Random(689)
    for i in range(91):
        a=rr.uniform(1.72,4.59);r=rr.uniform(.36,.51)
        p=V((r*cos(a),r*sin(a),rr.gauss(0.,.036)))
        path(carrier,[p,p+V((.006,.009,.004))],rr.uniform(.002,.004),warning if i%3 else dot)
    craft=axis('Guidance solution',course(.29),carrier)
    kcurve(craft,'location',lambda t:course(.26+t*.277),20)
    optic(sphere('Starship return',(0,0,0),.023,dot,craft,16))
    for j in range(4):
        a=j*pi*.25
        path(craft,[(.082*cos(q)*sin(a),.128*sin(q),.082*cos(q)*cos(a)) for q in np.linspace(0,tau,48)[:-1]],.0017,route,True)
    ls=light('Virtual bounce',(1.11,.096,2.55),(1.3,0,1.21),(.177,.778,1),2.,.77,'AREA',.306)
    for txt,xx,y,z in [('AEGIR',2.32,.142,2.672),('EOS     /     00°',2.02,-.668,2.184),('TRANSFER    07',2.18,.811,2.496)]:
        optic(font('Target tag',(xx,y,z),txt,.041,dot,(pi/2,0,-pi/2)))
    for j in range(3):
        path(None,[(1.23,.44-j*.431,1.748),(2.28,.4-j*.451,2.194)],.0007,fine)
else:
    # The contact reticle floats above the return surface and disappears on loss of lock.
    anchor=axis('Range relief',(1.126,.319,1.385))
    kcurve(anchor,'rotation_euler',lambda t:(-.19+.09*t,.29,.37*t))
    for j in range(3):
        h=j*.037-.037
        path(anchor,[(.024*cos(q),.121*sin(q),h+.036*cos(q)) for q in np.linspace(0,tau,96)[:-1]],.00036,lat,True)
    for j in range(31):
        a=tau*j/31
        z=.074*sin(j*2.7)
        p=V((.026*cos(a),.107*sin(a),.071*cos(a)))
        path(anchor,[p,p+V((0.,0.,z*.46))],.000196,lat)
        path(anchor,[p+V((0.,0.,z*.46)),p+V((.002,.0002,z*.46+.0016))],.00097,warning if j%5==0 else dot)
    for m,val in [(int2,.41),(int5,.911),(int4,1.13)]:
        for sec0,level in [(0,1),(.91,1),(1.33,.12),(1.42,1),(1.74,.1),(1.96,1.66),(2.26,0),(2.45,.74),(2.52,0),(2.69,.58),(2.73,0)]:
            kv(m,'default_value',val*level,1+sec0*fps)
