"""CP-171. A retracting poppet opens inside a real bore. The bayonet dogs
pass through the six milled gaps before rotating behind the breech sectors.
Distances are in metres. The equipment datum in Services.json does not move.
"""
# SPDX-License-Identifier: MIT

def arc12(g,a,b,r0,r1,c,half,m,n=24):
    """Closed sector between x=a and x=b. No caps spanning the slot."""
    pts=[];fs=[]
    for i in range(n+1):
        t=c-half+2*half*i/n
        for x,r in ((a,r0),(a,r1),(b,r1),(b,r0)):pts.append((x,r*cos(t),r*sin(t)))
    for i in range(n):
        for k in range(4):
            u=4*i+k;v=4*i+(k+1)%4
            fs.append((u,u+4,v+4,v))
    fs.extend([(0,1,2,3),(4*n+3,4*n+2,4*n+1,4*n)])
    g.geo(pts,fs,m)

def spool10(shop,line):
    group=axis('CP 171 / interlocked dry break',(-91.52,-28.,-13.82),mounts10['frame'])
    group['Stage']='Joint';group['Address']=line['id']
    w=shop.tint
    g,l,t=Parts(),Parts(),Parts()
    brass=w['Brass'];white=w['Ceramic'];rubber=F[6];nickel=w['Nickel'];orange=w['Saffron']
    steel=F[8];ink=w['Cobalt']
    def r(g,a,r,h,width,m,n=112):
        g.ring((a,0,0),X,r,width,h,m,n)
    def at(x,r,a):return (x,r*cos(a),r*sin(a))
    def screw(batch,a,b,rr,th,d=.039):
        sign=1 if b>a else -1
        batch.rod(at(a,rr,th),at(b,rr,th),d*1.43,rubber,16)
        batch.rod(at(b,rr,th),at(b+sign*d*.53,rr,th),d,nickel,6)
        batch.rod(at(b+sign*d*.53,rr,th),at(b+sign*d*.58,rr,th),d*.48,rubber,6)
    # Service valve and a 3.94 m deep, open guide. The bronze wear rings
    # are outside the piston envelope, including at full retraction.
    g.lathe((0,0,0),X,[(-13.65,.563),(-7.108,.563),(-6.74,.844),(-3.27,.844),
        (-3.121,.891),(-2.875,.891),(-2.844,.852),(-2.844,.654),(-2.976,.631),
        (-6.63,.631),(-6.87,.472),(-13.65,.472)],nickel,120,True)
    for u in (-5.674,-5.539,-4.741,-4.604,-3.311,-3.19,-3.07,-2.956):
        r(g,u,.929,.078,.103,brass if u>-4 else ink)
    r(g,-4.116,.899,.77,.064,ink)
    for j in range(12):
        a=j*tau/12
        arc12(g,-4.429,-3.812,.893,.966,a,.164,F[0] if j%3 else orange,10)
        screw(g,-2.923,-2.836,.776,a)
    # Lead-in chamfer, seal counterbore, and a *recessed* blanking face.
    g.lathe((0,0,0),X,[(.032,.852),(.077,.886),(.506,.886),(.556,.963),
        (.687,1.036),(1.518,1.036),(2.147,.834),(2.621,.593),(3.129,.563),(8.52,.563),
        (8.52,.472),(1.064,.472),(.974,.624),(.103,.624),(.032,.704)],nickel,144,True)
    g.rod((.843,0,0),(.912,0,0),.638,rubber,88)
    r(g,.179,.659,.077,.05,brass)
    r(g,.432,.644,.042,.035,rubber)
    for u in (.658,.736,1.637,1.769,2.395,2.552,2.784,3.71,4.004,6.71):
        rr=1.122 if u<1.7 else 1.013 if u<2. else .84 if u<2.55 else .679
        r(g,u,rr,.058,.142,steel if u<1.67 else brass)
    r(g,1.148,1.068,.716,.046,ink)
    for u in np.arange(4.31,6.04,.435):r(g,u,.588,.166,.046,orange,48)
    # The valve housing and both feet are fixed to the bed.
    for u in (-3.539,2.084):
        r(g,u,1.143,.373,.401,F[2])
        g.rod((u,0,-.951),(u,0,-5.931),.348,steel,thick=.601)
        g.rod((u,0,-4.418),(u,3.,-6.),.241,F[2],thick=.319)
        g.box((u,0,-5.938),(.91,1.122,.43),orange)
        for d in (-1,1):r(g,u+.164*d,1.161,.043,.167,steel)
    g.box((-.66,0,-6.096),(13.47,.88,.451),F[0])
    for j in range(24):
        a=tau*j/24
        screw(g,.65,.595,1.022,a,.037)
        screw(g,1.625,1.567,1.069,a,.032)
        if j not in (9,10,11,12):
            arc12(g,.815,1.508,1.064,1.101,a,.103,w['Sea glass'] if j%6==2 else ink,6)
            for k in range(3):arc12(g,.878+k*.078,.909+k*.078,1.093,1.106,a,.088,steel,4)
    # Inner plunger is keyed to the pipe. The two sets of sealing lands stay
    # below the socket bore while the two outer faces stop 64 mm apart.
    l.lathe((0,0,0),X,[(-4.688,.588),(-1.071,.588),(-.904,.734),(-.226,.734),(-.126,.756),
       (-.032,.756),(-.032,.565),(.611,.565),(.688,.518),(.688,.47),(-4.688,.47)],nickel,128,True)
    for a in (.027,.158,.463,.568):r(l,a,.588,.049,.034,rubber)
    for a in (-.891,-.812,-.174,-.089):r(l,a,.782,.051,.068,brass)
    for k in range(9):
        r(l,-1.084-k*.165,.607,.034,.033,brass if k==0 or k==8 else steel)
    # Moving sleeve runs on its own journals. Six cast ears can pass between
    # fixed tabs but cannot be pulled back after a forty-degree locking turn.
    r(t,-.5,.966,.563,.155,ink)
    for u in (-.728,-.283):r(t,u,1.082,.094,.142,nickel)
    r(t,-.506,1.031,.328,.087,orange)
    for j in range(6):
        a=tau*j/6
        arc12(g,.102,.249,.865,1.092,a+.702,.148,steel)
        arc12(g,.102,.202,1.071,1.101,a+.702,.109,ink)
        arc12(t,-.732,.44,1.128,1.243,a,.104,white)
        arc12(t,-.712,-.26,.951,1.213,a,.112,white)
        arc12(t,.308,.439,.932,1.165,a,.104,white)
        arc12(t,-.574,.231,1.239,1.252,a,.054,ink,9)
        arc12(t,-.474,.165,1.248,1.256,a,.022,brass,6)
        for x in (-.6,.304):
            t.rod(at(x,1.238,a),at(x,1.262,a),.048,steel,12)
            t.rod(at(x,1.261,a),at(x,1.276,a),.03,rubber,6)
        for k in range(5):
            z=a+.222+k*.15
            arc12(t,-.638,-.361,1.018,1.064,z,.052,brass if k!=2 else ink,6)
            arc12(t,-.609,-.39,1.062,1.074,z,.021,nickel,4)
            screw(t,-.744,-.78,.922,z,.03)
    # Recessed readback on a machined plinth, lit per independent return.
    phi=.435
    def bezel(x,y,z):return (x,-y*cos(phi)+z*sin(phi),y*sin(phi)+z*cos(phi))
    for y,wid,hgt,depth,mat in [(1.123,.774,.625,.224,ink),(1.249,.72,.554,.053,nickel),
                                 (1.28,.677,.511,.033,steel),(1.301,.594,.387,.018,rubber)]:
        g.box(bezel(1.194,y,0),(wid,depth,hgt),mat,(-phi,0,0))
    for a in (-1,1):
        for b in (-1,1):
            x=1.194+a*.309;z=b*.223
            g.rod(bezel(x,1.28,z),bezel(x,1.31,z),.021,nickel,10)
            g.rod(bezel(x,1.31,z),bezel(x,1.314,z),.011,ink,6)
    for y,z,word,size in [(1.313,-.032,'CP 171',.121),(1.313,-.139,'LOOP   02    /    P',.042)]:
        font('CP-171 / instrument',bezel(1.194,y,z),word,size,white,(pi/2-phi,0,0),group)
    for j in range(6):
        status=material('CP-171 / latch return '+str(j+1),(.121,.933,.607),.19,.217,.0)
        status.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.007,.045,.03,1.)
        status.cycles.emission_sampling='NONE';status['slot']=7
        for f,powr in [(1,0),(1256+3*j,0),(1259+3*j,4.27),(1264+3*j,2.19)]:
            lamp=emiss(status);lamp.default_value=powr
            lamp.keyframe_insert(data_path='default_value',frame=f)
        xx=.977+j*.087
        g.box(bezel(xx,1.312,.114),(.079,.018,.09),ink,(-phi,0,0))
        g.box(bezel(xx,1.327,.114),(.054,.014,.06),status,(-phi,0,0))
    for h in (-1.,1.):
        shop.pipe(g,[V((2.24,-.721,h*.36)),V((2.65,-1.11,h*.411)),V((3.33,-1.11,h*.478)),
                     V((4.01,-.789,h*.33)),V((5.11,-.45,h*.3))],.071,brass,16)
        for j in range(3):
            g.rod((3.689+j*.62,-.14,.313*h),(3.689+j*.62,-.72,.414*h),.076,F[0],12)
    shop.valve(g,(-7.969,0.,0.),X,.549,orange)
    fixed=shop.attach(g,'CP171 / pressure-seat and sensor',group,'MASS',.005,tag=line['id'])
    fixed['From']=line['src'];fixed['To']=line['dst'];fixed['OD m']=line['r']*2;fixed['Shutoff']=True
    plunger=shop.attach(l,'CP171 / transfer stem',group,'MASS',.006)
    collar=shop.attach(t,'CP171 / keyed dogs',group,'MASS',.006)
    for ob in (plunger,collar):
        stroke11(ob,(-1.618,0,0),18.834,20.041)
        ob['Sweep']='CP'
    for f in range(1209,1257):kv(collar,'rotation_euler',(.702*slide11((f-1209)/47),0.,0.),f)
    light('CP-171 / work lamp',(-91.32,-32.46,-11.99),(-91.52,-28.,-13.8),(.794,.918,1.),153.,3.61,'AREA',1.,parent=dock)
    light('CP-171 / warm edge',(-93.27,-27.92,-11.11),(-91.81,-28.,-13.82),(1.,.642,.377),111.,1.73,'AREA',.93,parent=dock)
    light('CP-171 / grazing edge',(-91.89,-28.14,-16.076),(-91.71,-28.,-14.13),(.24,.47,.72),43.,1.82,'AREA',.72,parent=dock)
