"""All passes in the common reference frame of the flying ship.
The incident stream runs astern and inboard from the port side. Time is in
seconds. Only a field impulse or actual contact may change a stone's velocity.
"""
def event7(t):return 1.+fps*t
def at7(o,p,v,when,radius,rng,expires=False,spin=.59):
    w=V([rng.uniform(-spin,spin) for _ in range(3)])
    a=V([rng.uniform(0,6) for _ in range(3)])
    # Two endpoints, including the half shutter outside either end of the take.
    for t in (-.03,sec+.03):
        pos(o,V(p)+(t-when)*V(v),event7(t))
        kv(o,'rotation_euler',a+w*t,event7(t))
    if expires:
        impacts7.append((o,V(p),V(v),when))
        kv(o,'scale',(radius,)*3,event7(when))
        kv(o,'scale',(.0001,)*3,event7(when+.03))
    else:o.scale=(radius,)*3
def field7(label,count,near,seed,dolly=None):
    # A body crossing y=0 is either a scripted contact or clears the full
    # envelope of the ship, including the two asymmetric heat exchangers.
    rr=random.Random(seed)
    mat=regolith()
    # Nine instanced originals. The wide encounter can resolve a foreground
    # body hundreds of pixels across. Give its surface the full crater mesh.
    shapes=[stone(label,mat,seed+i,5 if dolly else (3 if i<7 else 4)) for i in range(9)]
    close=[]
    for i in range(count):
        when=rr.uniform(-8.,sec+10.)
        x=rr.uniform(-350,520)
        z=rr.choice([-1,1])*rr.uniform(136.,596.) if not near else rr.uniform(79,227)
        if not near and i%5==2:
            x=rr.uniform(-1380.,-682.)
            z=rr.uniform(-372.,391.)
        r=(.21+rr.random()**4*5.1) if near else (.76+rr.random()**4*8.72)
        v=V((-93.2+rr.gauss(0,3.4),58.+rr.gauss(0,1.86),-8.91+rr.gauss(0,1.76)))
        p=V((x,0,z))
        # Prevent a chance intersection between visible geometry and camera.
        if not near and 0<z<316 and abs(x)<610:z+=292.
        p.z=z
        featured=False
        if dolly:
            point,r,featured=passing_stone(p,v,when,r,dolly,sec)
            p=V(point)
        obj=shapes[i] if i<len(shapes) else clone(shapes[i%len(shapes)],p)
        obj.animation_data_clear()
        at7(obj,p,v,when,r,rr,False,.25 if r>3 else .81)
        if featured:close.append((obj,i,r))
    for body,index,radius in close:
        # Make only the near-pass stone unique, after the instancing pass.
        body.data=body.data.copy()
        faces=body.data.polygons
        faces.foreach_set('use_smooth',np.ones(len(faces),dtype=np.bool_))
        body.data.update()
        print('PARALLAX',index,'radius',round(radius,3),'faces',len(faces),flush=True)
    return mat

def transparent7(label):
    m=bpy.data.materials.new(label);m.use_nodes=True
    m.node_tree.nodes.remove(m.node_tree.nodes.get('Principled BSDF'))
    return m
def visible7(o):
    o.visible_shadow=False;o.visible_glossy=False;o.visible_diffuse=False;o.visible_transmission=False
    return o
from FieldLaw import band as deflectorBand,port as deflectorPort
def impulse7(center,when,rank,radial,delay=.0):
    # Curved patch at the tangent to the envelope. The wave starts at the
    # contact and propagates outward. The remnant flows toward the stern.
    r=radial
    m=transparent7('Optical shear')
    n,wire=graph(m)
    def calc(k,p,q):return n('Math',{0:p,1:q},operation=k).outputs[0]
    uv=n('TexCoord').outputs['Generated'];uvw=n('SeparateXYZ',{0:uv})
    xy=n('TexCoord').outputs['UV']
    d=n('VectorMath',{0:xy,1:(.5,.5,0)},operation='DISTANCE').outputs[1]
    wr=n('TexNoise',{'Vector':uv,'Scale':7.3,'Detail':4.7,'Roughness':.641,'Distortion':.472}).outputs[0]
    phase=n('Value').outputs[0];gain=n('Value').outputs[0]
    for t,z,b in [(-.12,0,0),(-.01,0,.019),(.013,.037,6.2),(.085,.106,3.41),(.23,.203,1.23),(.4,.278,.582),(.72,.381,.38),(1.04,.469,0)]:
        kv(phase,'default_value',z,event7(when+t+delay))
        kv(gain,'default_value',b,event7(when+t+delay))
    dist=calc('ADD',d,calc('MULTIPLY',.049,wr))
    def shell(x,w):
        dx=calc('ABSOLUTE',calc('SUBTRACT',dist,x),0.)
        weight=calc('SUBTRACT',1,calc('MULTIPLY',w,dx))
        return calc('POWER',calc('MAXIMUM',0,weight),2)
    # Thin caustic, plus a broken interference wake with a quieter aft echo.
    ripple=n('TexNoise',{'Vector':uv,'Scale':39.,'Detail':4.1,'Roughness':.571,'Distortion':.719}).outputs[0]
    crest=calc('POWER',calc('MULTIPLY',1.57,ripple),3.3)
    main=calc('ADD',shell(phase,61.),calc('MULTIPLY',.251,shell(phase,19.)))
    rings=calc('MULTIPLY',crest,calc('ADD',main,calc('MULTIPLY',.43,shell(calc('MULTIPLY',phase,.748),103.))))
    energy=calc('MULTIPLY',calc('MULTIPLY',rings,gain),calc('ADD',.395,wr))
    lit=n('Emission',{0:(.217,.646,1.,1.),1:energy})
    wire(n('AddShader',{0:n('BsdfTransparent').outputs[0],1:lit.outputs[0]}).outputs[0],m.node_tree.nodes.get('Material Output').inputs[0])
    pts=[];faces=[];h=40
    for i in range(h+1):
        x=(2*i/h-1)*r
        for j in range(h+1):
            z=(2*j/h-1)*r
            # Lay the emissive crest on the same canopy as in commissioning.
            up,beam,depth=deflectorBand(center.x+x)
            up0,beam0,depth0=deflectorBand(center.x)
            theta=math.asin((center.z-up0)/depth0)+z/depth0
            pts.append((x,-beam*cos(theta)-center.y,up+depth*sin(theta)-center.z))
            idx=i*(h+1)+j
            if i*j:faces.append((idx-h-2,idx-1,idx,idx-h-1))
    o=visible7(mesh('Stand-off ripple',pts,faces,[m],smooth=True))
    coords=o.data.uv_layers.new(name="Wavefront")
    for loop in o.data.loops:
        i,j=divmod(loop.vertex_index,h+1)
        coords.data[loop.index].uv=(i/h,j/h)
    for t in (0,1.1):pos(o,V(center)-V((t*6,0,0)),event7(when+t))
    lamp=light('Field scattering',center,(0,0,0),(.181,.522,1.),0.,7.1,'POINT')
    for t,g in [(-.041,.0),(.041,95637*rank),(.18,14416*rank),(.67,631*rank),(.96,.0)]:
        kv(lamp.data,'energy',g,event7(when+t))

