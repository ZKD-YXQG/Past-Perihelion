"""The primary is a luminous open graph projected by a split induction collar.
The same five meshes are used by the bridge, the internal space and Unreal.
Lengths are metres. The root is the centre of the field, not the projector.
"""
def netnode7(g,p,d,paint):
    x,y,z=map(float,p)
    g.geo([(x-d,y,z),(x+d,y,z),(x,y-d,z),(x,y+d,z),(x,y,z-.96*d),(x,y,z+.96*d)],
          [(4,2,0),(4,1,2),(4,3,1),(4,0,3),(5,0,2),(5,2,1),(5,1,3),(5,3,0)],paint)
def trace7(g,points,w,paint):
    """Triangular optical fibre with transported frame, no camera-facing cards."""
    p=[V(a) for a in points];u=V((0.,0.,1.));verts=[];faces=[]
    for j,pt in enumerate(p):
        v=(p[min(len(p)-1,j+1)]-p[max(j-1,0)]).normalized()
        u=u-v*u.dot(v)
        if u.length<.05:u=v.orthogonal()
        u.normalize();q=v.cross(u)
        verts.extend([pt+w*u,pt-.5*w*u+.866*w*q,pt-.5*w*u-.866*w*q])
        if j:
            i=j*3
            for k in range(3):
                l=(k+1)%3
                faces.append((i-3+k,i-3+l,i+l,i+k))
    if faces:g.geo(verts,faces,paint)
def glob7(a,b,r):
    return V((r*cos(a)*cos(b),r*sin(a)*cos(b),r*sin(b)))
def lens7(floating=False,cinematic=True):
    rnd=random.Random(717)
    center=part7('Emissary' if floating else 'Keeper')
    # The core is largely empty. A network of hot synapses catches the eye
    # from either side, including the unlit side of the failed network.
    core=Parts(); filaments=Parts(); motes=Parts()
    for k in range(390):
        a=rnd.uniform(0,tau);b=math.asin(rnd.uniform(-1,1))
        p=glob7(a,b,.027+.326*rnd.random()**1.31)
        shade=[BEAM,APRICOT,GILT,AQUA,BEAM,BEAM,DARK][k%7]
        netnode7(core,p,rnd.uniform(.005,.028),shade)
        if k%3==0:
            trace7(core,[.47*p,p,glob7(a+.21,b-.28,.441)],.0034,shade)
    for k in range(26):
        # Short arcs on tilted ellipses expose glowing gaps into the nucleus.
        rot=Euler((.13*k,.58*k,1.29*k)).to_matrix()
        a=k*.419;radius=.183+.0081*k
        trace7(core,[rot@V((radius*cos(t),radius*sin(t),.009*sin(4*t))) for t in np.linspace(a,a+4.56,52)],
             .0046,[BEAM,APRICOT,INK,APRICOT][k%4])
    core.put('Signal origin',center)
    # Optical scrim. Broken cells silhouette the data against the white room.
    # A polar gap exposes the bright centre from every forward sensor.
    veil=Parts()
    for row in range(32):
        b=tween(-pi*.488,pi*.488,(row+.5)/32)
        cells=max(9,round(74*cos(b)))
        for j in range(cells):
            a=tau*(j+.5+.31*(row%2))/cells
            u,v=cos(a)*cos(b),sin(b)
            if u*u+v*v<.271+.026*sin(5*a+9*b):continue
            if (row*9+j*11)%19<3:continue
            da=tau*.504/cells;db=pi*.501/32
            pts=[glob7(a+da*i,b+db*k,.727+.0041*sin(11*b)) for i,k in ((-1,-1),(1,-1),(1,1),(-1,1))]
            veil.geo(pts,[(0,1,2,3)],INK if (j+row)%6==0 else DARK)
            if (j+row)%6==0:
                trace7(veil,[pts[0]*1.007,pts[1]*1.007],.0023,APRICOT if j%7 else AQUA)
    shade7=veil.put('Field scrim',center)
    # Counter-rotate the port as the field spins so the viewer sees its core.
    if cinematic:
        shade7.rotation_mode='QUATERNION'
        def unroll(t):
            rotation=Euler((.179+.127*sin(t*4),.34*t,2.*t)).to_quaternion()
            return rotation.inverted() @ Euler((-.077+.053*t,.668*t,.112*(2*t-1))).to_quaternion()
        kcurve(shade7,'rotation_quaternion',unroll,49)
    # Six processing sectors. Each one has a different inclination, stream
    # length and phase, but all share a common analytical surface.
    currents=[]
    for j in range(6):
        piece=Parts()
        for v in range(9):
            k=j+6*v;lon=k*2.399963;b0=math.asin((k+.5)/27.-1.)
            end=lon+rnd.uniform(.71,1.88)
            radius=rnd.uniform(.774,.883)
            line=[]
            for a in np.linspace(lon,end,21):
                b=b0+.023*sin(3*a+j)+.012*sin(7*a-.3*k)
                line.append(glob7(a,b,radius+.018*sin(4*a+k)))
            color=[INK,AQUA,APRICOT,BEAM,DARK,APRICOT,INK,AQUA,GILT][(v+j)%9]
            trace7(piece,line,.0046 if v%3 else .007,color)
            netnode7(piece,line[0],.0184,BEAM if k%4 else AQUA)
            if v%4==0:
                trace7(piece,[line[0],line[0]*.841,line[0]*.591+V((.01,-.06,.016))],.0024,AQUA)
        currents.append(piece.put('Bank %02d'%(j+1),center))
    for k in range(77):
        u=rnd.random()*tau;z=math.asin(rnd.uniform(-.97,.97))
        p=glob7(u,z,.686)
        q=glob7(u+.37,z+(.21 if k%2 else -.21),rnd.uniform(.61,.706))
        trace7(filaments,[p,q,q*.78+V((.051,.017,.025))],rnd.uniform(.0017,.004),
               [APRICOT,GILT,INK,BEAM,AQUA][k%5])
        netnode7(filaments,p,.009,BEAM)
    filaments.put('Computed edges',center)
    for k in range(2650 if cinematic else 1480):
        u=2.399963*k;b=math.asin(rnd.uniform(-1.,1.))
        p=glob7(u,b,.824+.024*sin(5*u+4*b)+rnd.uniform(-.088,.015))
        c=[APRICOT,GILT,APRICOT,AQUA,INK,APRICOT,APRICOT,BEAM][k%8]
        netnode7(motes,p,rnd.uniform(.0028,.0113),c)
    stream=motes.put('Atomic clock',center)
    return center,currents,stream

