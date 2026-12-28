"""Cold store 07. A clear stretcher aisle, overhead utilities and an interlocked
sliding partition. All dimensions in metres. The hall and the next shot share
one world, so there is no painted view or camera cut inside the door."""
# Left and right are as seen by a camera travelling along +X.
slab=alloy('07 • ceramic facing',(.45,.50,.51),.44,.39,3.9,.00038,.33,.11)
paint=alloy('Insulating enamel',(.068,.112,.136),.52,.376,2.87,.00046,.39,.16)
rubber=material('Gland • EPDM',(.012,.016,.019),.08,.67)
ochre=material('Isolator paint',(.69,.242,.059),.39,.38)
paper=material('Screen print',(.75,.82,.81),.19,.44,.07)
stripe=material('Standby • lifeline',(.047,.34,.286),.42,.376,.12)
entry_x=-5.83
if cabin8:
    slab=bone
    paint=duck
    rubber=seal
    ochre=mango
    paper=opal
    stripe=spruce
    entry_x=ENTRY_X
def track(o,what,fn,s0,s1):
    steps=max(1,int((s1-s0)*fps))
    for j in range(steps+1):
        f=j/steps
        u=f*f*f*(10+f*(6*f-15))
        kv(o,what,fn(u),1+(s0+(s1-s0)*f)*fps)
def shaped_plate(group,x,depth,path,material):
    n=len(path)
    pts=[(a,y,z) for a in (x-depth*.5,x+depth*.5) for y,z in path]
    # Counter-clockwise in the YZ plane.
    if sum(y*path[(i+1)%n][1]-z*path[(i+1)%n][0] for i,(y,z) in enumerate(path))<0:
        pts[:n]=pts[:n][::-1];pts[n:]=pts[n:][::-1]
    group.geo(pts,[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)],material)
def rectangle(y,z,w,h,r):
    return [(y+(w/2-r)*sy+r*cos((k+i/6)*pi/2),z+(h/2-r)*sz+r*sin((k+i/6)*pi/2))
            for k,(sy,sz) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]) for i in range(7)]
