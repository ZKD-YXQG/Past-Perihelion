"""The port contact line drags through the same terrain used in the game.
The contact table was sampled from ArkFlight at the Ice.offset transforms.
Both ejecta and powder originate along this line. No particles are emitted
before first contact. Ground testing uses the existing landscape elevations.
"""
shelf7=np.array([(2.378,71.,34.),(2.4,69.7,32.7),(2.51,70.9,21.5),(2.76,72.6,15.1),
                 (3.21,68.9,5.8),(3.62,93.2,2.3),(4.1,101.8,2.),(4.61,143.,-.2),
                 (5.21,142.8,.2),(5.64,35.5,1.),(6.32,8.2,-13.),(6.84,13.5,-12.9)])
def front7(t,dx=0.,dy=0.):
    return np.array([dx,dy])+np.array([np.interp(t,shelf7[:,0],shelf7[:,k]) for k in (1,2)])
def ash7():
    rr=random.Random(40832)
    # The first few frames have thin fast jets. Only later is there a heavy
    # snow bank large enough to hide the hull referred to by the black box.
    front=field('Snow lofted off the chine',(.758,.841,.901),.123,0.,6.14,5.63,.89)
    for i,t in enumerate([2.377,2.431,2.49,2.667,2.86,3.18,3.779,4.38,5.49,5.82,6.25]):
        x,y=front7(t)
        z=ground(np.array([x]),np.array([y]))[0]
        sp=1.18 if t<3.1 else 1.51
        radius=np.array((39.,24.,23.))*sp
        drift=V((rr.uniform(14,44),-rr.uniform(31,56),rr.uniform(13,32)))
        o=sphere('Chine spray',(x,y,z),1.,front,None,28)
        for a,k in [(0,.002),(.045,.214),(.147,.656),(.43,1.),(.76,.914),(1.,.001)]:
            f=event7(t+a*sp*1.37)
            pos(o,V((x,y,z))+drift*a+V((0.,-5.,11.))*sin(pi*a),f)
            kv(o,'scale',tuple(k*radius),f)
    parts=552
    rng=random.Random(814459)
    origins=[];v=[];birth=[];sizes=[]
    for j in range(parts):
        t0=2.377+rng.random()**1.637*4.06
        origins.append(front7(t0,rng.gauss(0,5.2),rng.uniform(-6.,1.3)))
        size=.131+rng.random()**3.4*1.89
        speed=(1.-.58*(t0-2.377)/4.116)/(1.+size*.119)
        v.append((rng.uniform(-8.,59.)*speed,-rng.uniform(11.,63.)*speed,rng.uniform(4.1,31.)*speed))
        birth.append(t0);sizes.append(size)
    o=np.array(origins);z=ground(o[:,0],o[:,1])
    o=np.column_stack((o,z+.673))
    time=np.array([0.,.036,.097,.169,.268]+[.338+j*.208 for j in range(36)])
    # Compute all trajectories before inserting keys. The first falling contact
    # causes a short skid followed by rest, including the final rotation.
    paths=o[:,None]+np.array(v)[:,None]*time[None,:,None]
    paths[:,:,2]-=4.905*time**2
    floor=ground(paths[:,:,0],paths[:,:,1])+np.array(sizes)[:,None]*.453
    for j in range(parts):
        q=shards[j] if j<len(shards) else clone(shards[j%17],(0,0,0))
        q.animation_data_clear()
        q.scale=(.001,)*3
        start=event7(birth[j])
        kv(q,'scale',(.00012,)*3,start)
        kv(q,'scale',V((1.431,.796,.616))*sizes[j],start+1.05)
        r=V([rng.uniform(0,pi) for _ in range(3)]);spin=V([rng.uniform(-4,4) for _ in range(3)])
        for k,t in enumerate(time):
            point=V(paths[j,k])
            landed=k>=4 and point.z<=floor[j,k]
            if landed:point.z=floor[j,k]
            pos(q,point,start+t*fps)
            kv(q,'rotation_euler',r+float(t)*spin,start+t*fps)
            if landed:break
            if start+t*fps>N+5:break
    # Fine powder is organised in packets with a common drag time.
    dust=material('Atomised ice',(.823,.901,.982),.083,.416,.163)
    for j in range(48):
        t0=rng.uniform(2.382,5.736)
        x,y=front7(t0,rng.gauss(0,4.631),-3.61)
        at=V((x,y,ground(np.array([x]),np.array([y]))[0]+1.03))
        cl=Parts()
        for k in range(72):
            a=V((rng.gauss(0,4.6),rng.gauss(0,2.74),rng.uniform(-1.,5.8)))
            cl.rod(a,a+V((.16,-.14,.078)),rng.uniform(.031,.155),dust,4)
        obj=cl.put('Prow powder')
        obj.visible_shadow=False
        delta=V((rng.uniform(-9.,48.),-rng.uniform(28.,73.),rng.uniform(7.53,32.5)))
        for u,r in [(0,.0001),(.071,.673),(.22,.911),(.51,1.491),(.817,.962),(1.,.0001)]:
            f=event7(t0+u*2.023)
            pos(obj,at+delta*u*(2-u)+V((0,0,-21*u*u)),f)
            kv(obj,'scale',(r,)*3,f)
ash7()