def horizon7():
    crown=part7('Diadem');disk=Parts();rnd=random.Random(1785)
    # Gapped scales. Two oblique traces and a polar reference.
    for n,(pitch,yaw,z,r) in enumerate([(.201,.221,.0,1.088),(1.356,.061,-.022,.957)]):
        rot=Euler((pitch,yaw,1.616*n)).to_matrix()
        def pt(a,d=r,q=z):return rot@V((d*cos(a),d*sin(a),q))
        for j in range(3):
            a=n*.51+j*tau/3+.06
            trace7(disk,[pt(b) for b in np.linspace(a,a+1.791,56)],.0038,[AQUA,APRICOT,INK][(j+n)%3])
            trace7(disk,[pt(b,r+.017) for b in np.linspace(a+.02,a+.81,31)],.0038,[GILT,INK,BEAM][j])
            netnode7(disk,pt(a-.02),.017,BEAM)
        for j in range(192):
            if j//24 in [3,7] or j%17==7:continue
            a=tau*j/192
            if n==2 and j%2:continue
            w=.036 if j%6==0 else .012
            trace7(disk,[pt(a,r+.019),pt(a,r+.019+w)],.0034,APRICOT if j%6==0 else INK)
        for k in range(210):
            a=rnd.random()*tau
            netnode7(disk,pt(a,r+rnd.uniform(-.014,.014),z+rnd.uniform(-.016,.016)),rnd.uniform(.0018,.0065),BEAM)
    disk.put('Analytical scales',crown)
    return crown

def source7():
    pedestal=part7('Throne')
    g=Parts()
    for z,r,thick,m in [(.153,1.28,.083,PEARL),(.205,1.191,.041,MIRROR),(.235,1.127,.012,BEAM),(.241,1.08,.035,GILT),(.269,1.041,.06,DARK)]:
        g.lathe((0,0,z),Z,[(-.5*thick,r-.039),(-.33*thick,r),(.27*thick,r),(.5*thick,r-.026)],m,96)
    for j in range(7):
        g.ring((0,0,.327+.006*j),Z,.817-.071*j,.016,.023,[BEAM,GILT,OPAL,AQUA][j%4],96)
    for i in range(96):
        a=tau*i/96
        r=.971
        g.box((r*cos(a),r*sin(a),.296),(.142,.034,.038),GILT if i%4==0 else MIRROR,(0,0,a))
        if i%16==0:
            g.rod((.81*cos(a),.81*sin(a),.321),(.679*cos(a),.679*sin(a),.621),.024,APRICOT,12)
    g.put('Induction plane',pedestal,.004,1)
    return pedestal
