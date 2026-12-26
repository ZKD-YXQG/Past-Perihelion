"""Ring encounter. Same hull, damaged control bays and engine cover throughout."""
load('Transfer');load('Vent');load('Inertia');load('Breakup')
s.cycles.volume_biased=True
s.render.motion_blur_shutter=.312
s.view_settings.exposure=-.148 if shot=='corehit' else .07
optics(1.08,.336,.05)
sky(1.56,192,-18)
vessel=axis('Asteria / ballistic')
body,F=ark(vessel)
refit(vessel,F,shot!='coast',shot=='graze')
driveBay7(vessel,F,shot)
sun((.546,-.698,.417),(1.,.847,.703),3.84 if shot=='graze' else 2.85,.842)
sun((-.34,-.457,-.67),(.32,.451,.661),.497,18.2)
sun((-.766,.264,.51),(.386,.589,1.),1.42,4.1)
if shot=='graze':
    belt(planet((11780,19651,-9918),7462,.54,.48))
    destination((-536,9600,-1460),1324)
    carbon7=field7('Ice and stone',1981,False,1782)
    port7(vessel,F,True)
    # The perspective tightens as the observer catches the ship. No objects
    # are parented to the camera. Additional passes above or below the hull
    # supply foreground parallax without hiding the damage.
    rr=random.Random(39613)
    for j in range(127):
        p=V((rr.uniform(-313.,366.),rr.uniform(-214.,-98.),rr.choice([1,-1])*rr.uniform(83.,171.)))
        v=flow7+V((rr.uniform(-5,5),rr.uniform(-3,3),rr.uniform(-.64,1.)))
        a=rr.uniform(-4,10.21)
        rock=stone('Clearance',carbon7,641+5*j,3 if j>9 else 4)
        at7(rock,p,v,a,.68+rr.random()**3*3.91,rr,False,.4)
    def traceCamera(t):
        # Perspective advances at roughly constant projected plate speed.
        secant=1/(1+1.428*t)
        dist=852.*secant
        aim=V((32.-115.*t,-22.-18.*t,9.-5.*t))
        theta=-.372+.723*t
        eye=aim+V((dist*sin(theta),-dist*cos(theta),dist*(.186-.082*t)))
        return eye,aim,32.1+3.7*t,9.-11.3*t
    camera(traceCamera)
elif shot=='corehit':
    belt(planet((11780,19651,-9918),7462,.54,.48))
    carbon7=regolith()
    port7(vessel,F)
    exodus7(vessel,F,0.)
    breach7(vessel,F)
    afterburn7(vessel,F,shot)
    light('Cold sky',(-69.,-93.,33.),hole7,(.371,.582,1.),56191.,31.,'AREA',22.)
    def ruptureCamera(t):
        elapsed=sec*t-lag7
        rumble=exp(-2.72*elapsed)*smooth(elapsed*41.) if elapsed>0 else 0.
        dx=rumble*(1.18*sin(31*elapsed)+.384*sin(69*elapsed))
        dz=rumble*(.54*sin(46*elapsed)+1.04*sin(25*elapsed))
        turn=1.04*rumble*sin(37*elapsed)
        # Keep clear of the fore edge of the radiator until its trunnions part.
        focus=hole7+V((36.62-39.9*smooth(t/.569)+dx,0.,1.37+dz))
        phi=.729-.787*t
        dist=138.6-49.71*smooth(t/.456)+41.*smooth((t-.42)/.58)
        eye=hole7+V((dist*sin(phi),-dist*cos(phi),21.-12.*t))
        return eye,focus,29.6+6.37*t,5.21-9.63*t+turn
    camera(ruptureCamera)
elif shot=='coast':
    port7(vessel,F)
    afterburn7(vessel,F,shot)
    destination((7220,10500,-9480),11100,.583)
    kcurve(vessel,'rotation_euler',lambda t:(-.11-.386*t,.013+.211*t,-.141+.139*t))
    # Continue each lost panel on a single tangent away from its actual root.
    exodus7(None,F,10.)
    camera(lambda t:((-497.+411*t,-511.-53*t,112.+108.*t),(-31.+23.*t,-26.,-11.+17.*t),31.3+2.3*t,-10.+12.3*t),42)
inertial7()
