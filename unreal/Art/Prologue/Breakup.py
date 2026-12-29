"""Port-side breakup, in the common frame of the drive. Metres and seconds.

The first impacts peel the ceramic on the rigid spine. The last contact opens
the armoured pump casing. A prompt ejecta cone, detached structure, ionised
material and escaping coolant each have different angular scales and clocks.
No force of gravity is applied to the drift in the absence of thrust.
"""
load('Quench')
hole7=V((-111.,-40.83,3.83))
lag7=3.43
flow7=V((-91.,58.,-9.45))
def keys7(slot,when,levels,prop='default_value'):
    for t,v in levels:kv(slot,prop,v,event7(when+t))
def radiance7(name,c,when,levels):
    m=material(name,c,.23,.367,.00001)
    keys7(emiss(m),when,levels)
    return m
def driveBay7(parent,F,phase):
    # The same frame is visible in the wide, impact, transfer and atmospheric
    # shots. Geometry inside the casing stays in place when the cover departs.
    broken=phase in ('coast','bowshock','strikeice')
    detonating=phase=='corehit'
    k=Parts()
    p=hole7
    hot=material('Feed channels',(.124,.671,.982),.23,.162,0 if broken else 2.67)
    fire=material('Exposed lining',(1.,.128,.017),.27,.237,.081 if broken else .034)
    if detonating:
        keys7(emiss(hot),lag7,[(-.17,2.67),(.01,17.),(.23,.23),(.41,4.6),(.58,.07),(.9,7.24),(1.04,0),(1.72,.3),(2.14,.0)])
        keys7(emiss(fire),lag7,[(-.01,.034),(.07,16.),(.37,7.8),(.84,2.8),(1.01,1.4),(1.21,5.1),(1.68,1.1),(2.67,2.1),(4.49,.947),(6.56,.368)])
    if phase=='coast':keys7(emiss(fire),0,[(0,.368),(4.31,.137),(10,.087)])
    black=alloy('Sintered carbon',(.005,.007,.009),.19,.83,5.6,.006)
    copper=alloy('Injector copper',(.379,.117,.033),.726,.26,5.1,.004)
    rot=V((0,-1,0))
    k.box(p+V((0,2.29,0)),(36.9,1.3,21.9),black)
    k.lathe(p,rot,[(-1.74,9.6),(-.93,9.37)],F[6],96)
    # Multiwall tankage and two interleaved banks of copper feed lines.
    for i in range(48):
        a=i*tau/48
        def polar(r,y):return p+V((r*cos(a),y,r*sin(a)))
        if 17<=i<=22 or i in (7,14,27,31,39):continue
        k.rod(polar(8.91,.69),polar(9.5,-.187),.162,F[8],8)
        k.box(polar(8.731,-.341),(1.072,.85,.787),copper if i%6 else F[2],(0,-a,0))
        k.box(polar(8.517,-.792),(.675,.11,.22),hot if i%3 else F[6],(0,-a,0))
        if i%2==0:k.rod(polar(6.474,-.091),polar(8.181,-.133),.113,fire if i%8==0 else copper,10)
    # The left/upstream quarter and the centre of the channels have gone.
    # Broken ends curl towards the camera. Varying fracture radii keep the
    # remaining inner works from reading as a second intact hatch.
    torn=random.Random(21767)
    for j in range(11):
        r=7.64-.509*j
        low=torn.uniform(1.46,2.31)-j*.071
        high=torn.uniform(3.156,4.14)+j*.129
        u=torn.uniform(-1.54,1.53)
        last=None
        for a in np.linspace(high,tau+low,64):
            dist=min(a-high,tau+low-a)
            bend=exp(-dist*(3.33+.03*j))
            v=p+V((r*cos(a)-u*bend,.918-j*.079-(2.4+u)*bend,r*sin(a)+(.37+.17*j)*bend))
            if last is not None:
                k.rod(last,v,.147 if j%3 else .211,[F[8],F[6],copper,fire,F[0],hot][j%6] if dist>.154 else fire,6)
            last=v
    k.lathe(p,rot,[(-.688,2.294),(.097,2.009)],black)
    for j in range(132):
        a=torn.gauss(2.83,.648)
        dist=torn.uniform(1.4,8.3)
        v=p+V((dist*cos(a),-.871-torn.random()*1.33,dist*sin(a)))
        k.box(v,(torn.uniform(.318,2.617),torn.uniform(.2,.53),.32),torn.choice([F[6],F[8],F[2],black,black]),(a,torn.uniform(-.914,.811),torn.uniform(-.81,.71)))
        if j%4==1:
            k.cable([v,v+V((-.64,-.18,.073)),v+V((-1.37,-1.262,1.12))],.062,fire if j%7 else F[8],5)
    for side in (-1,1):
        for j in range(7):
            u=(j-3)*1.41
            line=[(side*18.04,-.313,u*2),(side*15.74,-.748,u*2),(side*14.32,-.71,u),(side*10.31,-.71,u),(side*8.71,-.147,.78*u)]
            k.cable([p+V(v) for v in line],.322 if j%3 else .471,F[8] if j%2 else copper,12)
            for x in (11.1,11.48,13.91):k.ring(p+V((side*x,-.724,u)),X,.435,.121,.14,F[6],12)
        k.box(p+V((side*18.33,-.438,0)),(1.16,3.836,22.1),F[0])
        k.box(p+V((side*17.72,-2.284,0)),(.549,.154,21.74),F[3])
        for j in range(25):
            k.lathe(p+V((side*18.21,-2.42,-10.39+j*.856)),rot,[(-.501,.256),(.12,.208)],F[8],8)
        for j in range(5):
            k.rod(p+V((-18.25,-.313+.297*j,side*(10.9+.266*j))),p+V((18.25,-.313+.297*j,side*(10.9+.266*j))),.182,F[8] if j%2 else F[6])
        k.box(p+V((.01,-1.12,10.13*side)),(36.31,2.747,.529),F[3])
    # Keep the cables behind the first wall until it departs.
    k.pts=[(v[0],max(v[1],p.y-1.263) if abs(v[0]-p.x)<14. else v[1],v[2]) for v in k.pts]
    k.put('Turbopump and split containment',parent,.031,1)
    quench8(parent,F,p,hot,black,copper,broken)
    if phase=='graze':
        cover=Parts()
        cover.box(p+V((0,-1.673,0)),(35.134,1.1,19.7),F[2])
        cover.put('Armour',parent)
    if detonating or broken:
        cells7(parent,p,F,copper,fire,black,broken)
    if not broken:
        # Split the rotating lock into radial petals before impact.
        rr=random.Random(31077)
        for j in range(18):
            a=(j+.5)*tau/18
            q=Parts()
            def pol(r,y,v=0):return V((r*cos(a+v),y,r*sin(a+v)))
            center=pol(6.,-2.67)
            def shell(v,y):
                return [pol(r,y,t)-center for t,r in [(-v,4.39),(-v,7.96),(v,7.96),(v,4.39)]]
            q.geo(shell(.16,-2.18)+shell(.16,-3.16),[(0,1,2,3),(7,6,5,4)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],F[8] if j%3 else F[3])
            for x in [-.086,.086]:
                q.lathe(pol(7.26,-3.15,x)-center,rot,[(-.28,.207),(.158,.181)],F[6],8)
            q.box(pol(5.821,-3.22)-center,(1.68,.16,.372),hot if j%3 else F[3],(0,-a,0))
            bridge8(q,pol,center,j,a,F,hot,copper)
            ob7=q.put('Lock quadrant',parent,.032,1)
            ob7.location=center+p
            if detonating:
                v=V((-11.+rr.uniform(-5,4),-rr.uniform(12,43),rr.uniform(-5,5)))+pol(rr.uniform(11,22),0.)
                drift7(ob7,center+p,v,lag7+.04+rr.uniform(.002,.129),rr,1.27)
        # The central lid and its inset inspection ring are torn away together.
        q=Parts()
        q.lathe((0,0,0),rot,[(-.186,4.12),(.42,4.12),(.617,3.9)],F[6],64)
        for j in range(6):q.ring((0,-.619,0),rot,3.91-j*.514,.214,.12,[F[8],copper,F[6]][j%3],64)
        cap=q.put('Core retainer',parent,.014)
        cap.location=p+V((0,-2.49,0))
        if detonating:
            # The leading surface first dents inboard, then fragments.
            at=lag7
            for t,z,g in [(0,0,1),(.039,2.1,1),(.071,3.7,.006)]:
                pos(cap,p+V((-z*.23,-2.49+z,0)),event7(at+t))
                kv(cap,'scale',(g,)*3,event7(at+t))

