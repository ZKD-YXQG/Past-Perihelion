"""Wake shear, ground strike and buried state. The final pose uses the UE deck basis."""
load('Vent');load('Basin')
s.cycles.volume_biased=True
s.cycles.volume_step_rate=2.31
s.cycles.volume_max_steps=48
pickup=shot in ('bowshock','strikeice')
highshot=shot in ('fall','bowshock')
surface()
weather(167. if pickup else 57. if shot=='fall' else 86.,
        6210. if shot=='bowshock' else 1836. if shot!='fall' else 2783.)
if not highshot:fieldstones()
hull=axis('Asteria • approach')
Q=M.Rotation(rad(7.5),3,'Y')@M.Rotation(rad(10.5),3,'X')
stop=V((12.21,-5.,3.2))-Q@V((12.21,-3.7,0))-Q@V((0,-45.4,1.9))
shell8,F=ark(hull,shot=='hush')
def offset(seconds):
    slide=min(1.,seconds/4.74)
    down=max(0.,-seconds)
    dx=-177.*(1.-max(0.,slide))**2-74.6*down
    z=57.4*max(0.,1.-slide)**2 if seconds>=0 else 57.4+24.2*down+.547*down**2.
    # Match position and first derivative with the next shot at the cut.
    high=max(0.,(down-2.32)/12.)**2.19
    return stop+V((dx-12320.*high,-down*.87,z+5550.*high))
def angle(seconds):
    shake=0. if seconds<0 else sin(seconds*5.89)*exp(-seconds*1.59)
    down=max(0.,-seconds)
    return (rad(10.5+down*.89)+.028*shake,rad(7.5+down*.442)+shake*.025,rad(-.049*down))
if pickup or shot=='hush':
    import json
    load('Descent')
    survey=json.loads((cache/'KeplerContact.json').read_text('utf8'))
    assert np.linalg.norm(np.array(stop)-AT_REST)<.0001
    def offset(seconds):return V(origin8(seconds,survey['height']))
    angle=attitude
    assert audit_motion()==survey['camera_mps']
if shot!='hush':
    refit(hull,F,False,False)
    if pickup:
        load('Inertia');load('Breakup')
        driveBay7(hull,F,shot)
        port7(hull,F)
    else:
        q=Parts()
        for k in range(39):
            x=rng.uniform(-129,-94);z=rng.choice([-5,12])+rng.uniform(-2.1,1.6)
            q.box((x,-39.5,z),(rng.uniform(.86,5.3),rng.uniform(2.,6.),1.62),rng.choice([F[2],F[0],F[8]]),tuple(rng.uniform(-1.,1.) for _ in range(3)))
        q.put('Hazardous port • peeled plate',hull,.041)
        b=light('Broken pipe',(-111,-45,6),(-114,-38,1.),(1.,.213,.037),281804,9.,'POINT',parent=hull)
        kcurve(b.data,'energy',lambda t:188312+88104*sin(48*t)*sin(22*t),64)
        fire=field('Coolant burn',(.18,.057,.023),.149,5.6,11.3,4.769)
        for i in range(6):
            bloom('Shear',(-111.,-42.,4.7),(61.1,21.,17.3),fire,-2.9+i*2.57,4.18,(-182.,-9.,41.),hull)
    travelSamples=N-1 if pickup else 62
    for i in range(travelSamples+1):
        t=i/travelSamples;s0=(clock8(t,sec,fps) if pickup else sec*t)-(14.32 if highshot else 2.32)
        pos(hull,offset(s0),1+t*(N-1));kv(hull,'rotation_euler',angle(s0),1+t*(N-1))
if shot=='fall':
    load("CloudDeck")
    def cat(t):
        center=offset(sec*t-14.32)
        return (center+V((-423+322*t,-298-107*t,139-61*t)),center+V((-11+t*56,8,-61+t*33)),27+1*t,-14.4+23.7*t)
    camera(cat,72)
