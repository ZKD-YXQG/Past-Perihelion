"""Kepler and Aegir. One bridge, two distinct starts of the same primary."""
load('Deck');load('Watchdog');load('Bridge')
load('Lattice');load('Kernel')
departing=shot in ('bootstrap','post')
physical=shot=='post'
bench_only=shot=='bootstrap'
s.render.use_motion_blur=False;s.cycles.max_bounces=4
s.view_settings.exposure=-.214
collar=axis('Forward matrix',(1.327,0.,1.827))
hardware=Parts()
for j,(r,h,z,col) in enumerate([(.247,.045,-.031,graphite),(.241,.012,-.009,copper),(.223,.021,.002,black),(.191,.006,.029,dim)]):
    hardware.lathe((0,0,z),Z,[(-h/2,r-.009),(0,r),(h/2,r-.002)],col,80)
for j in range(64):
    a=tau*j/64
    hardware.box((.216*cos(a),.216*sin(a),.027),(.034,.009,.017),bright if j%4 else copper,(0,0,a))
hardware.put('Collimator',collar,.0017,2)
for i in range(6):
    p=Parts()
    a=tau*i/6;b=a+.741
    m=material('Terminal',(.011,.483,.768),.28,.261,0)
    trace7(p,[(.168*cos(f),.168*sin(f),.036) for f in np.linspace(a,b,23)],.006,m)
    p.put('Pickup',collar)
    delay=(-1. if physical else 2.31+.426*i) if departing else (RESUME+.04+.756*i)
    kcurve(emiss(m),'default_value',lambda t:.006+4.5*smooth((t*sec-delay)/.14),88)
# Relays energise in groups, not with a global exposure ramp.
hits=[] if departing else CONTACTS
def shock(time,frequency=0):
    return sum(exp(-(time-v)*9)*cos((time-v)*frequency) for v in hits if v<=time<=v+.55)
for j,l in enumerate([o for o in list(s.objects) if o.type=='LIGHT' and o.data.type=='AREA' and o!=fault]):
    init=l.data.energy
    delay=(-2. if physical else .64+j*.197) if departing else RESUME+.12+j*.202
    low=.075 if departing else .151
    if 'Window' in l.name:low=.65
    kcurve(l.data,'energy',lambda t:init*(low+(1-low)*smooth((t*sec-delay)/.81)),83)
for j,m in enumerate((cold,lamp,mint,warm,thin)):
    base=emiss(m).default_value
    delay=(-2. if physical else .68+j*.778) if departing else RESUME+.44+j*.527
    kcurve(emiss(m),'default_value',lambda t:base*((.015 if departing else .066)+.92*smooth((t*sec-delay)/.51)),86)
kcurve(emiss(instrument),'default_value',lambda t:1.49 if physical else 1.61*smooth((t*sec-.048)/.144) if bench_only else 1.732+.363*shock(t*sec),102)
if not departing:
    kcurve(fault.data,'energy',lambda t:.29+52*shock(t*sec)+4.6*smooth((t*sec-2.73)/.233)*(1-smooth((t*sec-7.43)/2.04)),202)
    for j,ht in enumerate(hits):
        side=-1 if j%2==0 else 1
        alarm7=light('Deflection',(8.7,side*4.3,3.33),(0.,0.,1.21),(.379,.807,1.),0,1.877,'AREA',2.21)
        for d,energy in [(-.06,0.),(.0,346.),(.047,1143.),(.11,379.),(.21,161.),(.419,.0)]:
            kv(alarm7.data,'energy',energy,1+fps*(ht+d))
        # A sliver of reflected light runs across the overhead panels.
        pos(alarm7,(7.5,side*5.,2.6),1+ht*fps)
        pos(alarm7,(6.,-side*3.,3.657),1+(ht+.373)*fps)