def drift7(o,origin,v,start,rr,spin=1.):
    w=V([rr.uniform(-spin,spin) for _ in range(3)])
    r=o.rotation_euler.copy()
    for t in (0,sec-start+.17):
        pos(o,origin+t*v,event7(start+t))
        kv(o,'rotation_euler',V(r)+w*t,event7(start+t))

def cells7(parent,p,F,copper,fire,black,rest):
    rr=random.Random(3007)
    # A dense fracture nucleus with coarser exterior fragments.
    sites=[V((rr.uniform(-17.5,17.5),rr.uniform(-9.9,9.9))) for j in range(107)]
    sites+=[V((rr.gauss(0.,3.82),rr.gauss(0.,2.978))) for j in range(51)]
    for j,u in enumerate(sites):
        tile=[V((-17.51,-9.99)),V((17.51,-9.99)),V((17.51,9.99)),V((-17.51,9.99))]
        for w in sites:
            if w!=u:tile=cellclip(tile,(u+w)*.5,w-u)
            if not tile:break
        if len(tile)<3:continue
        n=len(tile);center=V((u.x,-1.789,u.y))
        fixed=(abs(u.x)>14.73 or abs(u.y)>8.147) and rr.random()>.327
        if not rest or fixed:
            pts=[(v.x-u.x,d,v.y-u.y) for d in [-.429,.428] for v in tile]
            sides=[(i,i+n,(i+1)%n+n,(i+1)%n) for i in range(n)]
            faces=[tuple(range(n)),tuple(reversed(range(n,2*n)))]+sides
            chip=mesh('Whipple bumper',pts,faces,[F[2],F[6],fire if j%4==0 else copper if j%3==0 else F[8]],[0,1]+[2]*n,parent)
            chip.location=center+p
        jitter=rr.uniform(.006,.078)
        start=lag7+.0076*u.length+jitter
        if fixed:
            pivot=V((rr.uniform(-.33,.37),rr.uniform(-.16,.16),rr.uniform(-.476,.476)))
            shift=V((0.,rr.uniform(-2.04,-.254),0))
            if rest:
                chip.rotation_euler=pivot;chip.location=center+p+shift
            else:
                for t,b in [(0,0),(.19,1.13),(.32,.948),(.53,1.)]:
                    kv(chip,'rotation_euler',b*pivot,event7(start+t))
                    pos(chip,center+p+b*shift,event7(start+t))
        else:
            radial=V((u.x,0,u.y)).normalized()
            speed=rr.uniform(7.1,28.3)+11*exp(-.12*u.length)
            v=radial*speed+V((-14.5+rr.gauss(0,3.61),-rr.uniform(8,34),rr.gauss(0,3.25)))
            if j%9==0:v*=.296
            if rest:
                for _ in range(3):rr.random()
            else:drift7(chip,center+p,v,start,rr,1.117 if j%9==0 else 3.22)