def hatch(x,number,moving=False):
    wall=Parts();frame=Parts();detail=Parts()
    # The door leaves move inside a 22 cm pocket between two continuous skins.
    for sign in [-1,1]:
        for dx in [-.226,.226]:
            wall.box((x+dx,sign*4.72,1.757),(.133,7.72,3.74),graphite)
            if sign>0:wall.box((x+dx,0,3.095),(.133,1.724,1.14),graphite)
        wall.box((x,sign*5.18,1.705),(.374,6.412,3.63),graphite)
        wall.box((x-.31,sign*1.395,1.494),(.061,.829,3.043),paint)
        wall.box((x-.363,sign*1.454,1.7),(.062,.622,2.41),slab)
        wall.box((x-.367,sign*1.442,.271),(.057,.644,.376),chassis)
        # Form a radiused crown, no raised threshold across the aisle.
        for k,(dx,y,z,radius,width,mat) in enumerate([
                (-.295,1.076,2.752,.405,.204,chassis),(-.311,.911,2.587,.24,.047,black),
                (-.285,.867,2.543,.196,.057,bright),(-.26,.831,2.507,.16,.036,rubber)]):
            depth=.116 if not k else .098
            frame.box((x+dx,sign*(y-width/2),1.174),(depth,width,2.348),mat)
            a=y-radius
            curve=lambda r,t:(sign*(a+r*cos(t)),z-radius+r*sin(t))
            path=[curve(radius,pi*j/48) for j in range(25)]+[curve(radius-width,pi*j/48) for j in range(24,-1,-1)]
            shaped_plate(frame,x+dx,depth,path,mat)
            if sign==1:frame.box((x+dx,0,z-width/2),(depth,2*a,width),mat)
        for j in range(9):
            z=.165+j*.262
            detail.rod((x-.362,sign*1.011,z),(x-.33,sign*1.011,z),.0145,black,8)
            detail.rod((x-.368,sign*1.011,z),(x-.338,sign*1.011,z),.008,bright,6)
        for z in [.285,2.015]:
            frame.box((x-.39,sign*1.061,z),(.147,.142,.21),graphite)
            frame.box((x-.441,sign*1.061,z),(.07,.122,.099),chassis)
            for j in [-1,1]:detail.box((x-.478,sign*1.061,z+j*.028),(.012,.064,.011),copper)
        detail.box((x-.389,sign*1.467,.663),(.026,.594,.022),ochre)
        for h in range(6):
            detail.box((x-.375,sign*1.433,2.33+h*.052),(.057,.43,.014),graphite)
        # Wheelchair and stretcher clearance through a flush metal sill.
        for j in range(11):detail.box((x-.536,sign*(.594+j*.041),.012),(.103,.021,.004),tool,(0,0,sign*.36))
        # Machined, asymmetrically marked door face. The two halves are independent.
        leaf=axis('07 • port leaf' if sign>0 else '07 • starboard leaf',(x,0,0))
        a=Parts();b=Parts()
        a.box((0,sign*.476,1.31),(.16,.945,2.621),paint)
        shaped_plate(a,-.087,.029,rectangle(sign*.421,1.318,.746,2.456,.089),slab)
        shaped_plate(a,-.107,.017,rectangle(sign*.433,1.472,.643,1.731,.086),paint)
        shaped_plate(a,-.117,.011,rectangle(sign*.433,1.482,.61,1.68,.073),graphite)
        a.box((-.131,sign*.045,1.214),(.034,.062,2.409),chassis)
        a.box((-.138,sign*.009,1.211),(.021,.017,2.428),rubber)
        b.box((-.13,sign*.434,.92),(.012,.596,.041),ochre)
        for j in range(4):
            b.box((-.114,sign*.408,.235+j*.067),(.03,.626,.026),steel)
        for h in (.767,2.121):
            for j in (.211,.633):
                b.rod((-.14,j*sign,h),(-.125,j*sign,h),.012,bright,8)
        for h in range(4):
            y=sign*(.199+h*.139)
            b.box((-.127,y,1.056),(.012,.123,.012),thin)
        if sign==1:
            label((-.134,.432,1.709),number,.394,paper,leaf)
            label((-.136,.431,1.406),'C R Y O     /     B A Y',.056,dim,leaf)
            label((-.136,.43,1.297),'036    —    079',.046,dim,leaf)
        else:
            shaped_plate(b,-.131,.015,rectangle(-.426,1.69,.412,.536,.087),chassis)
            shaped_plate(b,-.14,.009,rectangle(-.426,1.69,.37,.493,.068),black)
            shaped_plate(b,-.147,.006,rectangle(-.426,1.69,.317,.437,.054),panel)
            for i in range(5):
                b.box((-.152,-.429,1.731-i*.039),(.004,.21,.008),thin)
                if moving:
                    led=Parts()
                    led.box((-.155,-.429,1.731-i*.039),(.002,.214,.011),mint)
                    bar=led.put('Pressure • step',leaf)
                    # The lit bars fill from bottom to top during pressure compensation.
                    track(bar,'location',lambda f:(.026*(1-f),0,0),VERIFY-i*.191-.084,VERIFY-i*.191)
            label((-.153,-.429,1.831),'101.3  kPa',.05,mint,leaf)
            label((-.136,-.423,1.314),'LIFE   SUPPORT',.052,dim,leaf)
            label((-.135,-.427,1.22),'A U X    /    0 1',.035,paper,leaf)
        a.put('Pressure door • skin',leaf,.007,3);b.put('Service marks',leaf,.0014)
        if moving:track(leaf,'location',lambda u:(x+.048*smooth(min(1,u*6)),sign*DOOR_HALF*u,0),START,CLEAR)
        # The clamps move separately and release before either door motor starts.
        for z in (.585,1.883):
            socket=Parts()
            socket.box((x-.417,.928*sign,z),(.151,.291,.139),black)
            socket.box((x-.47,.955*sign,z),(.083,.203,.11),chassis)
            socket.put('Lock • body',None,.013)
            piston=Parts()
            piston.box((0,sign*.79,z),(.098,.251,.086),steel)
            piston.box((.052,sign*.677,z),(.16,.057,.086),ochre)
            piston.box((-.057,sign*.677,z),(.016,.037,.061),bright)
            latch=piston.put('Lock • dog',None,.006)
            latch.location=(x-.37,0,0)
            if moving:track(latch,'location',lambda u:(x-.37,sign*.194*u,0),UNLOCK+(z<1)*.132,UNLOCK+.346+(z<1)*.132)
    wall.box((x,0,.004),(.801,3.427,.012),chassis)
    for j in [-1,1]:detail.box((x+j*.142,0,.011),(.018,1.84,.006),black)
    frame.box((x-.342,0,2.94),(.122,2.224,.349),graphite)
    frame.box((x-.41,0,2.928),(.033,1.93,.264),black)
    label((x-.432,.018,2.922),'0 7     /     C R Y O G E N I C S' if number=='07' else '0 8     /     T R A N S I T',.086,dim)
    indicator=material(number+' • equalise',(1.,.245,.037),0,.37,2.61)
    indicator.cycles.emission_sampling='NONE'
    if moving:
        sh=indicator.node_tree.nodes.get('Principled BSDF')
        for name in ('Emission Color','Base Color'):
            for t,c in [(0,(1,.245,.037,1)),(VERIFY,(1,.245,.037,1)),(SAFE,(.082,.994,.657,1))]:
                kv(sh.inputs[name],'default_value',c,1+t*fps)
    detail.box((x-.442,0,2.735),(.024,1.102,.024),indicator)
    for j in [-1,1]:
        detail.box((x-.412,j*1.204,1.578),(.042,.057,.479),graphite)
        detail.box((x-.44,j*1.204,1.578),(.018,.022,.42),indicator)
    arrayplate(detail,x-.463,1.411,1.559,.296,.401,'EQUALISATION','dial')
    frame.box((x-.426,-1.426,1.522),(.091,.292,.451),steel)
    frame.box((x-.488,-1.426,1.522),(.067,.22,.344),black)
    frame.box((x-.532,-1.426,1.523),(.041,.117,.222),ochre)
    label((x-.399,-1.425,1.864),'MANUAL',.05,graphite)
    wall.put('Hermetic transverse bulkhead',None,.013,3)
    frame.put('Gasket • continuous seal',None,.006,3)
    detail.put('Sensors • latch inspection',None,.0017)

