"""Practical lighting, empty stations and cryogenic plant. Set dimensions in metres."""
s.cycles.max_bounces=6;s.cycles.diffuse_bounces=3;s.cycles.glossy_bounces=4
s.view_settings.exposure=-.61
optics(.92,.27,.039)
sky(.82,191,8)
steel=alloy('Blued nickel',(.198,.213,.22),.85,.261,3.05,.00055,.46)
porcelain=alloy('Porcelain',(.387,.42,.424),.46,.306,2.6,.00032,.22,.3)
graphite=alloy('Graphite',(.038,.05,.053),.76,.286,3.9,.00062,.73)
chassis=alloy('Titanium',(.237,.262,.28),.74,.25,1.9,.00027,.47)
copper=alloy('Thermal copper',(.31,.116,.046),.81,.286,1.11,.0002)
black=material('Refractory',(.009,.013,.015),.41,.331)
silicon=material('Silicon',(.019,.023,.025),.12,.588)
bright=material('Satin trim',(.483,.534,.529),.83,.19,coat=.51)
floor=alloy('Vitreous enamel',(.076,.098,.11),.71,.183,4.31,.00027,.218,.84)
panel=material('Tinted screen',(.0012,.009,.012),.26,.149,.32,.41)
dim=material('Printed legend',(.475,.557,.562),.34,.376,.114)
mint=material('Aqua ink',(.116,.627,.704),.18,.296,1.673)
thin=material('Phosphor',(.041,.264,.305),.21,.313,.626)
warm=material('Safety light',(1.,.338,.071),.12,.274,4.61)
cold=material('Work light',(.661,.857,.98),.11,.278,6.39)
keylit=material('Status • green',(.22,.983,.593),.12,.243,3.87)
tool=material('Hazard paint',(.44,.164,.048),.33,.371)
lamp=material('Ceramic luminaire',(.714,.854,.891),.06,.37,4.91)
ice=(.621,.815,1.);aqua=(.3,.737,.871);heat=(1.,.381,.15)
def label(p,text,size,mat=dim,parent=None,mid=True):
    return font(text[:9],p,text,size,mat,(pi/2,0,-pi/2),parent,mid)
def arrayplate(B,x,y,z,w,h,txt,mode,parent=None,accent=None):
    """Inset glass backed by a metal bezel. Front is -X."""
    mark=accent or mint
    B.box((x+.021,y,z),(.042,w+.059,h+.059),chassis)
    B.box((x-.003,y,z),(.011,w+.026,h+.026),black)
    B.box((x-.009,y,z),(.004,w,h),panel)
    for side in [-1,1]:
        for other in [-1,1]:
            k=y+side*(w*.5+.021);l=z+other*(h*.5+.021)
            B.rod((x-.005,k,l),(x-.001,k,l),.0039,black,8)
        B.box((x-.012,y,z+side*.386*h),(.0004,w*.94,h*.0026),thin)
    label((x-.013,y+.439*w,z+.445*h),txt,h*.068,mark,parent,False)
    label((x-.013,y+.44*w,z-.441*h),'MCS         •        14     /    24      TRIM    +  0.045',h*.037,thin,parent,False)
    if mode=='dial':
        for j in range(4):B.ring((x-.012,y+w*.19,z),X,(j+1)*.076*h,h*.0031,.00061,thin,72)
        B.ring((x-.0122,y+w*.19,z),X,.159*h,h*.004,.00092,mark,72)
        for j in range(64):
            r=.326*h
            a=j*pi/32
            B.box((x-.0125,y+w*.19+cos(a)*r,z+sin(a)*r),(.0007,h*(.045 if j%8==0 else .014),.004*h),mark if not j%4 else dim,(a,0,0))
        for i in range(5):
            r=.066*h*i
            t=rng.uniform(-3.1,3.1)
            B.box((x-.013,y+w*.19+cos(t)*r,z+r*sin(t)),(.0008,.017*h,.017*h),mark)
        B.box((x-.013,y+w*.19,z),(.0003,.687*h,.0019*h),thin)
        B.box((x-.013,y+w*.19,z),(.0003,.0019*h,.687*h),thin)
    elif mode=='wave':
        for j in range(5):
            B.box((x-.012,y+.187*w,z+(.23-.115*j)*h),(.0003,.53*w,.0024*h),thin)
        q=[]
        for j in range(138):
            a=j/137;v=(a*2.2)%1
            shift=.281*exp(-((v-.53)/.027)**2)-.139*exp(-((v-.58)/.034)**2)+.053*exp(-((v-.37)/.055)**2)+.061*exp(-((v-.76)/.089)**2)
            q.append((x-.013,y+w*(.45-.52*a),z+h*shift))
        polyline('EKG',q,h*.004,mark,parent)
    elif mode=='raster':
        for i in range(4):
            for j in range(29):
                v=rng.random()*.078
                B.box((x-.012,y+w*(.42-j*.018),z+h*(.27-i*.177+v*.5)),(.0005,w*.011,v*h),mark if i==0 else thin)
    for j in range(18):
        z0=z+h*(.304-.036*j)
        B.box((x-.012,y-.264*w,z0),(.0003,.31*w,.0019*h),thin)
        B.box((x-.013,y-.16*w,z0+.005*h),(.00034,w*rng.uniform(.026,.091),.006*h),thin if j%4 else mark)
        for k in range(4):
            B.box((x-.013,y-(.26+.044*k)*w,z0+.005*h),(.00047,.021*w,h*(.016 if k==1 else .007)),mark if (j+k)%7==1 else thin)
