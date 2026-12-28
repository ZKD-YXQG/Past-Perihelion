"""Job-specific pressure envelopes, bulkhead throats, and outboard machinery."""
# SPDX-License-Identifier: MIT
def pressure10(shop):
    w=shop.tint
    shell=Parts()
    # Cross-section is defined around the measured equipment clearance, not
    # an interpolated superellipse that would cut away the corner bunks.
    def section(x,side,beam,cap,shoulder=0.,step=0):
        return [V((x,side*(y+step*(1 if y>.1 else 0)),z)) for y,z in (
            (0.,-14.098),(9.4,-14.048),(14.97,-13.892),(15.852,-13.661),
            (beam-.322,-10.6),(beam+.41,-6.84),(beam+.518,1.27),
            (max(17.681,beam+.213),7.21),(max(17.414,beam-.24),12.63),
            (15.81,13.49),(12.81,14.1+.64*(cap-14.)),(6.4+shoulder,cap-.393),(0.,cap+.171))]
    def strip(g,A,B,r,sides,mat):
        for j in sides:
            # Orient the actual outer face. Both port and starboard use the
            # same deck reference. Corrugated flanges use the reverse face too.
            ring=[A[j],A[j+1],B[j+1],B[j]]
            if r<0:ring.reverse()
            g.geo(ring,[(0,1,2,3)],mat)
    for base,end,label,cn in BLOCKS:
        x0,x1=STATIONS[base],STATIONS[end];L=x1-x0
        beam,high,badge,bands={
            'AFT':(17.47,22.11,'01   /   REACTOR SHIELD',6),
            'SHOP':(18.51,18.29,'02   /   WORKS',5),
            'BUS':(16.99,20.94,'03   /   CONVERSION',3),
            'CRYO':(18.74,22.31,'04   /   STASIS',4),
            'BIO':(17.45,19.32,'05   /   NURSERY',3),
            'LAB':(18.17,24.47,'06   /   HABITAT',4),
            'OPS':(16.8,18.34,'07   /   FLIGHT',2),
            'DOCK':(17.03,16.23,'08   /   HANGAR',2),
            'BOW':(16.71,19.91,'09   /   OPTICS',4)}[label]
        armor=Parts();bands10=Parts();bits=Parts();glazing=Parts()
        # Individual longitudinal conic and lobed jackets. Omit specific
        # belt sectors at the port bay and the escape trunk.
        def outline(x,side,step=0.):
            v0=(x-x0)/L
            ridge=.58*math.sin(v0*math.pi)
            return section(x,side,beam+ridge*.59,14.42+(high-14.42)*min(1.,v0*4.78,(1.-v0)*5.122),
                           .86*math.sin(v0*math.pi),step)
        for side in (-1.,1.):
            edges={x0+.19,x1-.19,x0+2.11,x1-2.67,x0+L*.213,x1-L*.2}
            edges.update(float(u) for u in np.linspace(x0+.301,x1-.31,bands*2+1))
            if label=='DOCK' and side<0:edges.update([154.32,177.68])
            if label=='CRYO' and side<0:edges.update([10.06,14.36])
            values=sorted(edges)
            for j,(a,b) in enumerate(zip(values,values[1:])):
                if b-a<.00001:continue
                cx=(a+b)*.5;v0=(cx-x0)/L
                gap=side<0 and ((label=='CRYO' and 10.06<cx<14.36) or (label=='DOCK' and 154.32<cx<177.68))
                space=set([5,6] if label=='CRYO' else [4,5,6]) if gap else set()
                for n in range(12):
                    if n in space:continue
                    m=w['Ceramic'] if label in ('CRYO','LAB','BIO','BOW') else F[0] if label in ('SHOP','OPS','BUS') else w['Cobalt']
                    if n<=3:m=F[2]
                    if n in (7,10) and label in ('AFT','BUS','LAB','BOW'):m=w['Cobalt']
                    if n>=9 and label in ('CRYO','LAB','BIO','BOW'):
                        m=F[0] if n==10 else F[8] if j%2 else w['Cobalt']
                    if n==6 and label in ('CRYO','LAB','BIO','OPS'):m=F[2]
                    if n==5 and j%3==1:m=F[0]
                    if n==5 and label not in ('CRYO','LAB'):m=w['Cobalt']
                    # Narrow service slot and uninterrupted forward inspection
                    # glass sit between the upper pressure rings.
                    if n in (6,7) and j%4==1 and label not in ('AFT','SHOP','BUS'):
                        m=F[5]
                    if a-x0<2.11 or x1-b<2.67:m=F[8]
                    strip(armor,outline(a,side),outline(b,side),side,[n],m)
                if b-a>2.14 and not gap:
                    for n in ((4,8,10) if j%3 else (4,8,9,10)):
                        start=outline(a+.17,side,.066)[n];finish=outline(b-.17,side,.066)[n]
                        bits.rod(start,finish,.081,w['Brass'] if j%3 else F[0],7)
                    if label in ('CRYO','LAB','BIO','BOW') and side<0:
                        for offset in np.linspace(.72,b-a-.72,max(1,int((b-a)/1.42))):
                            pos=outline(a+offset,side,.117)[7]+V((0,0,.694))
                            bits.box(pos,(.813,.126,.397),F[2])
                            bits.box(pos+V((0,side*.081,0)),(.634,.07,.248),w['Cold'] if (j+int(offset))%5 else w['Cobalt'])
            for j,x in enumerate(np.linspace(x0+.826,x1-.769,bands+1)):
                # Compression rings are built up from rolled, flanged faces.
                stop=side<0 and ((label=='CRYO' and abs(x-12.21)<2.95) or label=='DOCK')
                slots=[n for n in range(12) if not (stop and (4<=n<=6))]
                for left,right,h0,h1,mat in [(-.522,-.44,.0,.38,F[8]),(-.44,-.31,.38,.38,w['Brass']),
                    (-.31,.31,.348,.348,F[2]),(.31,.44,.38,.38,w['Nickel']),(.44,.522,.38,.0,F[8])]:
                    strip(bands10,outline(x+left,side,h0),outline(x+right,side,h1),side,slots,mat)
                for n in slots:
                    a,b=outline(x,side,.334)[n:n+2]
                    bands10.rod(a,b,.231,F[8],thick=.362)
                    if n in (5,7,9):
                        bits.box(a,(.538,.617,.452),w['Saffron'])
            # Peripheral longitudinal bus is outside the pressure envelope.
            # A separate raceway covers its penetrations on the upper deck.
            for x in np.linspace(x0+2.27,x1-2.377,max(2,int(L/4.52))):
                q=outline(x,side,.441)[9];p=outline(x,side,.441)[8]
                if label in ('BUS','AFT'):
                    bits.rod(p,q+V((.5,0,.5)),.344,w['Ceramic'],thick=.788)
                elif label in ('OPS','BOW'):
                    bits.rod(p,q,.606,F[8],thick=1.64)
            if label not in ('DOCK','AFT'):
                loc=outline(x0+L*.4,side,.971)[5]+V((0,0,1.526))
                width=min(18.,L*.84)
                bits.box(loc,(width,.24,2.752),F[2])
                bits.box(loc+V((0,side*.141,-1.02)),(width-.67,.133,.114),F[3])
                shop.type(label,label,loc+V((0,side*.129,.218)),badge,.919,w['Ceramic'],(0,side,0))
        # A seal face does not fill the axial corridor. Recessed rectangular
        # service doors remain reachable on both sides even without the shell.
        for endx,face in ((x0+.234,-1),(x1-.23,1)):
            for side in (-1,1):
                # Keep the rescue bypass open on the port side of the ward.
                for d in range(5,11):
                    if label=='DOCK' and d in (8,9) and side<0:continue
                    z0=origin(d)+1.971
                    a=outline(endx,side)[6].y
                    if d==7 and side<0 and any(abs(endx-p)<.5 for p in (-5.83,32.)):
                        ranges=[(1.48,7.74),(9.08,abs(a))]
                    else:ranges=[(1.48,abs(a))]
                    for lo,hi in ranges:
                        # The data harness runs between D05 and D06. Machine
                        # an open-topped seat below each removable ferrule.
                        if d==6 and hi>16.945:
                            za=z0-2.065;zb=z0+2.065
                            for yy0,yy1,zhi in [(lo,16.945,zb),(16.945,min(hi,17.475),8.146),
                                              (17.475,hi,zb)]:
                                if yy1<=yy0:continue
                                bands10.box((endx,side*(yy0+yy1)*.5,(za+zhi)*.5),(.093,yy1-yy0,zhi-za),F[2])
                            for r0,t0,wd,mat in [(.302,.093,.185,w['Cobalt']),(.221,.035,.317,w['Brass'])]:
                                bands10.ring((endx,side*17.21,8.412),X,r0,t0,wd,mat,20)
                        else:bands10.box((endx,side*(lo+hi)*.5,z0),(.093,hi-lo,4.13),F[2])
                    # Each module owns only its face of the joint. The
                    # stiles stop 47 mm short of the travel plane. Bolt
                    # telltales directly to the coaming, inside the seal.
                    bits.box((endx+face*.114,side*2.201,z0),(.138,.216,3.968),F[8])
                    if d==7:
                        for j in range(4):
                            bits.box((endx+face*.073,side*(2.841+j*.335),z0+1.692),(.058,.162,.227),w['Arc'])
            for level in range(5,11):
                zc=origin(level)+3.687
                # A pair of independent fire stops around the two ducts.
                # Leave enough room for the ferrules on both ends.
                for height in (-.323,.323):
                    bits.box((endx,0,zc+height),(.39,3.17,.124),F[8])
                for y0,y1 in [(-1.585,-.942),(-.438,.438),(.942,1.585)]:
                    bits.box((endx,(y0+y1)*.5,zc),(.39,y1-y0,.533),F[8])
                for sg in (-1,1):
                    bits.ring((endx,.69*sg,zc),X,.293,.049,.379,w['Brass'],24)
        shop.attach(armor,label+' / monocoque',label,'JACKET')
        shop.attach(bands10,label+' / frames and coamings',label,'FRAME')
        shop.attach(bits,label+' / rails and pressure telltales',label,'HAB',.013)
        # Distinct crown units: opposing air handlers, a light well, the
        # buried sensor array and a paired inspection rail over the cradle.
        g=Parts()
        if label in ('BIO','LAB'):
            for j in range(3 if label=='BIO' else 2):
                cx=x0+L*(.347+.154*j)
                rad0=3.14 if label=='BIO' else 3.472
                g.rod((cx,0,high-.362),(cx,0,high+1.686),rad0,F[2],18)
                for u in range(6):
                    g.ring((cx,0,high+.284*u),Z,rad0+.15,.39,.143,F[8] if u!=3 else w['Flow'],22)
                g.lathe((cx,0,high+1.637),Z,[(0,rad0*.99),(.48,rad0*.83),(.8,rad0*.34)],F[5],24)
                g.ring((cx,0,high+1.72),Z,rad0,.343,.25,w['Ceramic'],32)
        if label=='CRYO':
            for sign0 in (-1.,1.):
                y=sign0*3.631
                g.lathe((4.,y,high+.31),X,[(-12.,1.),(-10.,2.3),(10.,2.3),(12.,1.)],F[1],24)
                for t in range(6):
                    g.ring((-5.+t*3.6,y,high+.31),X,2.503,.457,.357,F[8] if t%2 else F[2],24)
                g.rod((-6.,y,high+2.79),(14.,y,high+2.79),.16,w['Nickel'],12)
        if label in ('BOW','OPS','BUS'):
            cx=(x0+x1)*.5
            g.box((cx,0,high+.31),(L*.604,10.43,1.762),F[2])
            for j in range(12):
                x=cx+(j-5.5)*L*.047
                g.box((x,0,high+1.535),(.53,9.77,1.818),w['Ceramic'] if label=='BOW' else F[8],(0,.327,0))
        if label=='DOCK':
            for x in (x0+6.47,x1-6.47):
                g.box((x,-2.42,high+.4),(2.,21.416,1.16),F[0])
                for z0 in (.86,1.28):g.rod((x,-13.3,high+z0),(x,8.11,high+z0),.33,w['Saffron'],7)
        shop.attach(g,label+' / crown',label,'HAB',.056)
    # Long chamber passage to the lock has its own flanged frost shield.
    g=Parts()
    for y in (-15.77,-18.284,-25.1,-36.31,-47.327,-55.6):
        g.ring((12.21,y,1.9),Y,2.005,.358,.447,F[8],22)
        for j in range(12):
            angle=tau*j/12
            p=V((12.21+1.83*cos(angle),y,1.9+1.83*sin(angle)))
            g.rod(p-.283*V(Y),p+.283*V(Y),.071,w['Brass'],7)
    for side in (-1.,1.):
        for z0 in (1.56,2.36):
            g.rod((12.21+side*1.87,-15.77,z0),(12.21+side*1.87,-55.6,z0),.098,F[0],8)
    shop.attach(g,'LOCK-P / emergency feed','LOCK','HAB')
