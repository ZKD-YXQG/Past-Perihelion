"""Flight deck. Negative X is aft. Timed faults are local to the second pass."""
damaged=shot=='failure'
s.view_settings.exposure=-.35
load('Transfer')
if shot in ('post','bootstrap'):
    load('Terra')
    earth((1.,.227,.106),(-.352,-.791,.57),-.242,.198)
else:
    belt(planet((20800,-4100,-5620),7380,.49,.79))
    destination((14500,3900,1470),2300)
sun((.672,-.351,.137),(.688,.808,1.),.635,.61)
G=Parts();D=Parts();Q=Parts();L=Parts()
G.box((1.,0,-.182),(22.,16,.314),graphite)
G.box((1.,0,4.19),(22.,16,.315),graphite)
for n in range(-4,5):
    y=n*1.31
    for j in range(-5,6):
        x=j*1.79
        G.box((x,y,-.051),(1.77,1.289,.129),floor)
        G.box((x,y,4.01),(1.766,1.291,.213),steel)
        if n in (-1,1,-3,3):
            G.box((x,y,3.875),(1.55,.39,.08),graphite)
            for a in [-1,1]:
                Q.box((x,y+a*.106,3.825),(1.438,.069,.033),cold if n in [-1,1] else chassis)
for side in [-1,1]:
    for j in range(-5,4):
        x=j*1.73
        G.box((x,side*5.94,2.01),(1.72,.966,4.3),graphite)
        G.box((x,side*5.49,2.14),(1.51,.41,2.917),steel)
        G.box((x,side*5.13,.812),(1.647,.866,1.632),graphite,(side*.14,0,0))
        G.box((x,side*5.17,3.462),(1.71,.491,1.6),porcelain,(side*.76,0,0))
        G.box((x+.62,side*4.922,2.177),(.163,.137,2.933),black)
        Q.box((x+.62,side*4.821,2.02),(.061,.037,2.13),cold)
        Q.box((x-.06,side*4.926,2.03),(1.134,.147,.72),panel)
        for k in range(19):
            D.box((x-.53+k*.043,side*4.833,2.19),(.023,.01,rng.uniform(.04,.19)),thin if k%4 else mint)
        for i in range(3):
            D.rod((x-.93,side*(4.71+.22*i),3.46-i*.27),(x+.91,side*(4.71+.22*i),3.46-i*.27),.042,bright if not i else black)
        D.rod((x-.922,side*2.793,.45),(x+.88,side*2.793,.45),.033,steel)
        D.rod((x,side*2.793,.45),(x,side*2.793,0),.032,steel)
        G.box((x,side*2.814,.19),(1.719,.352,.211),graphite)
        Q.box((x,side*2.625,.204),(1.559,.05,.041),warm if j%4==1 else lamp)
for i in range(-3,4):
    u=i*1.76
    G.box((6.29,u,.446),(1.24,1.739,.921),steel)
    G.box((6.29,u,3.879),(1.333,1.75,.753),black)
    Q.box((5.6,u,3.671),(.044,1.53,.072),cold if i%2 else steel)
    for side in [-1,1]:
        a=V((6.28,u+side*.85,.68));b=V((5.27,u+side*.85,3.66))
        G.rod(a,b,.131,graphite,thick=.122)
        G.rod(a+V((-.16,0,0)),b+V((-.16,0,0)),.043,bright)
        D.rod(a+V((-.241,0,0)),b+V((-.241,0,0)),.015,black)
for x0 in [-4.69,-1.88,.71]:
    for j in [-1,1]:
        G.rod((x0,j*5.41,.32),(x0,j*4.04,3.94),.231,black,thick=.346)
        for k in [-1,1]:
            G.rod((x0+k*.21,j*5.41,.32),(x0+k*.21,j*4.04,3.94),.049,bright)