def scars7(parent,F,pos7,when,reach,rr,fixed=False,trees=None):
    # An irregular carbonised footprint and a thin spalled rim, anchored to
    # the actual panel. Keep this damage throughout the following cuts.
    black=material('Ablated nickel',(.009,.006,.004),.19,.95)
    bronze=material('Hot lip',(.209,.051,.017),.719,.567,.009)
    if not fixed:
        keys7(emiss(bronze),when,[(-.02,.001),(.026,41.),(.17,17.61),(.421,6.71),(1.21,1.527),(4.78,.045)])
    ring=[];inner=[];size=31
    for i in range(size):
        a=tau*i/size;u=reach*rr.uniform(.56,.952)
        v=V((u*1.42*cos(a),-rr.uniform(.03,.143),u*.632*sin(a)))
        ring.append(v);inner.append(v*rr.uniform(.663,.916)+V((0,-rr.uniform(.15,.43),0)))
    q=Parts()
    # A shallow, slag-lined crater. Surrounding shards conform to the
    # curved cheek in the original pose before the ship and camera roll.
    pit=[V((a.x*.783,a.y*.61,a.z*.754)) for a in inner]
    for i in range(size):
        j=(i+1)%size
        q.geo([inner[i],inner[j],pit[j],pit[i]],[(0,1,2,3)],F[0] if i%4 else F[6])
        q.geo([pit[i],pit[j],V((0,-.017,0))],[(0,1,2)],black if i%3 else F[6])
    for i in range(size):
        j=(i+1)%size
        q.geo([ring[i],ring[j],inner[j],inner[i]],[(0,1,2,3)],bronze if rr.random()>.39 else F[6])
    for j in range(29):
        u=rr.choice(ring)
        v=u*rr.uniform(.6,1.09)+V((-rr.random()*.69,-rr.uniform(.06,.71),rr.uniform(-.24,.24)))
        q.rod(u,v,rr.uniform(.027,.17),rr.choice([F[6],F[2],F[8],black]),5)
        if j%3==0:
            q.box(v,(rr.uniform(.1,.46),rr.uniform(.17,.43),.12),rr.choice([F[0],F[8],bronze]),tuple(rr.gauss(0,1) for _ in range(3)))
    for j in range(16):
        u=rr.choice(ring)
        q.rod(u,u+V((-reach*rr.uniform(.3,1.87),-.126,rr.gauss(0,.296))),rr.uniform(.028,.167),F[6],4)
    if trees:
        for i,v in enumerate(q.pts):
            point=V(v)
            start=V((pos7.x+point.x,-54.,pos7.z+point.z))
            hits=[t.ray_cast(start,V((0.,1.,0.)),15.)[0] for t in trees]
            depth=min((h.y for h in hits if h is not None),default=pos7.y)
            point.y+=max(-1.22,min(1.54,depth-pos7.y))-.032
            q.pts[i]=point
    patch=q.put('Impact gouge',parent)
    patch.location=pos7
    if not fixed:
        for t,b in [(0,.0001),(.054,1.)]:kv(patch,'scale',(b,)*3,event7(when+t))