elif shot in ('plough','strikeice'):
    # Break the shelf in packets where the nose meets it.
    frost=material('Fractured rime',(.57,.753,.836),.048,.331)
    slate=material('Glacial till',(.096,.124,.138),.11,.585)
    shards=[stone('Spindrift',frost if k%4 else slate,k,2 if k<12 else 3) for k in range(17)]
    if pickup:load('IceBreak')
    else:
        for j in range(287):
            q=shards[j] if j<len(shards) else clone(shards[j%17],(0,0,0))
            q.animation_data_clear()
            speed=rng.uniform(.51,2.88)
            span=.187+rng.random()**2.41*2.281
            at=2.29+rng.uniform(0.,2.85)**1.36
            v=V((rng.gauss(11.,6.83),-rng.uniform(5.,28.),rng.uniform(4.,31.)))
            p=V((41.+(at-2.29)*36.,15.+rng.uniform(-6.,14.),4.+rng.uniform(-4.,8.)))
            for k in range(12):
                t=k*.565
                f=1+(at+t)*fps
                z=p+v*t+V((0.,0.,-5.08*t*t))
                z.z=max(z.z,-2.23)
                pos(q,z,f)
                kv(q,'rotation_euler',(t*speed,-t*speed*.644,t*speed*.712),f)
                kv(q,'scale',V((1.3,.855,.641))*span*(.001 if k==0 else 1.),f)
    vapor=field('Raised snow',(.86,.932,1.),.054,0.,5.667,4.7)
    for i in range(0 if pickup else 4):
        bloom('Cloud',(55+28*i,17.,9.),(141.+i*13,94.+i*4,99.+i*6),vapor,2.12+i*.67,10.-i*.51,(92.,-57.,54.+i*9))
    def camera_from_ice(t):
        if pickup:
            time=clock8(t,sec,fps)
            shake=time-GROUND_CUT
            hit=sin(39.1*shake)*exp(-3.21*shake) if shake>0 else 0.
            eye,aim,mm,tilt=ground_eye(time)
            return eye,V(aim)+V((0.,0.,1.267*hit)),mm,tilt+.725*hit
        h=t*sec-2.32
        shock=sin(h*42)*exp(-h*1.236) if h>0 else 0.
        return ((148-196*t,-207+35*t,22.1+shock*1.21),(-54+147*t,57,46.-24*t+shock*2.2),22.2+3.21*t,5.86*t-3.+shock*1.171)
    camera(camera_from_ice,183)
elif shot=='hush':
    # Invert the terrain-space export once, so the damaged film hardware
    # and the hull material keep their exact ship-space registrations.
    inv8=Q.inverted().to_4x4()@M.Translation(-stop)
    shell8.data.transform(inv8)
    shell8.name='Asteria • sheltered'
    hull.location=stop;hull.rotation_euler=Q.to_euler()
    # The cut lands on the same hardware as the last exposure of impact.
    # No live exhaust. The terrain hides the ventral mounts.
    load('Maneuver')
    attitudes10(hull,F)
    refit(hull,F,False,False)
    load('Inertia');load('Breakup')
    # Use pre-impact surfaces for the seven fixed scars. Folded cabin
    # cladding must not move a contact after the original impact.
    load('DockPlan')
    src8,ids8=datum8(root/'Content/Geometry/ArkFlight.meshbin')
    clean=mesh('Pre-impact contact reference',src8.reshape(-1,3),np.arange(src8.size//3).reshape(-1,3),F,ids8,hull)
    clean.hide_render=True
    port7(hull,F,source=clean)
    bpy.data.objects.remove(clean,do_unlink=True)
    driveBay7(hull,F,'strikeice')
    # Reuse the damage state, including all settled shelf fragments.
    frost=material('Fractured rime',(.57,.753,.836),.048,.331)
    slate=material('Glacial till',(.096,.124,.138),.11,.585)
    shards=[stone('Spindrift',frost if k%4 else slate,k,2 if k<12 else 3) for k in range(17)]
    load('IceBreak')
    s.view_settings.exposure=-.234
    for j in range(42):
        a=rng.uniform(-354,91);b=rng.uniform(-126,-13)
        q=Parts()
        q.box((0,0,0),(rng.uniform(2.6,12.7),rng.uniform(1.8,7.),.16),rng.choice([F[1],F[6],F[8]]))
        o=q.put('Ablative cladding',None,.042,2)
        o.location=(a,b,float(ground(np.array([a]),np.array([b]))[0])+.374)
        o.rotation_euler=(rng.uniform(-1.,1.),rng.uniform(-.81,.68),rng.uniform(-2.,3.))
    smoke=field('Acid smoke',(.075,.079,.081),.047,.0,4.6,5.6)
    for i in range(6):
        bloom('Column',(-106,-3.,31.),(97.,71.,103.),smoke,-14+i*5.,18.,(-162.,88.,161.))
    camera(lambda t:((288.-179*t,-446.+128*t,114.7-46.3*t),(-4.,43.,16.47),29-3*t,2.-2.97*t),41)
if shot=='bowshock':
    # The 14-second transfer used a camera-relative chart. Translate the
    # fragments into the surface chart too, without inheriting the hull roll.
    free12=axis('Detached cooling cassettes')
    def inertial12(f):
        elapsed=clock8(f,sec,fps)
        return offset(elapsed-ENTRY)+V((-16.64,-.4,-.7))*elapsed**2
    kcurve(free12,'location',inertial12,N-1)
    exodus7(free12,F,24.)
if shot not in ('bowshock','strikeice'):load('EntryWeather')
if pickup or shot=='hush':load('ThermalWear')
if shot in ('strikeice','hush'):load('IceScar')
if pickup:
    load('Thermosphere')
    inertial7()