for side in [-1,1]:
    # Chairs with adjustable head rests, six-point restraint and cable conduit.
    x=-.88;y=1.27*side
    for k in [-1,1]:
        G.box((x,y+k*.296,.079),(2.07,.09,.132),chassis)
        G.box((x-.439,y+k*.332,.788),(.118,.144,1.237),graphite,(0,-.179,0))
        D.rod((x-.49,y+k*.328,.384),(x-.638,y+k*.328,1.568),.046,bright,16)
        G.box((x-.02,y+k*.421,.751),(.641,.101,.125),black)
        G.box((x-.03,y+k*.43,.803),(.555,.117,.074),silicon)
        Q.box((x+.11,y+k*.432,.842),(.19,.06,.017),panel)
        for j in range(5):Q.box((x+.028+j*.034,y+k*.432,.855),(.022,.023,.009),warm if j==0 else thin)
        G.rod((x-.51,y+k*.443,.564),(x-.16,y+k*.443,.215),.063,steel,16)
        D.cable([(x-.543,y+k*.24,1.535),(x-.633,y+k*.257,1.4),(x-.584,y+k*.243,1.11),(x-.51,y+k*.241,.67),(x-.462,y+k*.176,.52)],.021,tool,8)
    G.lathe((x,y,.299),Z,[(-.219,.301),(-.12,.306),(-.098,.25),(.091,.233),(.13,.301)],steel)
    G.box((x,y,.459),(.814,.797,.184),silicon)
    G.box((x-.389,y,.93),(.18,.677,1.034),silicon,(0,-.185,0))
    G.box((x-.492,y,1.021),(.12,.399,.751),graphite,(0,-.185,0))
    for j in range(20):
        D.box((x-.482-.006*j,y,.694+j*.034),(.074,.317,.011),black,(0,-.185,0))
    G.box((x-.509,y,1.545),(.249,.47,.278),silicon,(0,-.136,0))
    for j in (-1,1):G.box((x-.38,y+.242*j,1.529),(.269,.078,.247),graphite,(0,-.204,0))
    label((x-.654,y,1.541),'P R I M A R Y' if side==1 else 'R E L I E F',.038,dim)
    Q.box((x-.591,y,1.259),(.022,.251,.013),warm)
    G.box((.957,y,.507),(1.46,1.122,.991),graphite)
    G.box((.712,y,1.003),(1.274,1.309,.162),chassis,(0,-.101,0))
    G.box((.977,y,1.281),(.36,1.172,.57),graphite,(0,.08,0))
    arrayplate(Q,.742,y,1.292,.991,.445,'FLIGHT  /  07' if side==1 else 'TRAJECTORY', 'dial' if side==1 else 'raster')
    for i in [-1,1]:
        for j in range(3):joint(D,.228,y+i*(.274+.088*j),.871,.032)
        G.rod((.109,y+i*.551,1.025),(.079,y+i*.551,1.217),.021,steel)
        G.box((.057,y+i*.551,1.26),(.098,.114,.136),black,(0,.22,0))
        Q.box((.027,y+i*.551,1.33),(.023,.081,.017),warm)
    pushkeys(Q,.219,y,.922,11,3)
    for j in range(12):
        G.box((.489,y-.45+.081*j,1.099),(.14,.057,.029),black)
        Q.box((.462,y-.45+.081*j,1.124),(.076,.024,.013),rng.choice([thin,black,thin,mint,warm]))
    # Runs of instrument looms below each display.
    for j in range(5):
        pts=[(.3,y-.42+j*.037,.758),(.128,y-.422+j*.037,.693),(.071,y-.4+j*.037,.29),(.104,y-.33+j*.037,.159),(.25,y-.223+j*.037,.077)]
        polyline('Conduit',pts,.013,copper if j==2 else silicon)
    light('Window bounce',(3.5,y,2.571),(-2,y,.61),aqua,119,2.5,'AREA',1.6)
    light('Seat practical',(-2.53,y,3.7),(-.39,y,.7),ice,61.,1.3,'AREA',.67)
    light('Console',(.669,y,1.347),(-1.422,y,.812),aqua,9.,.87,'AREA',.3)
    light('Shoulder softbox',(-1.,4.751*side,2.79),(-.71,1.1*side,.91),ice,58.,2.38,'AREA',.51)
G.box((1.29,0,.507),(.71,1.136,1.014),graphite)
G.box((1.35,0,.925),(1.071,1.337,.209),steel)
G.box((1.298,0,1.395),(.151,1.172,.819),black)
Q.box((1.215,0,1.392),(.014,1.14,.782),panel)
for y in [-.53,.53]:
    G.rod((1.221,y,.974),(1.224,y,1.828),.024,bright)
    D.rod((1.171,y,.974),(1.179,y,1.811),.019,graphite)
for j in range(6):joint(D,.921,(j-2.5)*.129,.931,.037)
# Flush-mounted OLED, physical bezel and indicators on the independent backup bus.
label((1.174,.44,1.67),'I N E R T I A L      /      0 7',.022,dim,None,False)
label((1.174,-.322,1.67),'M A S T E R    C A U T I O N',.014,dim)
for x in (-1,1):
    for z in (-1,1):
        D.rod((1.17,.515*x,1.40+z*.246),(1.199,.515*x,1.40+z*.246),.009,bright,16)
        D.box((1.169,.515*x,1.40+z*.246),(.002,.012,.002),black,(x*.47,0.,0.))
    G.box((1.185,0.,1.40+x*.219),(.037,1.09,.015),chassis)
    G.box((1.185,x*.536,1.4),(.032,.016,.452),graphite)
    Q.box((1.167,.0,1.4+x*.219),(.003,1.026,.0009),thin)