# Use a projected line against the source topology once, not painted coordinates
# on the plate. Every shot can reproduce the exact contact on the spine.
etch7=[(t,WATER_BAYS[k]+dx,z,scale) for t,k,dx,z,scale in (
       (1.86,4,-.10,3.43,.86),(3.98,3,0.,-3.95,.61),
       (5.935,2,0.,4.17,1.28),(6.37,1,.1,-4.2,.714),(7.58,1,-.1,5.31,.968),
       (9.91,0,-.1,2.1,1.57),(10.348,0,.8,-5.01,.518))]
def port7(parent,F,live=False,source=None):
    from mathutils.bvhtree import BVHTree
    # Outer facing triangles in the bays, service rails included.
    objs=[obj for obj in parent.children if obj.type=='MESH' and obj.name.startswith(('Asteria','Rescue numbers'))]
    if source is not None:objs=[source if q.name.startswith('Asteria') else q for q in objs]
    trees=[BVHTree.FromPolygons([v.co for v in obj.data.vertices],[p.vertices[:] for p in obj.data.polygons]) for obj in objs]
    for n,(when,x,z,r) in enumerate(etch7):
        rr=random.Random(8814+n)
        # The gallery and its seven surface marks survive the slide.
        a=V((x,-47.44,z));b=flow7.normalized()
        rays=[tree.ray_cast(a-96*b,b,203) for tree in trees]
        dist,pt=min((item[3],item[0]) for item in rays if item[0] is not None)
        assert -48.48<pt[1]<-39.95 and abs(pt[0]-x)<4.2,(x,z,pt)
        print('CONTACT',n,when,tuple(round(v,2) for v in pt),flush=True)
        p=pt-.117*b
        scars7(parent,F,p,when,2.17*r,rr,not live,trees)
        if not live:continue
        pebble=stone('Inbound / %02d'%n,carbon7,n+317,4)
        at7(pebble,p-b*r*1.26,flow7,when,r*1.44,rr,True,1.42)
        lamp=light('Short arc',p+V((0,-2.8,.41)),p,(1.,.517,.213),0,2.4,'POINT',parent=parent)
        keys7(lamp.data,when,[(-.023,.001),(.019,133178*r),(.069,71642*r),(.19,3340*r),(.42,942*r),(.92,.0)],'energy')
        flash7(parent,p,when,r*2.58)
        plume7(parent,p,when,1.31*r,rr,43 if n%2 else 74,1.31)
        chips7(parent,p,when,r,rr,F,12 if n%2 else 23)
        # A number of independent ballistic paths just miss the same bulkhead.
        for j in range(4):
            d=V((rr.uniform(-13.,16.),-10.,rr.uniform(43.,68.)))
            glint=stone('Miss',carbon7,65+j+n*4,3)
            at7(glint,p+d,flow7+V((rr.uniform(-1,1),rr.uniform(-1,1),0)),when+.051*j,rr.uniform(.09,.65),rr)
