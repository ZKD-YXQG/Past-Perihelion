"""ASTERIA | geostationary works · installation of pressure barrels, hull and thrusters."""
load('Terra')
sky(.94,78.,-8)
s.view_settings.exposure=.33
s.render.use_motion_blur=False
s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1
s.cycles.glossy_bounces=2;s.cycles.sample_clamp_direct=34
optics(.81,.32,.046)
ship=axis('ASTERIA   /   PP-07')
old,F=ark(ship)
D,H,Night,rust,red,window,ebony,led,steel,redcoat,bay,cell=F
ochre=alloy('Dock • thermal barrier',(.54,.213,.037),.52,.363,8.,.019)
chalk=alloy('Dock • aerogel enamel',(.673,.678,.647),.51,.336,12.,.011)
reveal=material('Anchor lights',(.82,.936,1.),.04,.214,14.)
actinic=material('Welding arc',(.267,.624,1.),0,.19,46.)
spark=material('Metal splash',(1.,.34,.057),.31,.277,23.)
for lamp in (reveal,actinic,spark,led,bay,red):lamp.cycles.emission_sampling='NONE'
# The workpieces are cut in the real flight coordinate system. A split made
# by kit name can detach port roots or pass the inner spine through a cooler.
load('DockPlan')

def pressure_face8(parent,x,direction):
    # Every part is on its own side of the plane, down to the gasket lips.
    p=Parts()
    def loc(depth,y=0,z=0):return (x-direction*depth,y,z)
    aft=x<0.
    profile=[(-13,-32.6),(13,-32.6),(29,-28.1),(38.7,-17.4),(39.3,-10.),
             (39.4,12.1),(36.,21.3),(27.6,29.4),(18.1,35.1),(9.,36.3),
             (-9.,36.3),(-18.1,35.1),(-27.6,29.4),(-36.,21.3),(-39.4,12.1),
             (-39.3,-10.),(-38.7,-17.4),(-29.,-28.1)]
    # Sealed aramid pressure diaphragms, radial pads and concentric gas seals.
    count=len(profile)
    p.geo([loc(depth,y,z) for depth in ((1.4,.74) if direction>0 else (.74,1.4)) for y,z in profile],
          [tuple(reversed(range(count))),tuple(range(count,2*count))]+
          [(i,(i+1)%count,count+(i+1)%count,count+i) for i in range(count)],D)
    for r,g,t,m in [(30.,1.56,.42,steel),(28.2,.82,.24,ochre),(25.83,.93,.35,ebony),
                    (22.1,.57,.42,steel),(15.46,1.12,.36,steel),(13.96,.38,.47,H),
                    (11.68,.53,.49,ochre),(7.36,.44,.28,steel)]:
        p.ring(loc(.439),X,r,g,t+.26,m,72)
    p.rod(loc(.703),loc(.477),11.37,ebony,56)
    for j in range(40):
        a=tau*j/40
        def polar(depth,r):return loc(depth,r*cos(a),r*sin(a))
        p.rod(polar(.66,15.),polar(.66,26.),.25 if j%2 else .643,steel,7)
        p.box(polar(.406,23.42),(.548,3.16,1.323),H if j%4 else ochre,(a,0.,0.))
        p.rod(polar(.594,28.),polar(.082,28.),.361,ebony,9)
        if j%2==0:
            p.box(polar(.272,29.1),(.36,.918,1.84),ebony,(a,0,0))
            p.box(polar(.074,29.1),(.092,.291,.988),bay if j%4 else reveal,(a,0,0))
        if j%5==0:
            p.rod(polar(.32,8.),polar(.32,11.61),.237,steel,9)
            p.box(polar(.257,13.),(.31,1.17,1.55),H,(a,0,0))
    for j in range(12):
        a=j*tau/12
        p.box(loc(.331,3.83*cos(a),3.83*sin(a)),(.632,5.78,1.86),D if j%3 else steel,(a,0,0))
    plate=p.put('Aft pressure diaphragm' if aft else 'Forward pressure diaphragm',parent)
    assert all(direction*(v.co.x-x)<.001 for v in plate.data.vertices)