for j in range(8):
    D.box((1.17,.413-j*.116,1.148),(.049,.102,.039),black)
    Q.box((1.144,.413-j*.116,1.146),(.004,.061,.002),thin if j%3 else dim)
for j in range(3):
    relay=material('Switch '+str(j),(.025,.016,.014) if shot in ('bootstrap','post','interrupt') else (1.,.192,.02),.21,.3,.01)
    if shot in ('bootstrap','post','interrupt'):
        relay.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value=(1.,.181,.011,1.)
        watch_time=(CONTACTS[0],FIRST_LOW,FIRST_LIMIT)[j]
        for tm,v7 in ([(0,0)] if shot=='post' else [(0,0),(.18,2.8),(.49+.14*j,1.7),(.58+.14*j,0)] if shot=='bootstrap' else [(0,0),(watch_time,0),(watch_time+.076,2.1),(7+j,1.88),(7.15+j,.04)]):
            kv(emiss(relay),'default_value',v7,1+tm*fps)
    Q.box((1.177,-.201-.091*j,1.71),(.012,.069,.019),relay)
    if damaged:fade(emiss(relay),lambda v:3.5*smooth((v*sec-[1.27,3.71,6.27][j])/.22)+.01,'default_value',128)
# An animated texture in the scene: the camera, glass, aperture and light all
# act on the actual display before compositing. Local playback starts at frame 1.
instrument=material('Nav glass',(.002,.009,.014),.29,.151,2.34,.23)
nodes,link=graph(instrument)
source_file=cache/(f'kepler{fps}' if cabin8 else f'altimeter{fps}')/shot/'0001.jpg'
if not source_file.exists():raise FileNotFoundError('Run Art/Prologue/Telemetry.py and Bootstrap.py first')
movie=loadtex(source_file)
movie.source='SEQUENCE'
plate=nodes('TexImage',{0:nodes('TexCoord').outputs['UV']},image=movie,extension='EXTEND')
plate.image_user.frame_duration=N
plate.image_user.frame_start=1
plate.image_user.use_auto_refresh=True
link(plate.outputs['Color'],instrument.node_tree.nodes.get('Principled BSDF').inputs['Emission Color'])
glass=mesh('Forward avionics and telemeter',[(1.188,.529,1.612),(1.188,.529,1.188),(1.188,-.529,1.188),(1.188,-.529,1.612)],[(0,1,2,3)],[instrument])
uv=glass.data.uv_layers.new(name='Display')
for idx,pair in enumerate([(0,1),(0,0),(1,0),(1,1)]):uv.data[idx].uv=pair
if shot not in ('bootstrap','post','interrupt'):load('Projection')
for j in range(3):light('Upper wash',(-2.89+3.6*j,0,3.771),(0,0,0),ice,72.,3.,'AREA',1.67)
fault=light('Caution gang',(1.071,0,1.793),(-1.5,0,.81),heat,.013,1.51,'AREA',.391)
if damaged:
    lightswitch(fault.data,[(0,1),(1.1,1),(1.21,99),(1.42,3),(3.71,4),(3.88,131),(4.01,12),(6.27,12),(6.5,147),(6.77,17),(9.933,12)])
    for t,g in [(0,4.6),(.63,4.5),(1.7,.7),(5.62,.67),(6.27,.19),(6.31,5.),(6.592,.1)]:
        kv(emiss(cold),'default_value',g,1+fps*t)
G.put('Station',None,.019);D.put('Trim',None,.00094);Q.put('Indicators',None,.00033)
if cabin8:load('HelmInsert')
if shot in ('bootstrap','post','interrupt'):pass
elif damaged:
    camera(lambda t:((-.199+.245*t,.363-.627*t,1.524-.136*t),(1.188,.108-.176*t,1.399),36.3-2.3*t,2.27-3.92*t),30,5.)
    s.view_settings.exposure=-.17
else:
    camera(lambda t:((-5.91+4.83*t,.336-.493*t,2.32-.63*t),(2.51,.09-.211*t,1.4+.327*t),25+1.25*t,2.1-3.01*t),28,3.2)