def flash7(parent,p,start,r):
    # A short, intensely lit impact front, over in a few frames.
    white=radiance7('Metal vapour',(1.,.739,.386),start,[(-.01,0),(.012,43.4),(.071,11.6),(.14,1.3),(.192,.0)])
    q=Parts()
    q.lathe((0,0,0),Y,[(-.61,.032),(-.47,.32),(-.31,.76),(-.116,1),(.051,.61)],white,26)
    source=q.put('Contact light',parent)
    source.visible_shadow=False
    source.location=p
    for t,k in [(0,.0001),(.028,1.),(.097,.53),(.186,.0001)]:
        kv(source,'scale',(r*k,)*3,event7(start+t))
def plume7(parent,p,start,scale,rr,count,life=1.,cold=False,axis7=None,delay=.18):
    # Hollow fan, with independent tumbling chips. Rod lengths are proportional
    # to exposure. No long keyframed flame survives in vacuum.
    guide=V(axis7 or (-.769,-.657,.137)).normalized()
    u=guide.orthogonal().normalized();v=guide.cross(u)
    bright=[(1.,.25,.032),(1.,.642,.221),(1.,.852,.632)] if not cold else [(.106,.439,.989),(.22,.789,1.),(.576,.874,.946)]
    shell=[material('Cooling droplets',x,.22,.29,b) for x,b in zip(bright,(4.7,11.1,23.2))]
    for j in range(count):
        a=rr.uniform(0,tau)
        spread=rr.uniform(.09,.52) if cold else rr.uniform(.26,1.27) if j%4==0 else rr.gauss(.663,.117)
        direction=guide*cos(spread)+(u*cos(a)+v*sin(a))*sin(spread)
        if direction.y>-.026:direction.y=-.026-rr.uniform(0,.04)
        speed=rr.uniform(42.,151.)
        vel=direction*speed
        t0=start+rr.random()**2*delay
        time=rr.uniform(.16,.79)*life
        radius=scale*rr.uniform(.031,.122)
        end=direction*speed*rr.uniform(.0029,.011)
        q=Parts()
        q.rod((0.,0.,0.),end,radius,shell[rr.randrange(3)],4)
        if j%3==1:q.rod(-end*.87,end*.032,radius*.432,shell[0],4)
        o=q.put('Spalled alloy' if not cold else 'Coolant crystal',parent)
        o.visible_shadow=False;o.visible_glossy=False;o.visible_diffuse=False
        origin=p+V((rr.gauss(0,scale*.483),-.538,rr.gauss(0,scale*.353)))
        pos(o,origin,event7(t0));pos(o,origin+vel*time,event7(t0+time))
        for a,f in [(0,.0001),(.037,1.),(.49,.641),(.93,.137),(1,.0001)]:
            kv(o,'scale',(f,)*3,event7(t0+a*time))
