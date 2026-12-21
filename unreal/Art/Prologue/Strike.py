"""The debris encounter. Trajectories are sampled in the ship's inertial frame."""
load('Vent')
optics(.976,.423,.084)
sky(1.84,192,-18)
vessel=axis('Asteria • inertial')
body,F=ark(vessel)
impact=3.43
p=V((-111.,-39.43,3.83))
refit(vessel,F,shot!='orbit',shot=='stream')
sun((.44,-.59,.317),(.896,.728,.578),3.58 if shot=='stream' else 2.01,.87)
sun((-.34,-.457,-.67),(.32,.451,.661),.448,21)
sun((-.766,.264,.51),(.386,.589,1.),1.28,4.1)
if shot=='stream':
    stony_stream()
    plate=Parts();plate.box(p,(35,.87,21.1),F[0]);plate.put('Shear bay',vessel,.046)
    planet((11180,19651,-9918),7462,.54,.43)
    camera(lambda t:((-479.+211*t,-1075+663*t,257-169*t),(-131+18*t,-21-18*t,19.),28+11*t,19-9*t),32)
    s.render.motion_blur_shutter=.56
elif shot=='puncture':
    s.view_settings.exposure=-.352
    planet((11180,19651,-9918),7462,.54,.43)
    splitpanel(vessel,p,F,impact)
    spill_sails(vessel,F,impact+.28)
    b=stone('Iron bolster',regolith(),556,5)
    b.scale=(6.6,5.2,4.93)
    for t in [0.,impact-.28,impact,impact+.15,sec]:
        kv(b,'location',p+V((31,-27,9.1))*(impact-t),1+t*24)
        kv(b,'rotation_euler',(t*.71,t*.91,-.41*t),1+t*24)
        kv(b,'scale',(6.6,5.2,4.93) if t<=impact else (.0001,)*3,1+t*24)
    recoil=light('Ion flash',p+V((0,-6.7,0)),p,(1.,.341,.082),0,4.6,'POINT')
    for t,e in [(0,0),(3.371,0),(3.463,3774841),(3.62,849051),(3.88,281036),(4.35,201941),(4.92,42796),(5.83,77117),(6.67,42649),(10,8907)]:kv(recoil.data,'energy',e,1+t*24)
    inner=field('Fuel mist',(.174,.05,.026),.162,2.48,17.5,5.56)
    blaze=field('Arc',(.84,.54,.23),.14,11.1,19.41,3.64)
    bloom('Overpressure',p,(46,41,36),blaze,impact-.07,1.877,(-16,-27,7))
    bloom('Venting',p,(47,72,28),inner,impact+.112,6.9,(-17,-24,4))
    light('Occultation',(-57.,-105.,54.),p,(.42,.682,1.),142718.,41.,'AREA',29.)
    bright_spray(p,(-21,-37,6),impact,vessel,32)
    camera(lambda t:((-43.-106.*t,-151.-31*t,21.+3.6*t+sin(t*43)*exp(-((t-.38)/.07)**2)*1.7),
                      (-82.-33.*smooth(t*2.)+1.01*sin(t*81)*exp(-((t-.38)/.07)**2),-33.,6.5+4*t),28+7*t,7.-11*t+1.84*sin(t*57)*exp(-((t-.395)/.081)**2)),104)
    for b in bpy.data.materials:
        if b.name.startswith('Magnetic'):
            for t,u in [(0.,7.8),(4.,7.8),(4.47,1.614),(4.56,4.33),(5.34,.12),(5.68,1.22),(6.08,.008)]:kv(emiss(b),'default_value',u,1+t*24)
elif shot=='orbit':
    planet((8480,9510,-9390),8510,.45,1.4)
    s.view_settings.exposure=-.024
    kcurve(vessel,'rotation_euler',lambda t:(-t*.67+.11,-.1+.28*t,.09*t))
    flame=field('Propellant',(.153,.166,.162),.208,3.18,18.,5.68)
    for j in range(9):
        v=V((-62.-rng.uniform(10.,84.),-63.+rng.uniform(-28.,41.),rng.gauss(0.,21.)))
        bloom('Gas cloud',p,(59.+rng.uniform(0.,35.),42.,24.),flame,-3.+j*1.21,4.8,v,vessel)
    light('Hot keel',p+V((0,-8.,0)),p,(1.,.196,.036),114681.,8.,'POINT',parent=vessel)
    for j in range(19):
        x=rng.uniform(-190,-107);y=rng.uniform(-165,-78);z=rng.uniform(-16,47)
        q=Parts();q.box((0,0,0),(15.743,11.93,.547),F[11])
        for side in [-1,1]:q.box((.742*side,5.762*side,0.),(14.88,.341,.655),F[8])
        o=q.put('Ejected spar')
        pos(o,(x,y,z),1);pos(o,(x-179+rng.gauss(0,101),y-69+rng.gauss(0,42),z-26+rng.gauss(0,85)),N)
        kv(o,'rotation_euler',(rng.random(),.36,1.),1);kv(o,'rotation_euler',(rng.random()*5,rng.random()*3,rng.random()*4),N)
    camera(lambda t:((-490+383*t,-336-84*t,129.+111*t),(-9+16*t,-40+16*t,-28-51*t),32+5*t,-18.+36*t),47)
