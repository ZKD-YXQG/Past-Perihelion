"""Formed outer skin for Asteria. Runs inside Ark.py. Dimensions here in m.
Frames 19–25 are independently editable in Asteria.blend. Keep the coolant
burst panel, the breakaway port tips and the survival lock accessible.
"""
# SPDX-License-Identifier: MIT

def install_mantle8():
    global name,stage
    stage='common'
    def metric(p):return 100*V(p)
    def link(a,b,w,h,m,c=.0):beam(metric(a),metric(b),100*w,100*h,m,100*c)
    def hose(a,b,r,m,n=8):pipe(metric(a),metric(b),r*100,m,n)
    def billet(p,d,m,b=0,rot=None):box(metric(p),metric(d),m,b*100,rot)
    def form(a,b,m):
        join([metric(q) for q in a],[metric(q) for q in b],m)
    def skin(a,b,offset,slot):
        v=V(offset)
        form([V(a[0]),V(a[1]),V(b[1]),V(b[0])],
             [V(a[0])+v,V(a[1])+v,V(b[1])+v,V(b[0])+v],slot)
    def blend(stations,x):
        for a,b in zip(stations,stations[1:]):
            if x<=b[0]:
                f=max(0.,(x-a[0])/(b[0]-a[0]))
                return [p+f*(q-p) for p,q in zip(a,b)]
        return list(stations[-1])

    # Fold the cooling shroud over each copper throat. The scallops follow
    # the exit radius, so even the narrowest pairs keep a gimbal clearance.
    # Aft-facing negative space around the blades preserves the thrust vector.
    for index,(x,y,z,r) in enumerate(ENGINES):
        name='19 vector %02d • bifurcated jacket'%(index+1)
        def radial(dx,rho,t):
            return V((x+dx,y+r*rho*cos(t),z+r*rho*sin(t)))
        n=16 if index<4 else 12
        # Sacrificial lip and annular seat. Shallow layer transitions avoid
        # an open seam between the thin nozzle and the floating vane shoes.
        tube([(100*(x+q),r*h*100) for q,h in
              [(1.8,1.035),(3.87,1.087),(7.81,1.065),(11.96,1.021),(19.,1.076),(24.5,1.133),
               (36.1,1.145),(41.,1.126),(47.,.916)]],100*y,100*z,2,48)
        for j in range(n):
            a=tau*j/n; span=tau/n
            A=a+span*.045;B=a+span*.949
            def petal(t,u,w,dr=.0,taper=.0):
                t=A+(B-A)*t
                f=.5+.5*cos(t*n)
                return radial(u+(2.3*f if u<5. else 0.),w+dr,t+taper*span)
            for low,high,r0,r1,outer,col in [
                    (3.67,11.2,1.09,1.058,.04,8 if j%4 else 1),
                    (11.62,24.34,1.057,1.127,.042,2 if j%4 else 8),
                    (24.86,36.,1.129,1.15,.027,1 if j%4 else 3),
                    (36.3,43.,1.143,1.081,.033,8)]:
                if low>24. and j%4==2:continue
                def arc(c,h,d):
                    return [petal(k,c,h,d,.104*(c/40.)) for k in (0,.5,1)]
                def plate(c,h):return arc(c,h,-.026)+arc(c,h,outer)[::-1]
                form(plate(low,r0),plate(high,r1),col)
            if j%2==0:
                for u in (-.07,.07):
                    aa=a+span*(.5+u)
                    hose(radial(5.81,1.121,aa),radial(11.2,1.106,aa),.137,8,7)
                    hose(radial(11.2,1.106,aa),radial(24.08,1.168,aa+.008),.138,3 if u<0 else 0,7)
            else:
                p=radial(11.11,1.055,a+.5*span)
                q=radial(24.05,1.142,a+.5*span)
                link(p,q,.34,.38,6,.051)
                if j%4==1:
                    link(radial(12.1,1.117,a+.5*span),radial(14.17,1.128,a+.5*span),.168,.13,10)
    # Broad split nacelles blend into the under-wing collector. Keep the port
    # tool access around the third socket open when the torch is moving.
    shoulder=[(-224.,50.2,10.2,15.4,1.9),(-215.,57.4,11.4,18.6,2.3),
              (-205.,59.65,12.6,21.15,2.92),(-192.,59.8,11.6,22.43,3.18),
              (-177.,56.81,8.38,22.9,3.44),(-161.,51.28,6.57,20.7,3.14),
              (-146.,47.83,5.16,18.94,2.54),(-134.,42.37,4.12,15.97,1.78)]
    for side in (-1,1):
        name='20 nacelle • glazed return collector'
        def profile(q):
            x,y,z,h,lip=q
            return [V((x,side*v,k)) for v,k in [
                (y-18.9,z+h*.63),(y-8.7,z+h),(y-4.4,z+h*.963),
                (y-.72,z+h*.693),(y+lip*.33,z+h*.392),
                (y+lip*.56,z-h*.251),(y-.42,z-h*.577),(y-5.64,z-h*.91),
                (y-14.,z-h),(y-20.,z-h*.7)]]
        for i,(a,b) in enumerate(zip(shoulder,shoulder[1:])):
            A,B=profile(a),profile(b)
            form(A,B,2)
            for j in [0,1,2,3,4,5,6,7]:
                def point(t,q):return A[j].lerp(B[j],t).lerp(A[j+1].lerp(B[j+1],t),q)
                normal=(A[j+1]-A[j]).cross(B[j]-A[j]).normalized()*side
                if normal.dot(point(.5,.5)-V((a[0],0,a[2])))<0:normal.negate()
                def strip(l,r,f,g,th,c):
                    skin((point(l,f),point(l,g)),(point(r,f),point(r,g)),normal*th,c)
                if j==4:
                    strip(.006,.994,.04,.96,.21,6)
                    strip(.017,.983,.108,.816,.226,2)
                    if i in (0,1,6):
                        for v in range(6):
                            lo=.046+.154*v
                            strip(lo,lo+.088,.17,.77,.36,8)
                    else:
                        strip(.018,.982,.191,.31,.319,5)
                        strip(.083,.75,.23,.278,.377,7 if i!=3 else 10)
                else:
                    paint=1 if j in (1,2,3,6) else 8 if j in (0,5) else 0
                    if j in (5,6) and i in (0,1):paint=2
                    for p in range(2):
                        l,r=.5*p+.005,.5*p+.495
                        strip(l,r,.012,.988,.416,paint)
                    if j==3:
                        strip(.011,.989,.684,.883,.434,3 if i in (0,5) else 2)
                    elif j==2 and i in (2,4,5):
                        strip(.06,.956,.26,.76,.455,6)
                        for k in range(8):
                            q=.1+.103*k
                            strip(q,q+.073,.28,.73,.554,8)
        for t,slot,r in ((.29,3,.273),(.67,8,.32)):
            pts=[p[6].lerp(p[7],t)+V((0,.417*side,-.471)) for p in map(profile,shoulder)]
            path(list(map(metric,pts)),100*r,slot)
        # Machined bearing for the K-12 loop. A proper recessed well remains
        # on mobile where the close-up rotor is not drawn.
        name='20 nacelle • K-12 return seat'
        f=V((-179.44,side*59.9,8.61))
        normal=V((.296,side,0.)).normalized()
        for h,mid,r,m in ((-4.93,.38,6.72,2),(.38,.641,6.3,1),(.64,.81,5.83,6)):
            hose(f+normal*h,f+normal*mid,r,m,40)
        for i in range(14):
            a=tau*i/14
            tangent=V((normal.y,-normal.x,0.))
            p=f+6.38*(tangent*cos(a)+V((0,0,sin(a))))
            hose(p,p+normal*.586,.213,8 if i%2 else 3,6)
        for i in range(9):
            x,q,z,h,g=blend(shoulder,-168.+3.94*i)
            yy=side*(q+.56*g)
            p=V((x,yy,z-1.1));v=V((.91,side*-.346,0.))
            link(p-v*1.59,p+v*1.59,.79,5.81,6,.123)
            for k in range(4):
                a=p+V((.149,.38*side,1.91-k*1.18))
                link(a-v*1.54,a+v*1.54,.33,.288,8 if i!=6 else 3,.045)
    # Independent dorsal saddle. The blade rises over the reactor, falls
    # gently over the ward, then lifts into the bridge. Expansion slots and
    # the two recessed inlets follow the local tangent of the pressure hull.
    crown=[(-222.,15.,24.),(-212.,27.,33.),(-199.,30.3,40.6),
           (-178.,29.3,47.65),(-161.,28.2,50.8),(-145.,26.1,52.1),
           (-132.,23.3,52.36),(-116.,22.5,51.2),(-87.,21.48,48.3),
           (-61.,20.19,44.867),(-26.,19.87,42.32),(21.,19.09,41.57),
           (67.,18.97,42.88),(92.,16.81,43.36),(104.,15.9,42.16),
           (121.,13.67,39.3),(135.,10.81,35.8),(143.,8.4,34.5)]
    for side in (-1,1):
        name='21 spine • coolant duct and high gain receiver'
        def dorsal(x):
            x,w,h=blend(crown,x)
            return [V((x,side*y,z)) for y,z in [
                (0.,h-4.4),(.29*w,h-4.4),(.42*w,h-.45),(.56*w,h),
                (.74*w,h-1.33),(.9*w,h-4.29),(.996*w,h-8.41),
                (w*.98,h-12.86),(.73*w,h-20.),(0.,h-20.)]]
        for i,(a,b) in enumerate(zip(crown,crown[1:])):
            A,B=dorsal(a[0]),dorsal(b[0])
            form(A,B,2)
            for j in range(7):
                def point(t,v):return A[j].lerp(B[j],t).lerp(A[j+1].lerp(B[j+1],t),v)
                normal=(A[j+1]-A[j]).cross(B[j]-A[j]).normalized()*side
                if normal.dot(point(.5,.5)-V((a[0],0,13.)))<0:normal.negate()
                def strip(u,v,l,h,d,m):
                    skin((point(u,l),point(u,h)),(point(v,l),point(v,h)),normal*d,m)
                if j==0:
                    strip(.003,.997,.026,.982,.18,6)
                    for k in range(5):
                        t=.02+k*.196
                        strip(t,t+.092,.04,.94,.453,8 if i%4!=0 else 0)
                elif j in (1,2,3,4,5,6):
                    col=8 if j in (1,6) else 1
                    if j==5 and 2<=i<=8:col=6
                    elif i in (2,8,14) and j>=2:col=2
                    m=max(1,round((b[0]-a[0])/10.))
                    for k in range(m):
                        u=(k+.004)/m;v=(k+.996)/m
                        strip(u,v,.008,.993,.339,col)
                    if j==3 and i<15:
                        strip(.01,.99,.18,.384,.374,3 if 4<=i<=6 else 2)
                        strip(.016,.984,.742,.778,.391,8)
                    if j==5 and 2<=i<=8:
                        for k in range(7):
                            t=.03+k*.136
                            strip(t,t+.056,.068,.886,.564,8 if k!=1 else 3)
                    elif j==4 and i in (3,4,5,9,13,14):
                        strip(.11,.87,.19,.793,.378,2)
                        strip(.146,.84,.277,.686,.405,5)
                        for k in range(5):
                            t=.2+.123*k
                            strip(t,t+.082,.412,.499,.483,7 if i<9 else 10)
                    if j==2 and i in (7,10,11,12):
                        strip(.09,.5,.231,.436,.443,2)
                        strip(.56,.92,.231,.436,.443,8)
            if i in (5,10,13):
                for t in (.21,.61):
                    p=A[3].lerp(B[3],t)
                    link(p,p+V((-1.84,0.,1.29)),.68,.881,2,.11)
                    link(p+V((-1.84,0.,1.29)),p+V((.41,0.,1.18)),.44,.34,8,.061)
                    link(p+V((-1.77,0.,1.49)),p+V((-1.11,0.,1.48)),.23,.14,4)
    # Two uninterrupted pressure vaults per side, divided at the survival
    # blister. Covers slide into the dark channels above and below each door.
    for side in (-1,1):
        for bank,(centres,left,right) in enumerate(((WATER_BAYS[:3],-86.85,-15.81),(WATER_BAYS[3:],33.55,83.62))):
            name='22 water gallery • butterfly doors'
            stage='common'
            section=[(left,41.54,10.3),(left+3.67,44.32,12.56),
                     (left+10.52,46.63,13.02),(right-10.47,46.93,13.06),
                     (right-3.14,44.83,11.83),(right,41.4,8.56)]
            def vault(t):
                x,y,h=blend(section,t)
                return [V((x,side*v,z)) for v,z in [
                    (37.6,14.81),(y-3.31,h+.61),(y-.58,h-.94),
                    (y+.66,h*.56),(y+.83,h*.19),(y+.82,-h*.17),
                    (y+.49,-h*.57),(y-.73,-h+.58),(y-4.46,-h-1.41),
                    (37.6,-14.4),(36.41,7.9)]]
            breaks=sorted({i[0] for i in section}|{round(c+t,3) for c in centres for t in (-8.7,-6.81,6.79,8.46)})
            for start,end in zip(breaks,breaks[1:]):
                A,B=vault(start),vault(end)
                form(A,B,2)
                m=min(abs(.5*(start+end)-c) for c in centres)
                for j in (0,1,2,3,4,5,6,7):
                    def point(t,v):return A[j].lerp(B[j],t).lerp(A[j+1].lerp(B[j+1],t),v)
                    normal=(A[j+1]-A[j]).cross(B[j]-A[j]).normalized()*side
                    if normal.dot(point(.5,.5)-V((start,31*side,0.)))<0:normal.negate()
                    def strip(x0,x1,v0,v1,h,c):
                        skin((point(x0,v0),point(x0,v1)),(point(x1,v0),point(x1,v1)),normal*h,c)
                    gap=min(.083,.062/(end-start))
                    slot=1 if j in (1,2,3,5,6) else 8
                    if m>8.69:slot=2 if j!=4 else 6
                    elif m>6.8:slot=8 if j not in (1,7) else 3
                    if j==4:slot=6
                    if j==7:slot=2
                    strip(gap,1-gap,.012,.983,.29,slot)
                    if j==4:
                        if m<6.8:
                            strip(.011,.989,.111,.871,.329,0)
                            strip(.029,.971,.19,.52,.399,5)
                            strip(.138,.72,.38,.437,.451,10 if bank else 7)
                        elif m>8.7:
                            for k in range(5):
                                strip(.13,.87,.081+k*.18,.15+k*.18,.448,8)
                    elif j==2:
                        strip(.011,.989,.161,.421,.34,2 if m<6.8 else 8)
                        if m<6.8 and end-start>3.:
                            for k in range(5):
                                u=.071+.18*k
                                strip(u,u+.137,.21,.371,.438,5)
                                strip(u+.03,u+.116,.312,.357,.476,7 if k in (0,4) else 8)
                    elif j==6 and end-start>2.91 and m<6.8:
                        strip(.045,.955,.139,.817,.339,6)
                        for k in range(9):
                            u=.073+.095*k
                            strip(u,u+.054,.215,.785,.503,8 if k!=0 else 3)
                    if j==3 and m>6.8 and m<8.7:
                        strip(.184,.816,.32,.728,.462,2)
                        strip(.324,.644,.39,.56,.513,10)
            for c in centres:
                x,y,h=blend(section,c)
                for u in (-.37,.37):
                    link((c+u,side*(y+1.076),-1.9),(c+u,side*(y+1.066),1.87),.29,.31,8,.041)
                    link((c+u,side*(y+1.211),-.58),(c+u,side*(y+1.211),.58),.18,.144,3)
        stage='common'
        name='22 gallery • unbroken lower longeron'
        for a,b in ((-85.6,-15.7),(33.7,85.52)):
            p=(a,side*40.25,-13.09);q=(b,side*40.25,-13.02)
            link(p,q,1.95,1.22,8,.223)
            for j in range(7):
                v=V(p).lerp(V(q),(j+.5)/7)
                billet(v+V((0,.716*side,.14)),((b-a)*.137,.49,.68),2,.086)
                billet(v+V((0,1.01*side,.19)),(1.97,.143,.16),7 if j in (0,6) else 8)
    # Forward deep-space ranging assembly. The step in the long visor is
    # an actual recessed instrument slot between two different skin depths.
    visor=[(95.,39.72,3.27,5.06),(103.,42.14,4.16,6.36),
           (116.,44.58,5.18,8.69),(133.,46.52,6.8,10.67),
           (149.,47.1,6.92,10.78),(168.,46.87,6.04,10.22),
           (188.,45.41,4.44,9.75),(204.,43.4,2.71,8.66),
           (220.,39.58,-.126,7.92),(234.,33.08,-3.45,6.84),
           (244.,27.71,-6.27,5.92),(250.,21.09,-7.91,4.62),
           (252.,12.19,-8.64,3.21)]
    for side in (-1,1):
        name='23 stem • long baseline interferometer'
        def line8(q):
            x,w,z,h=q
            return [V((x,side*y,t)) for y,t in [
                (w-10.16,z+h*1.32),(w-4.11,z+h),(w-.46,z+h*.58),
                (w+.421,z+h*.343),(w,z+h*.223),(w-.064,z-h*.197),
                (w+.42,z-h*.338),(w-1.,z-h*.648),
                (w-5.73,z-h),(w-11.46,z-h*1.18)]]
        for i,(a,b) in enumerate(zip(visor,visor[1:])):
            A,B=line8(a),line8(b)
            form(A,B,6)
            for j in range(len(A)-1):
                def point(t,v):return A[j].lerp(B[j],t).lerp(A[j+1].lerp(B[j+1],t),v)
                N=(A[j+1]-A[j]).cross(B[j]-A[j]).normalized()*side
                if N.dot(point(.5,.5)-V((a[0],0.,a[2])))<0:N.negate()
                def strip(u,v,c,d,h,slot):skin((point(u,c),point(u,d)),(point(v,c),point(v,d)),N*h,slot)
                if j==4:
                    count=max(round((b[0]-a[0])/2.87),1)
                    strip(.001,.999,.001,.999,.189,0)
                    for k in range(count):
                        u=(k+.027)/count;v=(k+.971)/count
                        strip(u,v,.048,.964,.283,5)
                        if (k+i)%4 in (0,1) and i<10:
                            strip(u+.021*(v-u),v-.013*(v-u),.541,.617,.344,7 if i!=4 else 10)
                    continue
                slot=2 if j in (2,3,5) else 1 if j in (0,1,6) else 8
                if i in (1,10):slot=8 if j in (2,6) else 2
                if j==6 and i in (3,8):slot=3
                for k in range(2):
                    strip(k*.5+.004,(k+1)*.5-.004,.007,.993,.44 if j not in (3,5) else .28,slot)
                if j==3:
                    strip(.009,.991,.313,.709,.342,3 if i in (2,7,9) else 8)
                    strip(.163,.787,.421,.537,.371,7 if i in (2,9) else 6)
                if j==1 and i in (1,2,3,6,8,9):
                    strip(.09,.89,.186,.82,.479,2)
                    for v in range(8):
                        t=.13+.09*v
                        strip(t,t+.042,.244,.785,.597,8)
                if j==6 and i in (2,5,7):
                    strip(.047,.969,.49,.581,.543,2)
                    strip(.52,.716,.516,.565,.574,10)
    # Wide-root architecture for the swept thermal foils. Feed tubes run up
    # inside a load box that ends before the first disconnect, on both sides.
    for side in (-1,1):
        name='24 ash • heat pump pylons'
        for lane,x in enumerate(SHOES):
            def blade(p):
                y,w,h,offset,depth=p
                return [(x+offset+a,side*y,h+b) for a,b in
                       ((-w*.94,-depth*.74),(-w*.63,-depth),(w*.71,-depth),(w,-depth*.47),
                        (w*.91,depth*.51),(w*.56,depth),(-w*.66,depth),(-w,depth*.43))]
            arc=[(27.,9.2,25.63,4.,7.48),(34.,9.39,23.18,3.15,6.66),
                 (39.2,9.17,21.64,1.49,4.92),(43.71,8.33,22.,-.37,2.68),
                 (47.14,6.57,23.24,-2.38,1.15)]
            for j,(a,b) in enumerate(zip(arc,arc[1:])):
                A,B=blade(a),blade(b)
                form(A,B,2 if j!=2 else 8)
                for k in (1,4,5,6):
                    q=lambda i,t:V(i[k]).lerp(V(i[k+1]),t)
                    skin((q(A,.02),q(A,.98)),(q(B,.02),q(B,.98)),(0,0,.312 if k!=1 else -.249),1 if k!=5 else 8 if j!=2 else 3)
                if j in (1,2):
                    for t in range(5):
                        w=.071+.19*t
                        skin((q(A,w),q(A,w+.091)),(q(B,w),q(B,w+.091)),(-.351,0,.449),0)
            for d in (-1,1):
                start=V((x+d*6.09+3.,side*35.,29.37))
                at=V((x+d*6.09,side*40.61,26.2))
                end=V((x+d*5.03-2.,side*46.21,23.33+3.6*math.tan(LEAF_PITCH[lane])))
                hose(start,at,.391,3,10);hose(at,end,.391,8,10)
                hose(start.lerp(at,.7),start.lerp(at,.862),.494,2,10)
    # Tension bridges cover the gap between the water gallery and radar deck.
    # Their two service passages are entirely outside the inhabited crossover.
    for side in (-1,1):
        name='26 transit • hinge cassette'
        rail=[(81.,39.6,10.),(85.,42.86,11.62),(89.8,44.43,13.24),
              (94.,44.61,13.67),(98.,44.21,13.39),(104.,43.8,11.92),
              (109.65,42.91,11.13)]
        def knuckle(xs):
            x,w,h=xs
            return [V((x,side*y,z)) for y,z in [
                   (34.,h),(w-2.1,h+.39),(w+.22,h-3.1),(w,-h+4.76),
                   (w-2.32,-h+.142),(32.42,-h+1.28)]]
        for j,(a,b) in enumerate(zip(rail,rail[1:])):
            A,B=knuckle(a),knuckle(b)
            form(A,B,2)
            for l in (1,2,3):
                def uv(u,v):return A[l].lerp(B[l],u).lerp(A[l+1].lerp(B[l+1],u),v)
                n=(A[l+1]-A[l]).cross(B[l]-A[l]).normalized()*side
                if n.y*side<0:n.negate()
                def lid(f,g,c,d,h,m):
                    skin((uv(f,c),uv(f,d)),(uv(g,c),uv(g,d)),n*h,m)
                lid(.008,.992,.026,.977,.27,8 if l==2 else 1)
                if l==2:
                    lid(.066,.93,.14,.842,.41,6)
                    for k in range(8):
                        t=.17+.083*k
                        lid(.094,.894,t,t+.047,.64,2 if not k%2 else 8)
                    lid(.108,.869,.076,.122,.48,3 if j!=2 else 10)
                if l==3:lid(.02,.98,.17,.52,.377,8 if j not in (2,3) else 3)
        for i in (-1.,1.):
            n=V((0.,side,0.))
            origin=V((92.4,side*44.09,1.7+i*4.79))
            for dz,r,m in ((0.,2.14,2),(.53,1.96,8),(.83,1.71,6),(.94,1.41,0)):
                hose(origin+dz*n,origin+(dz+.69)*n,r,m,20)
            for j in range(6):
                a=tau*j/6
                q=origin+V((1.18*cos(a),0.,1.18*sin(a)))
                hose(q+1.38*n,q+1.772*n,.15,3 if j==1 else 8)
    # Telescoping lifeboat recess. The detachable vestibule and its shutters
    # shear away with the collar. The accessible hull remains cut at the sill.
    for side in (-1,1):
        stage='flight' if side<0 else 'common'
        name='27 lock • powered shutters'
        n=V((0.,side,0.))
        for x0,x1 in ((-16.77,-10.36),(-10.3,1.82),(1.91,20.33),(20.46,27.66),(27.74,34.38)):
            def half(x):
                y=44.84-.013*(x-9.22)**2
                return [V((x,side*b,z)) for b,z in [
                    (34.33,13.26),(39.87,9.81),(y+3.1,7.48),(y+4.61,5.9),
                    (y+4.88,-2.16),(y+4.14,-5.83),(y+.31,-10.22),(37.26,-12.64),(32.,-7.4)]]
            A,B=half(x0),half(x1)
            form(A,B,2)
            for j in range(2,7):
                def point(t,v):return A[j].lerp(B[j],t).lerp(A[j+1].lerp(B[j+1],t),v)
                normal=(A[j+1]-A[j]).cross(B[j]-A[j]).normalized()*side
                if normal.y*side<0.:normal.negate()
                def skin8(t,u,l,h,d,m):skin((point(t,l),point(t,h)),(point(u,l),point(u,h)),normal*d,m)
                skin8(.012,.988,.011,.989,.31,1 if j in (2,5) else 8 if j==3 else 0)
                if j==3:
                    if x0<0 or x0>=20.:
                        skin8(.063,.934,.088,.936,.391,2)
                        skin8(.109,.871,.199,.517,.438,5)
                        for k in range(4):
                            t=.119+.19*k
                            skin8(t,t+.149,.312,.437,.491,7 if k%3 else 10)
                        for k in range(7):
                            t=.166+.096*k
                            skin8(t,t+.039,.641,.84,.55,8)
                    else:
                        for u in (.093,.837):
                            skin8(u,u+.054,.11,.953,.736,2)
                            skin8(u+.014,u+.041,.52,.671,.793,10)
                if j==4:
                    skin8(.031,.969,.371,.56,.61,3)
                    if x1<4. or x0>19.:
                        for k in range(5):
                            u=.12+.169*k
                            skin8(u,u+.046,.141,.818,.767,8)
        p=V((12.21,side*49.48,3.22))
        if side>0:
            hose(p-4.*n,p+2.18*n,4.19,2,28)
            for h,r,m in ((1.41,3.91,8),(2.01,3.11,1),(2.54,2.31,0)):
                hose(p+h*n,p+(h+.83)*n,r,m,28)
        else:
            # Ring sections descend onto the actual 11 docking tube.
            for h,r,m in ((-1.21,4.54,2),(-.45,4.37,8),(.06,4.06,1),(.29,3.63,0),(.863,3.48,3),(1.21,3.41,8),(1.65,2.77,6)):
                hose(p+h*n,p+(h+.544)*n,r,m,32)
            for j in range(12):
                a=tau*j/12
                d=V((cos(a),0,sin(a)))
                hose(p+3.96*d,p+2.67*d+1.91*n,.207,8 if j%3 else 3)
                link(p+2.51*d+1.81*n,p+2.27*d+7.74*n,.263,.172,0,.044)
                if j%3==0:hose(p+2.33*d+6.77*n,p+2.39*d+7.34*n,.149,10)
    stage='common'

    # Keel hardpoints are part of the spacecraft, including in flight. The
    # clamps on the slipway travel with the ship, bearing on the lower face.
    name='25 keel • hardpoints'
    anchors={}
    exec(compile((out/'Art/Prologue/DockPlan.py').read_bytes(),'DockPlan','exec'),anchors)
    for pair in anchors['FEET8']:
        for x,z in pair:
            for side in (-1,1):
                billet((x,5.*side,z+1.75),(11.4,5.27,3.5),0,.62)
                billet((x,5.*side,z+.21),(8.75,4.19,.42),8,.083)

install_mantle8()
