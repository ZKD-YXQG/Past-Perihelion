"""Asteria / Kepler yard • launch vehicle 07
Fabricated by Ark.py. All mechanical parts use centimetres except the lofting
helpers below. A section through the visor reads as ceramic / stand-off gap /
carbon bumper / pressure vessel. Frames 15-21 are separate editable assemblies.
"""
def fit_kepler():
    global name,stage
    stage='common'
    def cm(p):return V(p)*100
    def brace(p,q,w,h,slot,c=0.):beam(cm(p),cm(q),100*w,100*h,slot,c*100)
    def run(p,q,r,slot,n=8):pipe(cm(p),cm(q),r*100,slot,n)
    def case(p,size,slot,cut=0,rotation=None):box(cm(p),cm(size),slot,100*cut,rotation)
    def web(line,d,m):
        a=[cm(i) for i in line]
        # Bed each skin in the substrate. A zero air-gap overlap on a straight
        # station originally left coplanar faces one camera angle out of two.
        join([i-cm(d)*.155 for i in a],[i+cm(d) for i in a],m)
    def rectlet(fn,u,v,a,b,depth,m):
        web([fn(u,a),fn(v,a),fn(v,b),fn(u,b)],depth,m)

    # Half sections from dorsal centreline to the ventral centreline.
    # Forward cells meet a continuous radar belt. The belt narrows at the chin.
    def profile(data,side):
        x,w,top,bottom,flat=data
        span=top-bottom
        yz=[(0.,top),(w*flat,top),(w*.75,top-.091*span),
            (w*.939,top-.254*span),(w*.992,top-.356*span),
            (w,top-.455*span),(w*.988,top-.601*span),
            (w*.893,top-.742*span),(w*.577,bottom+span*.059),(0.,bottom)]
        return [V((x,side*y,z)) for y,z in yz]
    name='01 Whipple shield • pressure substructure'
    def loop(section):
        return [cm(p) for p in profile(section,1)+profile(section,-1)[-2:0:-1]]
    for a,b in zip(STEM,STEM[1:]):join(loop(a),loop(b),2)
    # A blunt leading bumper with individually isolated panels and heat tiles.
    name='13 forebody • CMC shield'
    for side in [-1,1]:
        outer=V((0.,side,0.))
        for i,(a,b) in enumerate(zip(STEM,STEM[1:])):
            A,B=profile(a,side),profile(b,side)
            length=b[0]-a[0]
            rows=max(1,round(length/6.7))
            for j in range(len(A)-1):
                def sample(u,v):return A[j].lerp(B[j],u).lerp(A[j+1].lerp(B[j+1],u),v)
                d=((A[j+1]-A[j]).cross(B[j]-A[j])).normalized()*side
                if d.dot(sample(.5,.5)-V(((a[0]+b[0])*.5,0,(a[2]+a[3]+b[2]+b[3])*.25)))<0:d.negate()
                # Leaves a continuous expansion gutter around every panel.
                columns=3 if j in (0,7,8) else 1 if j in (3,4,6) else 2
                for r in range(rows):
                    u=(r+.012)/rows;v=(r+.988)/rows
                    if j==4:
                        # Optical bench under the projecting visor. Never float
                        # windows or running lights in front of a missing plate.
                        rectlet(sample,u,v,.018,.982,d*.31,6)
                        for k in range(4):
                            t=(k+.08)/4
                            rectlet(sample,u+(v-u)*t,u+(v-u)*(t+.193),.13,.842,d*.372,5)
                            if ((i*7+r*11+k*17)%9<2 and i<6) or (i==9 and k==1):
                                rectlet(sample,u+(v-u)*(t+.017),u+(v-u)*(t+.172),.217,.281,d*.415,7)
                        for j1 in (.045,.936):
                            rectlet(sample,u,v,j1-.023,j1+.023,d*.515,3 if j1>.5 and i in (2,8) else 8)
                        continue
                    for c in range(columns):
                        a0=(c+.017)/columns;a1=(c+.983)/columns
                        thickness=.75 if j in (3,5) else .54 if j<6 else .642
                        slot=1 if j<6 or j==7 and i>=7 else 8 if j in (6,7) else 6
                        if j==3 and i<=8:slot=2
                        if i==0 and j<7:slot=8
                        if i in (3,8) and r==0 and j in (1,2,3,5,6):slot=3
                        if j in (7,8) and (i+2*c+5*r)%6==0:slot=0
                        if j==8 and i>6:slot=8
                        rectlet(sample,u,v,a0,a1,d*thickness,slot)
                        if j in (6,7,8):
                            for t in (.34,.67):
                                k=t*(v-u)+u
                                rectlet(sample,k-.006,k+.006,a0,a1,d*(thickness+.032),6)
                        if j in (1,2,5) and i and i<10 and r==0 and c==0:
                            for w0,w1,mat,lift in [(.139,.529,2,.056),(.164,.487,8,.091)]:
                                rectlet(sample,u+.043,v-.032,a0+w0*(a1-a0),a0+w1*(a1-a0),d*(thickness+lift),mat)
                            if i%3==1:
                                for k in range(5):
                                    t=u+.059+k*.037
                                    if t+.022<v:rectlet(sample,t,t+.022,a0+.19*(a1-a0),a0+.46*(a1-a0),d*(thickness+.121),6)
                if j in (2,5,7):
                    brace(A[j]+d*.58,B[j]+d*.58,.42,.42,8 if j==5 else 2,.058)
        # Bridge blister seated on one unbroken dorsal saddle. Fused silica
        # panes sit back from the lower lip, with a visible support every 3 m.
        pod(11000,14080,side*1060,2620,1550,845,2120,1310,1,.19,3040)
        pod(14080,18030,side*1060,3040,2120,1310,2120,1190,2,.16,2900)
        pod(18030,21440,side*1060,2900,2120,1190,1230,766,1,.21,1910)
        for k in range(15):
            x=139.28+k*2.733
            z=33.36-.046*(x-139.)
            case((x,side*21.38,z),(2.69,.45,2.96),6,.145,(0,.046,0))
            case((x,side*21.67,z),(2.235,.22,2.159),5,.079,(0,.046,0))
            if k%4!=2:case((x,side*21.81,z+.333),(1.91,.044,.216),7 if k%5 else 10,.016)
        brace((137.8,side*21.95,35.62),(181.1,side*21.95,33.61),1.25,.91,1,.19)
        brace((137.6,side*21.89,31.5),(181.2,side*21.89,29.52),.88,.71,3,.13)
        for k in range(6):
            x=140.2+6.81*k
            case((x,side*11.85,36.43-.046*(x-140.2)),(6.7,19.99,.98),1,.22,(0,.046,0))
            for u in (-1,1):
                case((x+u*2.88,side*13.4,36.98-.046*(x-140.2)),(.16,11.,.24),8,.04)
        # Front-facing optical bench and collision sensors on a drop keel.
        for k in range(4):
            y=side*(2.03+2.53*k)
            case((252.283,y,-7.52),(.75,2.483,10.1),6,.31)
            for i in range(7):
                case((252.682,y,-3.65-i*1.26),(.191,2.12,.69),8 if i not in (2,3) else 5,.043)
            if k==0:case((252.784,y,-6.2),(.114,1.79,.156),10)
    for i in range(3):
        x=130.67+i*2.23
        case((x,0,34.62),(2.11,3.49,3.21),2,.42)
        run((x,0,36.),(x+.41,0,43.88-i*.97),.23,8)
        case((x+.41,0,43.85-i*.97),(.81,1.34,.68),4 if i==0 else 6,.11)
    # Variable-section twin longerons carry the axial thrust load all the way
    # into the forebody. Ventral members are replaceable after a hard landing.
    name='15 pressure envelope • upper load paths'
    backbone=[(-209,52.,25.,36.),(-191,53.7,23.6,37.),
              (-166,47.4,21.,38.),(-143,41.8,19.,37.6),(-113,40.6,18.,36.8),
              (-83,41.,16.6,36.8),(-46.,41.9,16.,37.3),(-9.,42.3,15.7,37.8),
              (35.,42.3,15.7,37.8),(72.,41.5,16.,37.),(103.,40.5,16.7,36.2),
              (125.,40.,16.5,33.78),(147.,39.4,15.9,30.3),(169.,37.2,14.78,25.41)]
    def flank(v,side,down=False):
        x,w,z,h=v
        # Outer lip, chine, ventilated cover, dorsal recess, inboard ribs.
        if down:
            z,h=-(z-1.2),-h*.887
            shape=[(w*.98,z+2.4),(w,z),(w*.971,z-4.04),(w*.72,h+1.98),(w*.44,h),(8.,h+.2),(8.,h+12.),(w*.72,z+3.)]
        else:
            shape=[(w*.979,z-3.1),(w+.42,z),(w*.96,z+3.),(w*.79,h-6.81),(w*.51,h),(w*.381,h-.45),(w*.336,h-11.),(w*.65,z-5.91)]
        return [V((x,y*side,up)) for y,up in shape]
    for down in [True,False]:
        for side in [-1,1]:
            for i,(a,b) in enumerate(zip(backbone,backbone[1:])):
                name=('17 thrust • ' if i<5 else '16 habitations • ' if i<10 else '18 bow • ')+('impact skid' if down else 'load shoulder')
                A,B=flank(a,side,down),flank(b,side,down)
                join(list(map(cm,A)),list(map(cm,B)),2 if not down else 6)
                n=max(2,round((b[0]-a[0])/7.89))
                for j in range(5):
                    def here(u,v):return A[j].lerp(B[j],u).lerp(A[j+1].lerp(B[j+1],u),v)
                    d=(B[j]-A[j]).cross(A[j+1]-A[j]).normalized()*side*(1 if down else -1)
                    for m in range(n):
                        u=(m+.009)/n;v=(m+.991)/n
                        col=1 if j not in (0,4) else 2 if j==0 else 8
                        if down:col=8 if j==2 else 6 if j==4 else 2
                        if j==1 and down:col=1
                        # Radiator hinges sit on the upper eaves.
                        if i<4 and j in (2,3) and not down:col=8
                        if m==0 and i in (2,5,9,10) and j not in (0,4):col=3
                        if j==3 and m%4==3 and not down:col=2
                        for z in (0,1) if j in (2,3) else (0,):
                            split=2 if j in (2,3) else 1
                            rectlet(here,u,v,(z+.011)/split,(z+.989)/split,d*.627,col)
                        if j==0:
                            rectlet(here,u,v,.303,.461,d*.71,3 if i>=4 else 8)
                            if m%2==0:
                                rectlet(here,u+.016,u+.094,.712,.811,d*.786,7 if m==0 else 10)
                        if j==2 and not down:
                            # Service band perforated only where an escape
                            # collar has clearance behind it. The black gasket
                            # is visible between the plate and the outer lip.
                            span=v-u
                            if i>=5 and i<10:
                                for y0,y1,thick,mat in [(.136,.388,.682,2),(.172,.342,.722,6)]:
                                    rectlet(here,u+.008*span,v-.008*span,y0,y1,d*thick,mat)
                                for t in range(5):
                                    left=u+(.061+.187*t)*span
                                    rectlet(here,left,left+.142*span,.207,.322,d*.792,5)
                                    if (i*31+t*7+m*23)%5<2:
                                        rectlet(here,left+.008*span,left+.124*span,.232,.279,d*.834,7 if m%3 else 10)
                            else:
                                rectlet(here,u+.029*span,v-.029*span,.092,.213,d*.749,2)
                                for w in (.121,.763):
                                    rectlet(here,u+w*span,u+(w+.114)*span,.13,.164,d*.794,8)
                            if i==7:
                                # Registry sign on the flat central shoulder.
                                rectlet(here,u,v,.453,.941,d*.705,2)
                            elif (i+m)%3==0 and i<11:
                                rectlet(here,u+.027*span,u+.797*span,.625,.95,d*.689,8)
                                rectlet(here,u+.051*span,u+.78*span,.644,.926,d*.739,6)
                                for k in range(6):
                                    left=u+(.072+.117*k)*span
                                    rectlet(here,left,left+span*.048,.684,.892,d*.883,8)
                            elif m%2==0:
                                for x in (.06,.82):
                                    rectlet(here,u+x*span,u+(x+.095)*span,.81,.861,d*.742,2)
                            if m==0 and i in (4,5,9,10):
                                x1=u+.04*span
                                for q in range(5):
                                    z=.49+q*.061
                                    rectlet(here,x1,x1+span*.128,z,z+.033,d*.834,1 if q!=1 else 7)
                        if j==3 and not down:
                            # Anti-solar louvres recessed in the spine panels.
                            for k in range(7 if m%4==3 else 2):
                                q=u+.14*(v-u)+k*.103*(v-u)
                                rectlet(here,q,q+.033*(v-u),.22,.847,d*.716,8 if m%4==3 else 2)
                    if not down and i==7 and j==2:
                        # Paths instead of font dependencies, for identical
                        # lettering on the Blender plate and the UE silhouette.
                        marks={
                          'A':[((0,0),(.43,1)),((.43,1),(.86,0)),((.17,.416),(.69,.416))],
                          'S':[((.73,1),(0,1)),((0,1),(0,.5)),((0,.5),(.74,.5)),((.74,.5),(.74,0)),((.74,0),(0,0))],
                          'T':[((0,1),(.83,1)),((.415,1),(.415,0))],
                          'E':[((0,1),(0,0)),((0,1),(.73,1)),((0,.515),(.612,.515)),((0,0),(.73,0))],
                          'R':[((0,0),(0,1)),((0,1),(.61,1)),((.61,1),(.733,.87)),((.733,.87),(.733,.63)),((.733,.63),(.61,.5)),((.61,.5),(0,.5)),((.32,.5),(.783,0))],
                          'I':[((.33,1),(.33,0))],
                          '0':[((0,0),(0,1)),((0,1),(.71,1)),((.71,1),(.71,0)),((.71,0),(0,0))],
                          '7':[((0,1),(.71,1)),((.71,1),(.203,0))],
                          '/':[((0,0),(.62,1))]}
                        for l,char in enumerate('ASTERIA/07'):
                            def glyph_p(q):
                                x,z=q
                                # Read left-to-right when viewed from outside.
                                t=.5-side*((l-4.5)*3.86+(x-.4)*3.)/44.
                                return here(t,.552+.296*z)+d*.764
                            for r0,r1 in marks[char]:brace(glyph_p(r0),glyph_p(r1),.312,.286,1 if l<7 else 3,.034)
                    if j in (1,4):
                        brace(A[j]+d*.68,B[j]+d*.68,.44,.58,0 if j==4 else 8,.072)
                if i<5 or i>9:
                    for t in (.13,.71):
                        p=A[1].lerp(B[1],t)
                        brace(p,p+V((2.6,-side*19.,11. if down else -12.)),2.65,1.97,2,.21)
                        brace(p,p+V((-8.77,-side*18.,6. if down else -9.)),1.78,1.98,8,.18)
    name='16 cooled roof • pressure manifold'
    # Three long protected ducts cover the centre previously exposed between
    # rings. Vary the width of the cooling vanes towards the optical deck.
    for a,b in zip(backbone[1:11],backbone[2:12]):
        x,_,_,h=a;u,_,_,g=b
        name=('17 thrust' if x<-83. else '16 cooled roof' if x<103. else '18 bridge')+' • overhead'
        pod(100*x,100*u,0,(h-6.14)*100,3550,998,3550,998,2,.21,(g-6.14)*100)
        for side in (-1,1):
            brace((x,side*13.,h-.85),(u,side*13.,g-.85),4.48,2.41,1,.4)
            brace((x,side*9.48,h-1.17),(u,side*9.48,g-1.17),.53,1.11,3,.074)
        for j in range(15):
            t=(j+.5)/15
            xc=x+(u-x)*t
            case((xc,0,h+(g-h)*t-1.01),((u-x)*.048,17.,.845),8,.16,(0,.291,0))
    # A continuous dark belly binds the two skids and blocks the direct
    # sightline into the mid-section through the missing floor panels.
    name='15 ventral keel • load spreader'
    for a,b in zip(backbone[:11],backbone[1:12]):
        x,_,_,h=a;u,_,_,g=b
        name=('17 thrust' if x<-83. else '15 keel' if x<103. else '18 bow')+' • spreader'
        pod(100*x,100*u,0,(-h*.887+4.)*100,3680,777,3680,777,6,.214,(-g*.887+4.)*100)
        for k in (-1,1):
            brace((x,k*5.,-h*.887),(u,k*5.,-g*.887),4.62,.92,8,.18)
    # Tapered transition around the mooring collar removes the unsupported
    # neck between the habitation pressure vessel and the flight deck.
    name='18 stem • mooring adapters'
    for side in (-1,1):
        for k in range(4):
            u=101.31+k*6.89
            case((u,side*(35.41+1.16*k),.44),(7.41,8.31,28.61),2,2.36)
            for z in [-10.83,-7.67,9.87,11.54]:
                brace((u-3.51,side*(39.74+1.16*k),z),(u+3.51,side*(40.9+1.16*k),z),.73,.62,8,.099)
            for j in range(9):
                case((u-2.9+j*.694,side*(40.+1.16*k+.116*j),.99),(.52,1.,13.61),8 if k in (0,3) else 0,.071,(0,-.106,0))
            case((u,side*(40.59+1.16*k),6.41),(5.21,1.37,.531),3 if k!=3 else 7,.093)
    # A fairing stops at the drive casing cutout, it never crosses its face.
    name='17 port and starboard feed collectors'
    for side in (-1,1):
        for k in range(3):
            y=side*(40.2-k*.46)
            z=-9.64-1.47*k
            path(list(map(cm,[(-207,side*50.,z-3.),(-166.,side*46.,z),(-138.,y,z),(-85.,y,z),(-68.,side*36.,z)])),39,3 if not k else 8)
        for k,u in enumerate(SHOES):
            case((u,side*40.1,21.11),(14.4,8.3,7.72),2,1.9,(side*.232,0,0))
            for q in (-1,1):
                brace((u+q*5.42,side*32.2,18.54),(u+q*3.51,side*46.31,23.62),1.64,2.46,1,.28)
            run((u-7.21,side*43.78,22.97),(u+7.21,side*43.78,22.97),1.108,8,14)
            for j in (-1,1):run((u+j*6.,side*43.78,22.97),(u+j*7.46,side*43.78,22.97),1.58,3,16)
        for k in range(5):
            x=-157.+6.39*k
            if x>-132. and side<0:continue
            case((x,side*(40.96-1.21*k),.94),(6.27,6.96,22.58),1,1.49)
            for j in range(4):
                case((x,side*(44.4-1.21*k),-5.1+3.84*j),(4.42,1.74,1.87),2,.47)
        # Roll jet sockets meet the thrust yoke. Feed lines are covered by
        # coarse sacrificial guards, with no new part over the welding jig.
        name='07 gimbal shoulder and return manifold'
        for dz in (-1.,1.):
            brace((-201.,side*60.92,14.95+dz*5.31),(-167.,side*38.97,12.+dz*7.),4.33,5.32,1,.86)
            run((-201.,side*60.52,14.95+dz*5.31),(-181.,side*45.19,13.+dz*8.),.58,8)
        for k in range(6):
            x=-197.12+4.84*k
            y=side*(59.84-3.114*k)
            case((x,y,14.34-.36*k),(4.56,4.3,9.84),2,1.09,(0,.016,-side*.548))
            case((x,y+side*1.8,14.71-.36*k),(3.28,1.82,1.42),3 if k in (0,5) else 8,.311,(0,.016,-side*.548))
        name='17 port and starboard feed collectors'
    # Side cradles leave the service lock and its breakaway path clear.
    name='09 water vault • sump and shield cradle'
    for x in WATER_BAYS:
        name='09 water vault • sump and shield cradle'
        for side in (-1,1):
            brace((x-9.23,-40.54,side*10.59),(x+9.23,-40.54,side*10.59),3.58,3.09,8,.48)
            brace((x-9.69,-38.4,side*12.43),(x+9.69,-38.4,side*12.43),3.86,3.21,2,.64)
        # Port stowage is balanced by water ballast on the far side.
        name='09 starboard • water ballast'
        case((x,36.18,-.33),(18.46,8.97,24.02),8,1.62)
        for j in range(4):
            case((x-6.89+j*4.56,40.64,.15),(4.45,2.21,22.19),1,.7)
            for z in (-8.3,8.3):case((x-6.89+j*4.56,41.62,z),(4.12,.74,1.97),2,.19)
    # Blister rails carry the outboard umbilicals without extending
    # the structure through the decompression path below the hatch.
    name='16 pressure wall • umbilical bracing'
    for k in (-1,1):
        for j in range(8):
            x=-18.4+7.2*j
            case((x,k*39.67,9.29),(6.87,4.23,4.98),1 if j not in (0,6) else 2,.46)
            for i in range(4):
                case((x-2.321+i*1.514,k*41.86,9.84),(1.29,.31,1.67),6,.113)
                case((x-2.321+i*1.514,k*42.05,10.3),(.984,.21,.141),7 if (j*3+i)%7 in (0,1,5) else 8,.038)
        for j in range(5):
            x=-14.74+10.76*j
            brace((x,38.*k,11.9),(x+3.63,42.7*k,7.24),1.71,2.13,8,.184)
    # Brace ends meet bulkheads at both ends of the lifeboat blister.
    name='16 midship • service blister'
    for side in (-1,1):
        for x in (-14.,-8.,-2.,4.,10.,16.,22.,28.,34.):
            top=11.47 if side==-1 else 9.
            brace((x,side*33.38,top+3.19),(x+2.46,side*42.23,top),.97,1.71,2,.276)
        brace((-29.,side*36.,12.7),(36.,side*36.,12.7),2.26,2.46,8,.39)
    stage='common'
fit_kepler()