# Power first fills the origin, then the six surfaces unfold independently.
signal,banks,inner=lens7(False,True)
halo=horizon7()
targetZ=2.248
first=.301 if physical else 12. if bench_only else RESUME+1.14
rise=2.863 if departing else ONLINE-first
def gate7(t):return smooth((t*sec-first)/rise)
def r7(t):return .00002+.329*gate7(t)**.8
for anchor in (signal,halo):
    kcurve(anchor,'location',lambda t:(1.33,0,1.877+(targetZ-1.877)*gate7(t)+.005*gate7(t)*sin(7*t)),64)
    kcurve(anchor,'scale',lambda t:(r7(t),r7(t),r7(t)*(.087+.913*gate7(t))),74)
for j,bus in enumerate(banks):
    kcurve(bus,'scale',lambda t:(.01+.99*smooth((gate7(t)-.104*j)/.392),)*3,113)
    kcurve(bus,'rotation_euler',lambda t:(0.,0.,(1.4+.13*j)*(1.-gate7(t))+.27*t),63)
kcurve(signal,'rotation_euler',lambda t:(.179+.127*sin(t*4),.34*t,-pi/2+2.*t),39)
kcurve(inner,'rotation_euler',lambda t:(.61*t,.14,1.83*t))
kcurve(halo,'rotation_euler',lambda t:(.41+.237*sin(5*t),.416,-2.18*t),36)
pool=light('Aperture',(1.327,0.,2.247),None,(.176,.753,1.),0,.27,'POINT')
kcurve(pool.data,'energy',lambda t:(12.1+2.1*sin(13*t))*gate7(t)*(1. if departing else .151-.126*smooth((t-.815)/.182)),104)
# Data rising through the collimator is a stack of short visible filaments.
g=Parts()
for j in range(124):
    a=j*2.39996;r=rng.uniform(.049,.151)
    d=rng.uniform(.042,.221)
    trace7(g,[(r*cos(a),r*sin(a),d),(.73*r*cos(a),.73*r*sin(a),d+rng.uniform(.014,.095))],.00068,[AQUA,APRICOT,BEAM][j%3])
stream=g.put('Waveguide',collar)
kcurve(stream,'scale',lambda t:(max(gate7(t),.0001),)*3,45)
kcurve(stream,'rotation_euler',lambda t:(0,0,4.2*t),32)
# Follow the physical switch-on, the display, then the volume above it.
load('OpticalBench')
if bench_only:
    def start8(t):
        # Focus is locked to the glass, not the material laid over the cut.
        return ((-.556+.601*t,.372-.456*t,1.531-.125*t),
                (1.188,.031-.047*t,1.402),34.9,.97-1.58*t)
    camera(start8,aperture=8.)
elif physical:
    def project8(t):
        a=smooth(t/.734)
        return ((.119-1.213*t,.439-.61*t,2.042+.219*t),
                (1.311+.043*t,.009-.019*t,1.894+.359*a),32.2,1.831-2.96*t)
    camera(project8,aperture=6.1)
else:
    def resume7(t):
        f=t*sec
        travel=1-(1.-clamp(f/7.88))**1.736
        lift=smooth((f-6.36)/5.76)
        inspection=smooth((f-10.21)/4.79)
        j=shock(f,49.)
        eye=(-2.944+2.731*travel-.138*inspection-.189*lift,.246-.572*t+.294*inspection,
            1.84-.363*travel+.76*lift+.008*j)
        at=(1.212+.119*lift,.043-.086*t+.041*inspection,1.462-.054*travel+.806*lift+.056*inspection+.006*j)
        return eye,at,32.1-6.45*lift+1.473*inspection,.96-1.38*t+.36*j
    # The physical emitter goes into standby. This is a diagnostic copy of
    # the sleeping core. Power returns to the Prism on the next shot.
    for m in (APRICOT,BEAM,AQUA,PURPLE):
        em=emiss(m); normal=em.default_value
        kcurve(em,'default_value',lambda t:normal*(.067+.137*smooth((t*sec-first)/2.1))*(1.-.917*smooth((t*sec-12.37)/2.49)),76)
    for beam in (signal,stream):
        # A terminal can display an inert shell. Do not reconstruct the AI
        # from an empty centre while the watchdog is only opening its link.
        for o in list(beam.children)+[beam]:
            if o.name.startswith(('Signal origin','Computed edges','Waveguide')):
                kv(o,'hide_render',True,1)
    camera(resume7,aperture=5.1)
    load('RingGlass')
