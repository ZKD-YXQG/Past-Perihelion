"""Fractured shelf. Emit from the support points found by ContactTrace.py.
The dust is a separate 3D flow. These solids have gravity, quadratic drag,
terrain contact, angular momentum, restitution, kinetic friction and rest.
The next camera inherits the resting poses, not a second random scatter.
"""
def lip8():
    # A load-bearing skin of compacted snow, banded dirty ice and exposed
    # basalt. Broken slabs have a wide, irregular polygonal footprint.
    rr=random.Random(84836)
    mat0=material('Clear lip',(.318,.553,.663),.026,.252,coat=.124)
    mat1=material('White face',(.719,.833,.913),.036,.602)
    seam=material('Frozen silt',(.086,.116,.139),.019,.591)
    veil=material('Water line',(.147,.298,.339),.018,.339)
    models=[]
    for k in range(16):
        m=Parts()
        n=rr.randint(5,8)
        salt=rr.uniform(-.231,.31)
        outline=[(tau*(i+rr.uniform(-.312,.312))/n,rr.uniform(.639,1.229)) for i in range(n)]
        pts=[]
        rows=[(-.683,.73),(-.494,.971),(-.089,1.),(.146,.92),(.328,.951),(.537,.83),(.694,.417)]
        for j,(z,scale) in enumerate(rows):
            for a,r in outline:
                pts.append((cos(a)*r*scale+z*salt,sin(a)*r*scale,z+rr.uniform(-.079,.079)))
        for j,paint in enumerate([seam,mat0,veil,mat0,mat1,mat1]):
            for i in range(n):
                a=j*n+i;b=j*n+(i+1)%n
                m.geo([pts[a],pts[b],pts[b+n],pts[a+n]],[(0,1,2),(0,2,3)],paint if rr.random()>.076 else veil)
        m.geo(pts[:n],[tuple(reversed(range(n)))],seam)
        m.geo(pts[-n:],[tuple(range(n))],mat1)
        models.append(m.put('Shelf section • layers'))
    return models