def pushkeys(G,x,y,z,m=6,n=4,spacing=.035):
    for j in range(n):
        for k in range(m):
            a=y+(k-.5*(m-1))*spacing;b=z-.85*j*spacing
            G.box((x,a,b),(.017,spacing*.84,spacing*.672),silicon if j!=n-1 else chassis)
            G.box((x-.0097,a,b+.133*spacing),(.0014,spacing*.477,spacing*.091),rng.choice([dim,thin,dim,dim,mint,warm if j==1 else thin]))
def joint(B,x,y,z,rad=.035):
    B.rod((x,y,z),(x-.037,y,z),rad,chassis,24)
    B.rod((x-.031,y,z),(x-.061,y,z),rad*.86,black,24)
    B.ring((x-.061,y,z),X,rad*.76,.0017,.0018,dim,24)
    B.box((x-.062,y,z+rad*.614),(.0021,.0033,rad*.35),mint)
def doorway(x,inner=1.29):
    G=Parts()
    for j,(dx,r,w,d,m) in enumerate([(.072,.345,.275,.49,black),(-.12,.272,.196,.174,porcelain),(-.231,.127,.125,.111,graphite),(-.281,.253,.032,.036,bright),(-.298,.035,.024,.027,cold)]):
        G.ring((x+dx,0,inner+.05),X,inner+r,w,d,m,112)
    for j in range(56):
        a=tau*j/56
        G.rod((x-.257,(inner+.2)*cos(a),inner+.05+(inner+.2)*sin(a)),(x-.217,(inner+.2)*cos(a),inner+.05+(inner+.2)*sin(a)),.0141,steel,8)
    G.put('Bulkhead • collar',None,.004)
def lightswitch(D,t):
    for time,ratio in t:kv(D,'energy',ratio,1+time*fps)
def concourse():
    G=Parts();D=Parts();T=Parts()
    for i in range(-2,17):
        x=i*1.81
        G.box((x,0,-.081),(1.796,4.48,.155),graphite)
        G.box((x,0,3.37),(1.797,4.52,.227),black)
        for side in [-1,1]:
            k=side*1.97
            G.box((x,k,1.633),(1.807,.371,3.36),graphite)
            G.box((x,side*1.769,1.587),(1.734,.083,2.197),porcelain)
            G.box((x,side*1.705,.272),(1.698,.198,.446),steel)
            G.box((x,side*1.689,2.862),(1.716,.24,.337),chassis)
            G.box((x,side*1.574,3.049),(1.767,.24,.497),porcelain,(side*.7,0,0))
            G.box((x,side*1.487,.198),(1.777,.365,.076),black)
            G.box((x,side*1.592,.137),(1.774,.057,.036),cold if i%3 else metal)
            for j in range(3):
                G.box((x,side*(.234+j*.509),-.027),(1.792,.499,.061),floor)
            G.box((x,side*1.586,-.032),(1.792,.146,.08),bright)
            G.box((x,side*1.009,3.244),(1.747,.802,.133),porcelain)
            G.box((x,side*.497,3.216),(1.792,.173,.16),graphite)
            G.box((x,side*.436,3.129),(1.67,.049,.026),cold if i%4!=2 else chassis)
            G.box((x,side*.246,3.24),(1.751,.313,.182),steel)
            for j in [-1,1]:
                D.box((x+j*.626,side*1.715,1.614),(.006,.034,2.038),chassis)
                for h in (.63,1.56,2.6):
                    D.rod((x+j*.561,side*1.717,h),(x+j*.561,side*1.746,h),.013,graphite,8)
            for j in range(25):
                D.box((x+(j-12)*.053,k*.786,2.858),(.031,.052,.166),black,(0,-.31,0))
            D.box((x-.774,side*1.678,1.651),(.159,.159,2.988),graphite)
            D.box((x-.774,side*1.588,1.894),(.049,.024,1.636),lamp if i%3==0 else steel)
            T.rod((x-.908,side*1.528,.916),(x+.908,side*1.528,.916),.027,bright,24)
            T.rod((x,side*1.536,.92),(x,side*1.776,.92),.032,chassis,16)
            T.box((x+.459,side*1.706,1.46),(.202,.073,.421),steel)
            T.box((x+.459,side*1.656,1.516),(.162,.044,.236),panel)
            for j in range(5):T.box((x+.459,side*1.627,1.61-.023*j),(.131,.014,.013),thin if j else warm)
            if not i%4:
                font('Sector',(x-.21,side*1.707,1.68),'%02d'%(i+12),.456,graphite,(pi/2,0,0 if side>0 else pi))
                font('Wing',(x-.21,side*1.704,1.39),'S E C T O R    /    C R Y O',.065,graphite,(pi/2,0,0 if side>0 else pi))
        if i%2==0:
            light('Baffle',(x,0,3.065),(x-.3,0,0),ice,43.,1.94,'AREA',.824)
            light('Side strips',(x,1.56,1.921),(x,-1.6,.73),aqua,18.,.36,'AREA',1.59)
    for x in (6.45,15.53,24.53):doorway(x,1.28)
    G.box((31,0,1.776),(.29,4.2,3.51),graphite)
    G.put('Ceramic gallery',None,.012);D.put('Pressure rim',None,.0024);T.put('Lift interlocks',None,.0024)
    label((30.81,0,1.515),'07',1.23,dim)
    light('Amber hold',(25,0,2.46),(29,0,1.23),heat,286.,2.3)
    camera(lambda t:((.2+17.09*t,-.36+.51*t,1.19+.48*t),(12+16*t,.23-.44*t,1.54),21.+3*t,-2.1+2.74*t),24)
metal=steel
if shot=='crossing':concourse()
elif shot in ['helm','failure']:load('Bridge')
else:load('Vault')
