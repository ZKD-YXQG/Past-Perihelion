"""Practical lighting, empty stations and cryogenic plant. Set dimensions in metres."""
s.cycles.max_bounces=6;s.cycles.diffuse_bounces=3;s.cycles.glossy_bounces=4
s.view_settings.exposure=-.61
optics(.92,.27,.039)
sky(.82,191,8)
if shot in ('crossing','vault','stasis','flash','pulse','bootstrap','post','interrupt','failure'):
    cabin8=True
else:cabin8=False
steel=alloy('Blued nickel',(.198,.213,.22),.85,.261,3.05,.00055,.46)
porcelain=alloy('Porcelain',(.387,.42,.424),.46,.306,2.6,.00032,.22,.3)
graphite=alloy('Graphite',(.038,.05,.053),.76,.286,3.9,.00062,.73)
chassis=alloy('Titanium',(.237,.262,.28),.74,.25,1.9,.00027,.47)
copper=alloy('Thermal copper',(.31,.116,.046),.81,.286,1.11,.0002)
black=material('Refractory',(.009,.013,.015),.41,.331)
silicon=material('Silicon',(.019,.023,.025),.12,.588)
bright=material('Satin trim',(.483,.534,.529),.83,.19,coat=.51)
floor=alloy('Brushed mineral deck',(.076,.098,.11),.54,.36,4.31,.00027,.27,.22)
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
if cabin8:
    load('PassagePlan');load('CabinKit')
    steel=powder8('Fibre-reinforced phenolic',(.264,.323,.342),177.,.472,.046,.139)
    porcelain=opal
    graphite=cove
    chassis=powder8('Pearl grey satin',(.402,.466,.481),144.,.37,.061,.262)
    bright=material('Bead blasted Ti',(.406,.481,.503),.587,.398)
    black=seal
    copper=bronze
    tool=mango
    floor=powder8('Floor / conductive elastomer',(.12,.16,.17),212.,.647)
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
def lightswitch(D,t):
    for time,ratio in t:kv(D,'energy',ratio,1+(time-(3.06 if shot=='flash' else 0.))*fps)
metal=steel
if shot in ['cryo','officers','cathedral','rupture','bootstrap','genesis','post','interrupt','sentience','disconnect']:pass
elif shot in ['helm','failure']:load('Bridge')
else:
    load('Transit')
    load('Stillwater' if cabin8 else 'Vault')
    if shot=='crossing':concourse()
    if shot in ('crossing','vault'):load('Porter')
    load('CabinDust')
    if cabin8 and selection!='studio':load('Habitat')