def ricochet8():
    import numpy as np
    frozen=shot=='hush'
    contact=np.asarray(survey['surface'])
    def front(t,start):
        return np.stack([np.interp(t,contact[:,0],contact[:,c]) for c in range(start,start+3)],axis=-1)
    rr=np.random.default_rng(200691)
    large,fragments=143,817
    n=large+fragments
    # First splinters tear away under the chin. The highest angular velocity
    # belongs to the lightest pieces, not the several-tonne glazed blocks.
    t0=GROUND_CUT+rr.random(n)**1.69*4.491
    t0[:large]=GROUND_CUT+.017+rr.random(large)**1.23*3.119
    r=.176+rr.random(n)**2.433*1.31
    r[:large]=.991+rr.random(large)**1.636*3.314
    # A minority of slabs are thrown past the nose, the rest off the two
    # chines, and a late burst off the progressively sinking ventral keel.
    p=front(t0,1)
    flags=rr.random(n)
    p[flags<.165]=front(t0[flags<.165],4)
    p[flags>.734,0]-=np.minimum(275.,(t0[flags>.734]-GROUND_CUT)*74.)*rr.random((flags>.734).sum())
    p[:,:2]+=rr.normal(0.,1.,(n,2))*np.array([5.6,2.62])
    p[:,2]=ground(p[:,0],p[:,1])-.17*r
    speed=(1.-.682*(t0-GROUND_CUT)/STOP_TIME)**1.28/(1.+r*.187)
    heading=rr.uniform(-2.11,-.197,n)
    heading[flags<.13]*=-1.
    magnitude=rr.uniform(12.4,75.,n)*speed
    v=np.stack([np.cos(heading)*magnitude,np.sin(heading)*magnitude,rr.uniform(6.51,47.,n)*speed],axis=1)
    v[:large,2]*=.782
    v[flags>.734,0]-=12.*speed[flags>.734]
    drag=.0054/np.sqrt(r)
    angle=rr.uniform(-.34,.34,(n,3));angle[:,2]*=9.
    spin=rr.uniform(-7.,7.,(n,3))/(r[:,None]+.75)
    shape=r[:,None]*np.array((1.27,.84,.56))
    shape[:large]*=(1.243,1.17,1.)
    elapsed=np.zeros(n);landed=np.zeros(n,dtype=int);halt=np.zeros(n,dtype=bool)
    height=.336*r
    # Integrate the full flight once, then write linear keys on the solver
    # timebase. An impact sample is kept even if it falls between frame times.
    sample=[]
    for k in range(254):
        dt=1./30 if k<24 else 1./18
        if not frozen:sample.append((elapsed.copy(),p.copy(),angle.copy(),halt.copy()))
        live=~halt
        if not live.any():break
        vrel=v-np.array((-12.7,3.08,-2.))
        acc=-drag[:,None]*np.linalg.norm(vrel,axis=1)[:,None]*vrel
        acc[:,2]-=9.706
        v[live]+=dt*acc[live]
        p[live]+=dt*v[live]
        angle[live]+=dt*spin[live]
        floor=ground(p[:,0],p[:,1])+height
        collide=live&(p[:,2]<=floor)&(v[:,2]<=0.)
        p[collide,2]=floor[collide]
        v[collide,2]*=-.23
        v[collide,:2]*=.531
        spin[collide]*=.577
        landed[collide]+=1
        stop=collide&((landed>=3)|(np.linalg.norm(v,axis=1)<2.467))
        # Flatten against the shelf at the nearest half-turn. No backwards
        # rotation across 360 degrees, even after a multi-turn flight.
        angle[stop,:2]=np.rint(angle[stop,:2]/pi)*pi
        halt[stop]=True
        elapsed[live]+=dt
    assert halt.all(),int(halt.sum())
    print('ICE REST',int(n),round(float(t0.min()),4),round(float((t0+elapsed).max()),3),flush=True)
    templates=lip8()
    for j in range(n):
        series=templates if j<large else shards
        m=j if j<large else j-large
        o=series[m] if m<len(series) else clone(series[m%len(series)],(0,0,0))
        o.animation_data_clear()
        o.name='Basal slab' if j<large else 'Lateral ejecta'
        if frozen:
            o.location=p[j];o.rotation_euler=angle[j];o.scale=shape[j]
            continue
        birth=event7(t0[j])
        kv(o,'scale',(.00001,)*3,birth-.3)
        kv(o,'scale',V(shape[j]),birth+1.861)
        for k,(ages,xyz,angles,rested) in enumerate(sample):
            t=t0[j]+ages[j];f=event7(t)
            if k<8 or not k%2 or rested[j] or f>N:
                pos(o,xyz[j],f)
                kv(o,'rotation_euler',angles[j],f)
            if rested[j] or f>N:break
    if frozen:return
    # Flecks resolve in front of the much slower advecting volume.
    spark8=material('Compressed seam',(1.,.356,.041),.151,.53,8.46)
    wax=material('Wind-blown grains',(.847,.926,.974),.04,.49,.241)
    teal=material('Fine ice',(.263,.455,.563),.047,.316,.066)
    for k in range(139):
        tm=GROUND_CUT+.016+rr.random()**1.54*4.376
        x,y,z=front(tm,1)
        if k%4==0:x-=rr.uniform(0.,min(197.,(tm-GROUND_CUT)*79.))
        z=float(ground(x,y))+.47
        origin=V((x,y,z))
        speed0=(1.-(tm-GROUND_CUT)*.151)
        v0=V((rr.uniform(-33.,58.),-rr.uniform(21.,74.),rr.uniform(9.,51.)))*speed0
        life=rr.uniform(.56,2.31) if k%11 else rr.uniform(.24,.87)
        part=Parts()
        for j in range(32):
            vec=V((rr.normal(0.,3.7),rr.normal(0.,2.67),rr.normal(0.,3.77)))
            length0=rr.uniform(.04,.87)
            mat=spark8 if k%11==0 else wax if j%3 else teal
            part.rod(vec,vec+v0.normalized()*length0,rr.uniform(.024,.161),mat,4)
        obj=part.put('Detached particles • snow')
        obj.visible_shadow=False
        for a in (0.,.036,.113,.228,.369,.552,.736,.861,1.):
            age=life*a
            f=event7(tm+age)
            pos(obj,origin+v0*(1.-exp(-age*.61))/.61+V((0.,0.,-4.853*age*age)),f)
            kv(obj,'scale',(max(.0001,sin(pi*a)**.538),)*3,f)
    for j,tm in enumerate((GROUND_CUT+.018,2.688,3.456,4.166)):
        x,y,z=front(tm,1)
        light8=light('Contact heat',(x,y-6.,z+4.),None,(1.,.376,.114),0.,5.4,'POINT')
        for a,q in [(0,0),(.033,164927.),(.136,55291.),(.257,3427.),(.56,.0)]:
            kv(light8.data,'energy',q*(1.-j*.159),event7(tm+a))
ricochet8()
