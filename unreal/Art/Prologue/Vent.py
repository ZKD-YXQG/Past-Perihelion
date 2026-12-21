"""Shot-space ballistics, fractured skin, vapor and a rotating swarm."""
import bmesh
from mathutils import noise
s.cycles.volume_step_rate=4.9
s.cycles.volume_max_steps=28
s.cycles.volume_bounces=0
def stone(label,mat,seed,n=4):
    tmp=bmesh.new()
    bmesh.ops.create_icosphere(tmp,subdivisions=n,radius=1.)
    points=tmp.verts
    random0=random.Random(851+seed)
    v=V([random0.uniform(-100,100) for _ in range(3)])
    axes=V([random0.uniform(.75,1.26) for i in range(3)])
    dents=[(V([random0.gauss(0.,1.) for _ in range(3)]).normalized(),random0.uniform(.086,.461)) for j in range(29)]
    for p in points:
        u=p.co.copy()
        a=noise.fractal(v+u*1.79,1.1,2.3,5)
        b=noise.fractal(v+u*16,.92,2.31,2)
        deform=1.17+.241*a+.067*b
        for c,r in dents:
            u0=(u-c).length/r
            if u0<1.34:deform+=r*(.161*exp(-((u0-1)/.158)**2)-.311*exp(-u0*u0*1.9))
        p.co=u*axes*deform
    tmp.normal_update()
    m=bpy.data.meshes.new(label);tmp.to_mesh(m);tmp.free()
    m.materials.append(mat)
    return ob(label,m)
def regolith():
    m=material('Chondrite',(.072,.062,.057),.22,.742)
    bs=m.node_tree.nodes.get('Principled BSDF')
    n,wire=graph(m)
    v=n('TexCoord').outputs['Generated']
    grit=n('TexNoise',{'Vector':v,'Scale':58.,'Roughness':.794,'Detail':6.,'Distortion':.46})
    edge=n('ValToRGB',{0:grit.outputs[0]})
    edge.color_ramp.elements[0].color=(.019,.021,.024,1.);edge.color_ramp.elements[0].position=.26
    edge.color_ramp.elements[1].color=(.314,.258,.221,1.);edge.color_ramp.elements[1].position=.77
    wire(edge.outputs[0],bs.inputs[0])
    wire(n('Bump',{'Height':grit.outputs[0],'Distance':.009,'Strength':.83}).outputs[0],bs.inputs['Normal'])
    return m
def stony_stream():
    m=regolith()
    seeds=[stone('Shale',m,i,5 if i<3 else 4) for i in range(10)]
    for i in range(1180):
        p=V((rng.uniform(-641,375),rng.uniform(-672,-246),rng.gauss(91.,77.)+i*.015))
        r=rng.uniform(3.24,13.46) if i<25 else .154+2.275*rng.random()**3
        if abs(p.x+170)<85 and p.y<-524 and abs(p.z-113)<80:p.z+=140.
        if i<2:p=V((39+122*i,-431+86*i,77+23*i));r=13-i*4
        o=seeds[i] if i<len(seeds) else clone(seeds[i%10],p)
        o.animation_data_clear()
        o.scale=(r,)*3
        velocity=V((-78+rng.gauss(0.,6.),248+rng.gauss(0.,9.),-103+rng.gauss(0.,7.)))
        pos(o,p,1);pos(o,p+velocity,N)
        spin=V((rng.gauss(0,1),rng.gauss(0,1),rng.gauss(0,1)))
        kv(o,'rotation_euler',spin,1);kv(o,'rotation_euler',spin*1.77,N)
def field(label,col,density,glow=0,flow=1,detail=7,warp=.52):
    m=bpy.data.materials.new(label);m.use_nodes=True
    n,wire=graph(m)
    m.node_tree.nodes.remove(m.node_tree.nodes.get('Principled BSDF'))
    v=n('TexCoord').outputs['Generated']
    offset=n('VectorMath',{0:v,1:(-.5,-.5,-.5)},operation='ADD')
    radius=n('VectorMath',{0:offset.outputs[0]},operation='LENGTH').outputs[1]
    frac=n('TexNoise',{'Vector':v,'Scale':detail,'Roughness':.645,'Detail':4.5,'Distortion':warp},noise_dimensions='4D')
    kv(frac.inputs['W'],'default_value',0.,1);kv(frac.inputs['W'],'default_value',flow,N)
    mask=n('Math',{0:radius,1:-1.041,2:frac.outputs[0]},operation='MULTIPLY_ADD')
    d=n('MapRange',{'Value':mask.outputs[0],'From Min':.129,'From Max':.437,'To Min':0.,'To Max':density},interpolation_type='SMOOTHSTEP')
    intensity=n('Math',{0:d.outputs[0],1:glow},operation='MULTIPLY')
    flame=n('ValToRGB',{0:mask.outputs[0]})
    flame.color_ramp.elements[0].position=.17;flame.color_ramp.elements[0].color=(.23,.026,.004,1.)
    flame.color_ramp.elements[1].position=.581;flame.color_ramp.elements[1].color=(1.,.673,.292,1.)
    flame.color_ramp.elements.new(.37).color=(1.,.23,.016,1.)
    a=n('VolumePrincipled',{'Color':(*col,1.),'Density':d.outputs[0],'Anisotropy':.11,'Emission Color':flame.outputs[0],'Emission Strength':intensity.outputs[0]})
    wire(a.outputs[0],m.node_tree.nodes.get('Material Output').inputs['Volume'])
    return m