def dock_vessel8():
    old.hide_render=True
    modules=[axis(label,parent=ship) for label in ('01 • reaction chamber','02 • water and ward','03 • command section')]
    for i,part in enumerate(modules):
        if i!=1:kcurve(part,'location',lambda t:(carriage8(t*(N-1)/fps,i),0.,0.),N-1)
    inactive=material('Dormant anode',(.073,.147,.19),.44,.23,.14)
    for label in ('ArkFlight','SiteTrim','SitePumpFace'):
        verts,slot=datum8(root/'Content/Geometry'/(label+'.meshbin'))
        paint=list(F)
        if label=='SiteTrim':paint[7]=inactive
        for parent,(tri,ids) in zip(modules,modules8(verts,slot)):
            if len(tri):
                mesh('Yard • '+label,tri.reshape(-1,3),np.arange(tri.size//3).reshape(-1,3),paint,ids,parent)
    for lane in range(3):
        for step in range(lane+1,8):
            leaf=leaf_model(modules[0],F)
            leaf.location=leaf_origin(lane,step)
            leaf.rotation_euler=(-LEAF_PITCH[lane],0,0)
    for i,x in enumerate(BULKS8):
        pressure_face8(modules[i],x,1)
        pressure_face8(modules[i+1],x,-1)
    return modules


def jig8():
    # The front service quadrant is off during inspection. The torch follows
    # the third socket itself. No late motion remains on the engine transform.
    old.hide_render=True
    with bpy.data.libraries.load(str(root/'Art/Asteria.blend')) as (src,dst):
        dst.collections=[k for k in src.collections if k in ('common','deck','flight','whole')]
    master=next(q for c in dst.collections for q in c.objects if q.name.startswith('00 longitudinal'))
    inv=master.matrix_basis.inverted()
    pods=[axis(f'Vector {i+1:02}',parent=ship) for i in range(6)]
    for c in dst.collections:
        for part in c.objects:
            if part.type!='MESH':continue
            k=int(part.name[:2])
            if k in (7,20) or k==17 and 'shoulder' in part.name or k==19 and '03' in part.name:continue
            base=pods[int(part.name.split('chamber ')[1][:2])] if k==8 else ship
            data=part.data
            old_slots=[m['slot'] for m in data.materials]
            for i,slot in enumerate(old_slots):data.materials[i]=F[slot]
            data.transform(M.Scale(.01,4) @ inv @ part.matrix_basis)
            ob('JIG • '+part.name,data,base)
            if base==pods[2]:
                lamps={j for p in data.polygons if old_slots[p.material_index]==10 for j in p.vertices}
                for j in lamps:
                    v=data.vertices[j];v.co.y=-39.3+.83*(v.co.y+39.3);v.co.z=9.7+.83*(v.co.z-9.7)
    return pods

# Axially symmetric service rail with two mechanically independent frames.
def truss(a,b,width,n,trim=steel):
    g=Parts();a,b=V(a),V(b);d=b-a
    y=d.orthogonal().normalized()*width*.5;z=d.normalized().cross(y)
    legs=[y+z,-y+z,-y-z,y-z]
    for j,v in enumerate(legs):
        u=legs[(j+1)%4]
        g.rod(a+v,b+v,width*.064,trim,8)
        for i in range(n):
            p=a+d*(i/n);q=p+d/n
            g.rod(p+v,p+u,width*.039,D,6)
            g.rod(p+(u if i%2 else v),q+(v if i%2 else u),width*.028,H,6)
            g.rod(p+v,p+v+d/(6*n),width*.076,ochre if i%4==0 else D,8)
            if i%3==0:g.box(p+v,(width*.207,)*3,ebony)
    return g
def cradle8(parent, station, face, sequence):
    # A captive bogie on each track. The two polished shoes terminate on
    # the machined faces of the pads built by Fairwater, without hovering.
    carriage=axis('Magnetic brake %02d'%sequence,(station,0.,0.),parent)
    lock=material('Latch key %02d'%sequence,(.274,.895,.965),.079,.269,.21)
    lock.cycles.emission_sampling='NONE'
    lock_at=8.93 if sequence<2 else 10.39 if sequence>=4 else 10.68
    if shot=='foundry':
        for i,b in [(-.1,.13),(0.,.146),(.11,8.14),(.18,4.94),(.36,5.89)]:
            kv(emiss(lock),'default_value',b,1+(lock_at+i)*fps)
    else:emiss(lock).default_value=5.89
    g=Parts()
    g.box((0,0,-55.66),(13.58,24.6,4.41),Night)
    g.box((0,0,-53.42),(12.11,23.7,1.46),D)
    for y in [-10.,10.]:
        g.box((0,y,-57.69),(13.72,4.49,1.62),steel)
        g.box((0,y,-54.1),(10.,2.71,3.2),ochre)
        sgn=y/10.
        g.box((0,y+sgn*1.31,-54.),(7.9,.42,1.23),ebony)
        for k in range(6):
            g.box((-3.06+k*1.25,y+sgn*1.58,-54.),(.843,.18,.643),lock)
        for x in (-5.,5.):
            g.rod((x,y,-56.),(x,-y*.3,face-2.2),.863,D,9)
            g.rod((x,y,-56.),(x,y*.63,-48.),1.2,ochre,10)
            for j in range(3):g.ring((x,y,-55.21+j*.53),Z,1.373,.61,.35,steel,11)
        yc=y*.5
        g.rod((0,yc,-53.6),(0,yc,face-1.43),3.11,steel,16)
        g.rod((0,yc,-53.6),(0,yc,-42.1),3.79,D,20)
        for i in range(8):
            g.ring((0,yc,-51.7+i*1.23),Z,3.96,.56,.452,steel if i not in (0,6) else ochre,20)
        g.box((0,yc,face-2.48),(10.02,6.79,2.49),Night)
        g.box((0,yc,face-.65),(8.,3.9,1.3),ochre)
        g.box((0,yc+sgn*3.42,face-2.48),(6.6,.271,.432),lock)
    pad=g.put('Keel restraint • insulated bearing',carriage,.036,1)
    assert max(v.co.z for v in pad.data.vertices) <= face+.001
    return pad


def yard(modules):
    dock=axis('Kepler • induction slipway')
    for i,pair in enumerate(FEET8):
        for j,(station,height) in enumerate(pair):
            cradle8(modules[i],station,height,2*i+j)
    def rail(*args):return truss(*args).put('Spine • web',dock)
    d=Parts()
    # Four continuous bed beams and two conductive rails. No stationary
    # structure in this layer rises above the bottom of a moving bogie.
    for y in [-10.,10.]:
        rail((-363,y,-67.4),(364,y,-67.4),9.74,46,D)
        d.box((0.,y,-60.664),(726.,5.28,3.48),D)
        d.box((0.,y,-58.712),(726.,3.97,.424),steel)
        for sgn in (-1,1):
            d.rod((-363.,y+sgn*3.,-61.),(363.,y+sgn*3.,-61.),.537,ochre,9)
        for i in range(49):
            x=-355.+i*14.8
            d.box((x,y-2.84,-59.88),(5.5,.61,1.431),steel)
            d.box((x,y-3.23,-59.88),(3.3,.2,.39),reveal if not i%5 else bay)
    rail((-365,47.,-77.),(363,47.,-77.),15.,41,H)
    rail((-359,163.,-75.),(357,163.,-75.),13.,46,D)
    for i in range(19):
        x=-355+39.4*i
        rail((x,-13.,-69.9),(x,48.,-77.),6.94,5)
        rail((x,48.,-77.),(x,165.,-75.),10.16,9)
        d.box((x,18.,-72.7),(11.47,10.64,6.12),Night)
        for k in range(6):
            y=13.7+k*1.61
            d.rod((x-4.,y,-74.74),(x-4.,y,-69.1),.603,steel,9)
            d.box((x-4.,y,-70.4),(.381,.841,.931),D if k!=3 else ochre)
        d.box((x,5.,-70.),(1.77,4.14,1.64),D)
        for j in range(6):
            d.rod((x-8.,36.+j,-82.),(x+8.,36.+j,-82.),.321,H if j%2 else steel,8)
    for i,x in enumerate((-334.,-227.,-105.,14.,143.,254.,348.)):
        # Hermetic workshops above the base. The outer limit of any fin is
        # 143 m, and the tallest tip is below 85 m. Rails sit beyond both.
        y=STANCHION8+2.*(i%2)
        high=CROWN8+7.*(i%3)
        rail((x,160.,-76.),(x,y,15.),10.6,7)
        rail((x,y,15.),(x,y,high),9.91,9)
        rail((x,y,high),(x,8.,high),7.1,14)
        rail((x,y,high-13.),(x,121.,high),4.11,8)
        for t in (-1.,1.):
            d.rod((x+t*19.,160.,-76.),(x+t*3.,y,14.),1.24,steel)
            d.rod((x+t*2.3,y,high+23.+i%2*6.),(x+t*2.,62.,high+2.),.394,D)
            d.rod((x+t*2.,y,high),(x+t*2.,y,high+24.+i%2*6.),.638,steel)
            d.rod((x+t*2.,y,high+24.+i%2*6.),(x+t*2.,y,high+26.+i%2*6.),.706,red)
        for h in (4.,high):
            d.box((x,y,h),(13.2,14.6,18.),D)
            for k in range(6):
                d.box((x,y-7.14,h-6.6+2.653*k),(12.48,3.,1.89),H if k!=4 else ochre)
            d.rod((x-7.,y,h),(x+7.,y,h),8.811,steel,24)
            d.ring((x-7.,y,h),X,8.2,2.4,1.832,ochre,28)
        for yd in (18.,67.,119.):
            d.box((x,yd,high),(10.18,13.9,8.36),D)
            d.box((x,yd,high+.58),(10.49,11.8,4.896),ochre)
            d.box((x,yd,high-4.),(8.44,12.7,2.84),ebony)
            for k in range(4):
                d.box((x-2.91+k*1.94,yd,high-5.48),(1.08,9.51,.312),reveal)
            d.box((x,yd-6.98,high),(8.46,.72,6.7),H)
            d.box((x,yd-7.32,high),(6.73,.192,3.41),Night)
            for k in range(4):
                d.box((x-2.51+k*1.676,yd-7.42,high),(1.31,.105,.626),bay)
        for t in (-1,1):
            x1=x+3.46*t
            for k in range(18):
                yy=13.16+k*8.6
                d.rod((x1,yy,high+2.91),(x1,yy+8.6,high+2.91),.325,steel if k%4 else ochre,7)
        light('Top access',(x,18.,high-6.),(x-7.,0.,22.),(.573,.769,1.),10864,12.,height=8.,parent=dock)
        # Short personnel refuge, heat exchanger and service window.
        d.lathe((x,y+9.,39.),Z,[(-11.,6.24),(-9.,9.43),(9.,9.43),(11.,6.24)],chalk,22)
        for k in range(7):
            d.ring((x,y+9.,31.+k*2.4),Z,9.82,.921,.638,D if k!=3 else ochre,28)
        for k in range(14):
            a=tau*k/14
            d.box((x+9.43*cos(a),y+9.+9.43*sin(a),38.),(.66,1.89,.574),reveal if k%4 else bay,(0,0,a))
    d.put('Gantry • machine rooms and service runs',dock)
    # Assert as-built bounds on raw vertices, including cross-braces and
    # cranes. The keel pads above are the only permitted contact surfaces.
    for item in dock.children:
        if item.type!='MESH':continue
        co=np.empty(len(item.data.vertices)*3,dtype='f')
        item.data.vertices.foreach_get('co',co);co=co.reshape(-1,3)
        # Every crossbeam stays on the safe side of a single boundary.
        for p in item.data.polygons:
            pts=co[list(p.vertices)]
            if not (pts[:,2].max()<-58.48 or pts[:,1].min()>146. or pts[:,2].min()>90.):
                raise ValueError('Gantry intersects the free envelope: %s'%pts)
    return dock