def chips7(parent,p,start,r,rr,F,count):
    # Irregular, double-sided and genuinely three-dimensional splinters.
    for j in range(count):
        size=r*rr.uniform(.093,.511)
        outline=[]
        m=rr.randint(3,6)
        for a in range(m):
            t=a*tau/m
            outline.append((cos(t)*rr.uniform(.48,1.31),sin(t)*rr.uniform(.331,.96)))
        pts=[(u*size,w*size,v*size) for w in (-.096,.096) for u,v in outline]
        faces=[tuple(range(m)),tuple(reversed(range(m,2*m)))]+[(k,k+m,(k+1)%m+m,(k+1)%m) for k in range(m)]
        o=mesh('Fragment',pts,faces,[F[rr.choice((2,1,8,6,3))],F[1]],[0,0]+[1]*m,parent)
        t0=start+rr.uniform(.023,.213)
        k=V((rr.uniform(-61,-9),-rr.uniform(8,55),rr.gauss(2.34,22.16)))
        v=k*(.73+.092*r)/(1.+size*.31)
        origin=p+V((rr.gauss(0,r),-.4,rr.gauss(0,r*.53)))
        for t,w in [(0,.0001),(.021,1.)]:kv(o,'scale',(w,)*3,event7(t0+t))
        drift7(o,origin,v,t0,rr,rr.uniform(3.1,8.11))

def venting7(parent,p,start,source,velocity,radius,length,life,rr):
    """Short lived irregular plumes that expand after clearing a line break."""
    for i in range(6):
        lag=start+i*.114
        v=velocity*rr.uniform(.741,1.26)+V((rr.gauss(0,6.),0,rr.gauss(0,7.1)))
        gas=bloom('Vapour fan',p,(radius,radius,length),source,lag,life,
            v,parent)
        gas.rotation_euler=v.to_track_quat('Z','Y').to_euler()
        gas.visible_shadow=False;gas.visible_glossy=False
def afterburn7(parent,F,phase):
    touched=phase=='corehit'
    if touched:
        timer=lag7
        falloff=1.
    elif phase=='coast':
        timer=-6.57;falloff=.511
    else:
        return
    p=hole7
    rr=random.Random(71)
    # A cooling fracture in a pressurised line. These jets are not a
    # continuing source of combustion once propellant is isolated.
    anode=field('Escaping propellant',(.862,.67,.423),.139,6.96,29.,4.26,1.16)
    for i in range(9):
        t0=timer+.31+i*.741
        if t0+2.743<0:continue
        v=V((-rr.uniform(27.,97.),-rr.uniform(19.,44.),rr.gauss(3,6.)))
        o=bloom('Throat leak',p+V((-5.7,-2.4,3.84)),(6.1*falloff,7.34*falloff,23.24),anode,t0,1.944,v,parent)
        o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
        o.visible_shadow=False
    l=light('Ruptured line',p+V((-5,-7.11,1.9)),None,(1.,.191,.048),0.,5.7,'POINT',parent=parent)
    keys7(l.data,timer,[(0,0),(.26,34831),(.56,61729),(.631,24173),(.94,100186),(1.21,26126),
         (1.68,76210),(2.03,37268),(2.68,47246),(3.23,81021),(3.42,21934),(4.8,11824),(6.54,4786),(8.9,2687),(12.46,728),(16.54,294)],'energy')