def bloom(name,center,radius,mat,start,span,drift,parent=None):
    o=sphere(name,center,1.,mat,parent,32)
    # Reserve a finite voxel extent at zero fuel flow to keep the BVH well-conditioned.
    for u in [0.,.19,.39,.68,1.]:
        f=1+(start+span*u)*24
        pos(o,V(center)+V(drift)*u,f)
        kv(o,'scale',V(radius)*max(.003,(1.-(1.-u)**4)*(1.-smooth((u-.33)/.67))**.51),f)
    return o
def bright_spray(center,velocity,at,parent=None,n=261,spread=1.):
    m=material('White hot',(.99,.364,.06),.01,.586,18.)
    o=material('Embers',(1.,.133,.017),.01,.66,4.)
    start=V(center)
    for i in range(n):
        birth=at+rng.expovariate(2.71) if i<n*.73 else at+rng.uniform(.13,5.87)
        dur=rng.uniform(.22,2.03)
        v=V(velocity)+V([rng.gauss(0,18.1) for _ in range(3)])*spread
        p=start+V((rng.gauss(0,5.),rng.gauss(0,1.),rng.gauss(0,4.)))
        w=rng.uniform(.021,.138)*(1.18 if not i%7 else .62)
        q=Parts();q.rod((0,0,0),v.normalized()*w*rng.uniform(1.,15.),w,o if i%3 else m,5)
        c=q.put('Interconnect spark',parent)
        for t,r in [(0,.00001),(.03,1.),(.6,.8),(1,.00001)]:
            pos(c,p+v*t*dur,1+(birth+t*dur)*24)
            kv(c,'scale',(r,)*3,1+(birth+t*dur)*24)
def cellclip(poly,c,n):
    out=[]
    for u,v in zip(poly,poly[1:]+poly[:1]):
        a=(u-c).dot(n);b=(v-c).dot(n)
        if a<=0:out.append(u)
        if (a<=0)!=(b<=0):out.append(u.lerp(v,a/(a-b)))
    return out
def splitpanel(parent,point,paint,secs):
    cells=[V((rng.uniform(-17.7,17.7),rng.uniform(-10.6,10.6))) for i in range(134)]
    for i,p in enumerate(cells):
        poly=[V((-17.6,-10.6)),V((17.6,-10.6)),V((17.6,10.6)),V((-17.6,10.6))]
        for q in cells:
            if p==q:continue
            poly=cellclip(poly,(p+q)*.5,q-p)
        if len(poly)<3:continue
        k=len(poly)
        pts=[V((a.x-p.x,y,a.y-p.y)) for y in [-.32,.32] for a in poly]
        side=[(j,j+k,(j+1)%k+k,(j+1)%k) for j in range(k)]
        fs=[tuple(range(k)),tuple(reversed(range(k,2*k)))]+side
        c=mesh('Spall %03d'%i,pts,fs,[paint[0] if p.y<6.51 else paint[2],paint[8]],[0,0]+[1]*k,parent)
        # Shattered ceramic has sharp cut edges.
        t=secs+.86*p.length/23.+rng.uniform(0.,.19)-.04;f=1+24*t
        origin=V(point)+V((p.x,0,p.y))
        dt=sec-t
        v=V((p.x*.71+rng.gauss(0,5.7)-8.01,-rng.uniform(4.7,35.2),p.y*.65+rng.gauss(0,5.6)))
        if i%7==1:v*=.25
        pos(c,origin,f);pos(c,origin+v*dt,N)
        kv(c,'rotation_euler',(0,0,0),f)
        kv(c,'rotation_euler',tuple(rng.gauss(0,1.04)*dt for j in range(3)),N)
def spill_sails(parent,F,at):
    for i in range(3):
        for j in range(i+1,8):
            x=-149.2+i*18.5;y=-42.6-j*13.2;z=22.7+j*3.10
            b=Parts()
            b.box((0,0,0),(16.7,13.25,1.08),F[11])
            for k in (-1,1):b.box((k*8.27,0,0),(.74,14,1.73),F[1])
            for h in range(-2,3):b.box((0,h*2.42,0),(15.9,.12,1.53),F[8])
            c=b.put('Radiator fracture',parent,.046,2)
            t=at+(7-j)*.108+(2-i)*.241
            a=V((x,y,z));v=V((rng.uniform(-19,-3.),rng.uniform(-21,-8.),rng.uniform(2.8,11.5)))
            pos(c,a,1+24*t);pos(c,a+v*(sec-t),N)
            kv(c,'rotation_euler',(-.232,0,0),1+24*t);kv(c,'rotation_euler',(rng.uniform(-2,2),rng.uniform(-1.8,1.8),rng.uniform(-3,3)),N)