def ward7():
    rr=random.Random(179)
    stoneMat=field7('Ring dispersion',452,True,653)
    # Silhouettes beyond the nose stay in the plane of the ring.
    for i in range(47):
        p=V((rr.uniform(291,381),rr.uniform(-31,12),rr.uniform(51.,104.)))
        obj=stone('Near ring',stoneMat,113+i,3)
        at7(obj,p,(-85.3,55.7,-9.33),rr.uniform(-.86,7.22),rr.uniform(.18,2.02),rr)
    # Repeated, low-energy glances. The larger strike after this shot trips
    # the aft accelerometer at MET 105.34. It is counted on the bridge.
    for k,(pt,when,radius) in enumerate([((102,-55,20.3),3.39,2.81),((141,-56,9.),5.08,2.48),((168,-54,18.),6.31,3.106)]):
        p=V((pt[0],deflectorPort(pt[0],pt[2]),pt[2]))
        fragment=stone('Unbound',stoneMat,k+142,5)
        fragment.scale=(radius,)*3
        gain=(radius/2.)**1.4
        vin=V((-72,45,-8.03));vout=V((-69,-33,34.7))
        for t in (0,when-.058,when,when+.058,7.1):
            dt=t-when
            pos(fragment,p+vin*min(0,dt)+vout*max(0,dt),event7(t))
            kv(fragment,'rotation_euler',(.634*t,.238*t,.663*t+.82*max(0,dt)),event7(t))
        impulse7(p,when,gain,32.7+3.*radius)
        shear12(p,when,k,radius,vout,stoneMat)
        # Small flakes follow the glancing branch. They never reverse or home.
        dust=Parts()
        mat=material('Field excitation',(.26,.632,.991),.1,.34,4.01)
        for j in range(41):
            v=V((rr.gauss(-3,7),rr.uniform(-5,2),rr.gauss(.6,3.7)))
            dust.rod(v,v+vout.normalized()*rr.uniform(.16,1.45),rr.uniform(.012,.036),mat,4)
        d=visible7(dust.put('Recoil'))
        for t,g in [(0,.0001),(.056,.24),(.27,.73),(.481,.003)]:
            kv(d,'scale',(g,)*3,event7(when+t))
            pos(d,p+t*vout*.64,event7(when+t))
    # A running bank of coils in the service trench under each reflection.
    for i in range(8):
        lamp=light('Bank %02d'%i,(46.+i*16.84,-44.9,14.7),(0,0,0),(.086,.522,1.),0,5,'POINT')
        for t,g in ((1.6,0),(2.14,6750),(2.51,451),(7,264)):
            kv(lamp.data,'energy',g,event7(t+.082*i))

def inertial7():
    """Force explicit interpolation on the evaluated action slots.
    Blender's keyframe_insert API can choose a Bezier segment despite the
    user's linear insertion preference. An eased position can miss a contact
    by tens of metres. Audit each impact against its intended frame as well.
    """
    for act in bpy.data.actions:
        for layer in act.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for f in bag.fcurves:
                        if f.data_path not in ('location','rotation_euler','rotation_quaternion','scale'):continue
                        for k in f.keyframe_points:k.interpolation='LINEAR'
                        f.update()
    for obj,impact,velocity,when in impacts7:
        channels=[]
        for layer in obj.animation_data.action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    channels.extend(f for f in bag.fcurves if f.data_path=='location')
        assert len(channels)==3
        channels.sort(key=lambda c:c.array_index)
        def sample(t):return V([q.evaluate(event7(t)) for q in channels])
        distance=(sample(when)-impact).length
        delta=max(((sample(t+.05)-sample(t-.05))*10.-velocity).length for t in (when-.51,when-.21,when))
        print('TRAJECTORY',obj.name,'impact @',when,'offset m',round(distance,5),'dv m/s',round(delta,5),flush=True)
        assert distance<.002 and delta<.004,(obj.name,distance,delta)
impacts7=[]