def breach7(parent,F):
    p=hole7
    rr=random.Random(48251)
    hit=lag7
    # Incidence reaches the pressure lid, not the geometric centre of the ship.
    p0=p+V((.87,-3.22,.26))
    bullet=stone('Ferric inclusion',carbon7,9961,6)
    # Irregular facets, two eroded faces and small iron seams. Keep a hard
    # silhouette at phone resolution, not a smooth uniformly scaled sphere.
    bm7=bullet.data
    for vertex in bm7.vertices:
        u=vertex.co
        if u.x+.37*u.y>.783:u.x=.783-.37*u.y+(u.x+.37*u.y-.783)*.087
        if u.z-.58*u.y>.933:u.z=.933+.58*u.y+(u.z-.58*u.y-.933)*.129
        u.y*=.842;u.x*=1.163
    bm7.update()
    mat=bullet.data.materials[0]
    ramp=next(t for t in mat.node_tree.nodes if t.bl_idname=='ShaderNodeValToRGB').color_ramp
    ramp.elements[0].color=(.008,.005,.003,1.);ramp.elements[1].color=(.173,.122,.078,1.)
    ramp.elements.new(.467).color=(.029,.033,.041,1.)
    at7(bullet,p0-flow7.normalized()*4.11,flow7,hit,4.69,rr,True,.49)
    flash7(parent,p0,hit,8.746)
    # Breakout stages. Short flash, ragged curtains of melt, structure,
    # white propellant mist, then two small blue pressure releases.
    flash=light('Shock front',p0+V((3.11,-7.,1.37)),None,(1.,.747,.462),0.,6.4,'POINT',parent=parent)
    keys7(flash.data,hit,[(-.02,0),(.026,3531111),(.064,1222917),(.136,348630),(.312,71093),(.593,19848),(.741,.0)],'energy')
    arc=light('Flashover',p0+V((4.131,-5,2.39)),None,(.137,.58,1.),0.,3.6,'POINT',parent=parent)
    keys7(arc.data,hit,[(.11,0),(.15,119352),(.21,7581),(.44,4673),(.68,198437),(.76,491),(.98,246113),(1.164,3718),(1.26,47131),(1.32,.0),(2.47,.0),(2.52,71724),(2.56,0)],'energy')
    plume7(parent,p0,hit,1.343,rr,257,1.39)
    chips7(parent,p0,hit,2.18,rr,F,128)
    chips7(parent,p0,hit,.871,random.Random(547),F,121)
    # A small amount of ionised dust leaves much faster than the housing.
    cloud=field('Metal condensate',(.657,.601,.45),.089,7.827,19.2,5.77,.923)
    venting7(parent,p0,hit+.017,cloud,V((-31.,-41.1,5.3)),11.3,23.4,1.147,rr)
    mist=field('Coolant',(.487,.606,.714),.043,.17,11.3,6.2,.917)
    venting7(parent,p0,hit+.13,mist,V((-57.17,-34.6,-18.43)),13.6,32.8,2.616,rr)
    for dt,point,vel,spray,cold in [(.17,(3.4,-.641,3.1),(-1.,-.86,.37),91,True),(.73,(-11.,1.,.6),(-1.14,-.45,-.92),58,False),(.96,(4,-1,2.91),(.31,-1.,.71),94,True),
                  (1.886,(-7.31,-1.01,3.61),(-1.23,-.77,.22),75,False),(2.452,(3.78,-1.,3.46),(.3,-1.03,.771),43,True),
                  (3.57,(-4.77,-1.41,-1.824),(-1.04,-.73,-.111),55,False),(4.89,(-5.,.5,3.7),(-1.33,-.942,.27),38,False)]:
        plume7(parent,p0+V(point),hit+dt,.81,rr,spray,1.042,cold,vel,.42)
    for b in bpy.data.materials:
        if b.name.startswith('Magnetic'):
            keys7(emiss(b),hit,[(-.02,4.1),(.23,3.72),(.53,.38),(.67,4.91),(.89,.316),(1.05,1.64),(1.27,.008)])

def exodus7(parent,F,elapsed):
    # Hinge failure spreads outward. Every liberated section carries uniform
    # translational and angular momentum into the following camera.
    rr=random.Random(152)
    for i in range(3):
        for j in range(i+1,8):
            wing=leaf_model(parent,F,j)
            drop=lag7+.51+.134*j+.064*(2-i)
            v=V((rr.uniform(-19.,-9.),rr.uniform(-18.,-8.),rr.uniform(2.61,9.83)))
            w=V((rr.uniform(-.39,.46),rr.uniform(-.418,.542),rr.uniform(-.36,.48)))
            for t in (drop,max(21.,elapsed+sec+.2)):
                age=t-drop
                pos(wing,leaf_origin(i,j)+v*age,event7(t-elapsed))
                kv(wing,'rotation_euler',V((-LEAF_PITCH[i],.0,.0))+w*age,event7(t-elapsed))