def concourse():
    # A single fire break separates an instrument corridor from the cold racks.
    G=Parts();D=Parts();C=Parts()
    half=1.706
    matte=alloy('Anti-slip mineral composite',(.146,.185,.18),.041,.648,2.32,.00021,.128,.032)
    tread=alloy('Ribbed graphite kick plate',(.101,.125,.139),.087,.572,2.17,.00027,.28,.053)
    e=entry_x-.38
    for i in range(10):
        x=e-.901-1.802*i
        G.box((x,0,-.089),(1.807,3.844,.15),graphite)
        G.box((x,0,3.345),(1.813,3.731,.258),graphite)
        G.box((x,0,-.028),(1.793,1.245,.061),matte)
        G.box((x,0,3.158),(1.782,.726,.122),paint)
        for y in [-.283,.283]:
            D.box((x,y,3.095),(1.67,.013,.014),chassis)
        for side in [-1,1]:
            def slabside(u,y,z,w,d,h,m,surf=G,turn=0):
                surf.box((x+u,side*y,z),(w,d,h),m,(side*turn,0,0))
            slabside(0,1.832,1.59,1.81,.228,3.344,black)
            slabside(0,1.714,1.494,1.772,.064,1.989,slab)
            slabside(0,1.662,.317,1.747,.14,.523,paint)
            slabside(0,1.674,2.637,1.768,.134,.28,tread)
            slabside(0,1.547,2.929,1.731,.22,.498,slab,turn=.68)
            slabside(0,1.553,.138,1.711,.069,.175,rubber)
            slabside(0,1.516,.194,1.477,.024,.021,thin if i%4 else warm)
            slabside(0,1.108,.002,1.789,.836,.026,tread)
            slabside(0,1.563,-.001,1.772,.263,.026,rubber)
            slabside(0,.666,.005,1.78,.045,.014,bright)
            slabside(0,.715,.016,1.755,.024,.006,ochre if side==1 else stripe,D)
            for z in (.73,.759):slabside(0,1.679,z,1.738,.009,.015,paint,D)
            for v in [-1,1]:
                slabside(.739*v,1.677,1.517,.016,.015,1.831,graphite,D)
                slabside(v*.671,1.179,.016,.07,.129,.005,steel,D)
                for z in [.631,1.393,2.374]:
                    D.rod((x+.671*v,side*1.678,z),(x+.671*v,side*1.695,z),.012,steel,8)
            # Rails terminate at the jamb. Their brackets follow the load-bearing frames.
            C.rod((x-.902,side*1.466,.921),(x+.902,side*1.466,.921),.031,chassis,20)
            C.rod((x+.676,side*1.478,.921),(x+.676,side*1.707,.814),.022,steel,10)
            C.ring((x+.683,side*1.466,.921),X,.039,.008,.067,rubber,16)
            # Twin fluid channels, one emergency harness, all in the service trough above the aisle.
            slabside(0,.659,3.247,1.794,.481,.096,steel)
            slabside(0,1.163,3.213,1.763,.497,.169,slab)
            for j in range(3):
                k=.53+.131*j
                C.rod((x-.911,side*k,3.116),(x+.911,side*k,3.116),.045 if j else .058,steel if j else copper,14)
                for u in (-.417,.357):
                    C.ring((x+u,side*k,3.116),X,.064,.012,.039,graphite,16)
            slabside(0,.929,3.115,1.739,.203,.121,paint)
            for j in range(2):
                slabside(0,.906+j*.064,3.043,1.54,.034,.047,lamp if i!=1 or side==1 else dim,D)
            for j in range(23):
                slabside((j-11)*.062,1.594,2.633,.041,.036,.137,rubber,D)
            if i%3==1 or i==0:
                # Open-centre rib. Both feet are behind the handrails.
                slabside(-.787,1.614,1.287,.174,.176,2.574,paint)
                slabside(-.787,1.427,2.799,.174,.193,.766,chassis,turn=.667)
                slabside(-.787,.636,3.072,.174,1.256,.175,paint)
                for z in (.341,1.153,2.237):
                    slabside(-.787,1.517,z,.177,.058,.108,steel,D)
                for j in range(4):
                    slabside(-.787,1.486,2.211-.034*j,.082,.015,.019,tool,D)
            else:
                slabside(-.842,1.657,1.652,.109,.131,2.223,chassis)
                slabside(-.842,1.587,1.827,.039,.023,.737,thin,D)
            if side==1 and i in (5,2):
                # A bank of actual fused outlets. Same 01 harness and handles as the playable board.
                slabside(0,1.621,1.463,1.123,.121,.94,paint)
                slabside(0,1.547,1.456,1.042,.04,.832,black)
                for j in range(3):
                    u=-.286+.281*j
                    for z in (1.629,1.274):
                        D.rod((x+u,1.512,z),(x+u,1.564,z),.077,chassis,24)
                        D.rod((x+u,1.486,z),(x+u,1.524,z),.058,rubber,24)
                    line=[(x+u,1.495,1.629),(x+u,1.431,1.62),(x+u+.047,1.363,1.522),
                        (x+u+.06,1.382,1.382),(x+u,1.421,1.284),(x+u,1.495,1.274)]
                    # Strain relief sleeves and a flexible hose with a smooth bend radius.
                    for _ in range(3):
                        line=[line[0]]+[V(a).lerp(V(b),r) for a,b in zip(line,line[1:]) for r in (.25,.75)]+[line[-1]]
                    polyline('Emergency bypass',line,.019,ochre if j==0 else stripe if j==2 else chassis)
                    for z in (1.629,1.274):
                        C.rod((x+u,1.493,z),(x+u,1.449,z),.034,steel,12)
                        for k in range(3):C.ring((x+u,1.455+k*.009,z),Y,.037,.005,.004,bright,16)
                    font('Circuit',(x+u,1.51,1.874),('A','B','C')[j],.047,dim)
                    slabside(u,1.511,1.788,.118,.039,.018,keylit,D)
                font('Backup circuit',(x-.357,1.668,2.211),'01',.395,paint)
                font('Lifeline',(x+.196,1.669,2.238),'E M E R G E N C Y',.075,graphite)
                font('Lifeline',(x+.196,1.668,2.104),'B U S      /      0 7',.059,graphite)
                slabside(.433,1.478,1.472,.053,.13,.321,ochre,D)
            elif side==-1 and i in (6,3,1):
                slabside(0,1.628,1.548,1.415,.102,1.851,paint)
                for u in (-.342,.342):
                    slabside(u,1.556,1.549,.646,.068,1.777,slab)
                    slabside(u,1.523,1.98,.468,.016,.194,paint,D)
                    slabside(u,1.518,1.979,.34,.029,.051,thin,D)
                    slabside(u,1.521,1.663,.129,.039,.279,graphite,D)
                    slabside(u,1.481,1.659,.034,.049,.185,chassis,D)
                    for j in range(6):
                        slabside(u,1.519,1.179+.031*j,.379,.021,.016,black,D)
            elif i in (3,6,7) or (i==1 and side==1):
                font('Compartment',(x,side*1.669,1.772),'0 7',.398,paint,(pi/2,0,0 if side>0 else pi))
                font('Direction',(x,side*1.668,1.446),'C R Y O G E N I C S',.061,graphite,(pi/2,0,0 if side>0 else pi))
                for j in range(3):
                    for sign in [-1,1]:
                        a=x+.445+j*.083
                        C.rod((a,side*1.654,1.629),(a-.055,side*1.654,1.629+sign*.079),.014,ochre,thick=.014)
        light('Suspended baffle',(x,.62*(-1)**i,2.91),(x+.11,0,.32),(.812,.916,1.) if i%3 else (1.,.849,.717),56.,1.884,'AREA',1.78)
        if i in (5,2):light('Board wash',(x+.122,.782,2.34),(x,1.6,1.33),heat,6.7,.61)
    G.put('Gallery • pressure skins',None,.01)
    D.put('Gallery • inspection layer',None,.0014)
    C.put('Gallery • thermal ducts',None,.003)
    hatch(entry_x,'07',True)
    light('Interlock',(e-1.216,.552,2.653),(e,0,1.39),(.963,.927,.862),45.,1.424)
    light('Step • amber',(e-.867,-1.228,.43),(e,.07,.46),heat,11.9,.43)
    if cabin8:
        load('Clinic')
        camera(lambda t:passage(t*(N-1)/fps),aperture=7.6)
        return
    # End on the same axis, elevation, lens, roll and rack as frame 1 of 'vault'.
    def travel(t):
        u=smooth((t-.754)/.246)
        v=smooth((t-.795)/.205)
        x=-21.545+18.151*t
        eye=(x,-.246+.225*sin(t*pi)-.018*u-.966*(1-t)*v,1.467+.15*t+1.078*u+1.59*(1.-t)*v)
        aim=(x+6.59,.077+1.575*v+2.81*(1.-t)*v,1.415+.146*sin(t*pi)-.034*v-.593*(1.-t)*v)
        return eye,aim,24.8-3.73*u-3.11*(1.-t)*v,-1.04+1.081*t+3.26*u+5.6*(1.-t)*v
    camera(travel,32,5.6)
