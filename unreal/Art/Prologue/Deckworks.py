"""Permanent longitudinal keel and deck cassettes. Measured from the D07 floor."""
# SPDX-License-Identifier: MIT
def build_decks9():
    kit=alloy('Fed. 14 / micaceous paint',(.137,.232,.247),.41,.462,3.44,.004,.52)
    porcelain=alloy('Pale ceramic • sealing strip',(.708,.737,.65),.125,.393,2.78,.005,.418)
    cobalt=alloy('Compressed linen • graphite',(.03,.064,.081),.54,.391,2.16,.006,.484)
    antique=alloy('Service hatches • amber oxide',(.72,.251,.04),.445,.411,2.14,.005,.541)
    sensor=material('Armoured glass • berth',(.034,.135,.164),.48,.177,.071,.65)
    live=material('Transmission • cyan',(.14,.781,1.),.11,.19,3.88)
    gold=material('Transfer rail lights',(1.,.429,.077),.15,.21,4.1)
    ice=material('Infirmary strip',(.78,.894,1.),.06,.13,4.6)
    plant=material('Seed vault / chlorophyll',(.14,.347,.093),.02,.59,.21)
    greens=material('Seed vault / germination',(.476,.982,.39),.08,.41,1.51)
    for face in (live,gold,ice,greens):face.cycles.emission_sampling='NONE'
    def web(g,a,b,surface,w=.12,d=.18):
        g.rod(a,b,w,surface,thick=d)
    def rails(g,x0,x1,y,z):
        g.rod((x0,y,z+1.),(x1,y,z+1.),.05,ochre,8)
        g.rod((x0,y,z+.51),(x1,y,z+.51),.024,steel,7)
        for x in np.linspace(x0,x1,max(2,int((x1-x0)/2.6))):g.rod((x,y,z),(x,y,z+1.),.043,steel,7)
    def suite(q,title,mass,small=.0):
        if not mass.faces:return None
        part=mass.put(title,q,small,2)
        part['System']='INTERIOR'
        return part
    # Sills, double bottom, cable trays and transverse floor beams. The outer
    # rakers run to the keel already sitting on the six pairs of rail shoes.
    k=Parts()
    for y in (-13.87,-9.,-3.4,3.4,9.,13.87):
        k.box((15,y,-13.627),(394,.457,.345),steel)
        k.box((15,y,-13.789),(394,.764,.08),ochre if abs(y)>13 else D)
    for xx in np.linspace(-181.5,211.5,82):
        k.box((xx,0,-13.42),(.29,30.93,.217),D)
        for sign in [-1,1]:
            k.box((xx,sign*15.12,-13.29),(.67,.89,.56),ochre)
    suite(ship,'01 / Twin keel girders',k,.023)
    # A full rack occupies its own frame pitch. End partitions do not divide
    # the two-deck dock. Central pressure doors retain a clear 2.9 by 3.1 m.
    stages={}
    for d9 in range(10,4,-1):
        tier=10-d9
        z=(7-d9)*RISER
        for i,(a,b) in enumerate(zip(STATIONS,STATIONS[1:])):
            w=b-a;xc=(a+b)*.5
            key=f'{d9:02}-{i+1:02}'
            q=axis(key+' / zone',parent=mounts10[block(i)])
            q['Stage']='D%02d'%d9
            q['Station']=i+1
            stages[d9,i]=q
            q['Bay extents']=[a,b];q['Deck height']=z
            g,detail=Parts(),Parts()
            # floor and its port longitudinal track
            def slab(x1,x2,y0,y1):
                if x2>x1 and y1>y0:g.box(((x1+x2)/2,(y0+y1)/2,z-.093),(x2-x1,y1-y0,.186),cobalt)
            low=-2.08 if (i==12 and d9==8) else -15.295
            if i in SHAFTS and d9!=10:
                slab(a,b,low,2.22);slab(a,a+1.,2.22,5.82)
                slab(a+4.7,b,2.22,5.82);slab(a,b,5.82,15.295)
            else:slab(a,b,low,15.295)
            if d9==5:g.box((xc,0,z+4.321),(w-.01,30.48,.219),steel)
            # Components snapped to their own face of the pressure boundary.
            for side in (-1,1):
                hanger=i==12 and d9 in (8,9) and side==-1
                ward=d9==7 and i==6
                floor=z+.011
                ys=side*1.72
                g.box((a+.149,side*4.59,z+2.1),(.286,6.28,4.186),kit)
                if d9==7 and side<0 and i in (6,7):
                    # A second independent corridor reaches the egress collar.
                    g.box((a+.149,-12.16,z+2.1),(.286,6.16,4.186),kit)
                    g.box((a+.149,-8.41,z+3.61),(.286,1.338,1.16),kit)
                else:g.box((a+.149,side*11.48,z+2.1),(.286,7.58,4.186),kit)
                if not hanger:
                    for y in (side*15.18,side*7.32):
                        g.box((xc,y,z+3.97),(w-.03,.18,.411),steel)
                        g.box((xc,y,z+3.736),(w-.04,.183,.062),ice if d9 in (6,7) else gold)
                    for y in (side*14.4,side*13.95):
                        g.rod((a,y,z+3.731),(b,y,z+3.731),.122,steel if abs(y)>14 else antique,9)
                    # Open inspection windows separated by braced piers.
                    for j,x in enumerate([a+.43,b-.35]):
                        if side<0 and ward and abs(x-12.21)<2.32:continue
                        g.box((x,side*15.246,z+1.991),(.364,.39,4.298),D)
                        g.box((x,side*15.46,z+2.01),(.198,.08,3.821),porcelain)
                        if j%2==0:g.box((x,side*15.505,z+3.021),(.158,.047,.371),gold)
                    if not ward or side>0:g.box((xc,side*15.231,z+.249),(w-.02,.416,.481),kit)
                    if not ward or side>0:g.box((xc,side*15.463,z+.221),(w-.06,.092,.139),ochre if (i+tier)%4==0 else steel)
                if d9==7 and i in (5,6,7) and side<0:
                    for yy in (-7.475,-9.321):
                        g.box((xc,yy,z+.035),(w-.11,.112,.056),ochre)
                g.box((xc,side*1.293,z+.02),(w-.13,.09,.032),porcelain)
                g.box((a+.31,side*1.57,z+1.543),(.35,.229,3.112),ochre)
                g.box((a+.494,side*1.571,z+2.246),(.043,.209,.788),live)
                if hanger and d9==8:
                    rails(detail,a+.53,b-.22,-2.02,z)
                if not ward:
                    # Each room opens off the service route. The observation
                    # band above desk height is continuous between the jambs.
                    jamb=a+5.21 if i in SHAFTS and side==1 else a+1.54
                    # The D07 leaves retract through twin slots. Preserve
                    # the lintel above them and box in each blind end.
                    pocket=d9==7 and i==7
                    panels=([(a+.29,a+.522),(a+.815,jamb)] if pocket else [(a+.29,jamb)])
                    for u,v in panels+[(jamb+2.29,b)]:
                        g.box(((u+v)/2,ys,z+.631),(v-u,.193,1.22),porcelain)
                        g.box(((u+v)/2,ys,z+2.046),(v-u,.141,1.59),sensor)
                    if pocket:
                        for u,v,bottom in [(a+.0145,a+.522,2.854),(a+.522,a+.815,3.133),(a+.815,b-.0145,2.854)]:
                            g.box(((u+v)*.5,ys,z+(4.194+bottom)*.5),(v-u,.232,4.194-bottom),kit)
                        for lip in (.484,.851):
                            g.box((a+lip,side*2.393,z+1.585),(.072,1.264,3.132),steel)
                        g.box((a+.666,side*3.042,z+1.585),(.382,.064,3.132),kit)
                        for v in (1.987,2.531,2.91):
                            g.box((a+.873,side*v,z+1.5),(.083,.057,2.972),ochre)
                    else:g.box((xc,ys,z+3.524),(w-.029,.232,1.34),kit)
                    for x in (jamb,jamb+2.29):g.box((x,ys,z+1.424),(.14,.27,2.852),steel)
            # Leave real twin duct clearances above the dogged hatch.
            for mid,rise,span,height in ((0.,3.282,3.17,.29),(0.,4.077,3.17,.201),(0.,3.704,.872,.551),
                    (-1.279,3.704,.602,.551),(1.279,3.704,.602,.551)):
                g.box((a+.15,mid,z+rise),(.28,span,height),kit)
            g.box((a+.31,0,z+3.16),(.336,3.29,.11),ochre)
            g.box((xc,0,z+3.887),(w-.061,.45,.144),ice)
            if i==14:g.box((b-.15,0,z+2.097),(.29,30.53,4.188),kit)
            if i in SHAFTS:
                # Continuous ladder through a real hole. Intermediate floor
                # edges are clear of the rungs, with gate on the passage side.
                for x in (a+1.,a+4.69):
                    for yy in (2.22,5.81):g.box((x,yy,z+2.2),(.16,.16,4.4),antique)
                for x in (a+2.28,a+3.41):
                    g.rod((x,5.46,z),(x,5.46,z+4.4),.082,steel,9)
                for k in range(14):g.rod((a+2.28,5.46,z+.22+.314*k),(a+3.41,5.46,z+.22+.314*k),.036,porcelain,7)
                for x in (a+1.,a+4.69):g.box((x,4.,z+.64),(.077,3.61,1.22),D)
                g.box((a+2.842,5.86,z+2.098),(3.82,.174,4.186),D)
            suite(q,key+' / railings',detail)
            suite(q,key+' / Tunnels and transverse webs',g,.018)
            for h,side in enumerate((-1,1)):
                code=PLANS[d9][h][i]
                if code=='J' and d9==8:continue
                port=side<0
                sn=key+('-P' if port else '-S')
                en,cn,link=SYSTEMS[code]
                o=axis(sn+' / '+en,parent=q)
                o['ID']=sn;o['Restore']=link;o['Name']=cn
                p=Parts();det=Parts()
                x1=a+(.74 if side<0 or i not in SHAFTS else 5.37)
                if port and d9==7 and i in (5,7):x1=a+4.82
                x2=b-.64
                dist=x2-x1
                cx=.5*(x1+x2)
                origin=(i*3+d9+side)
                accent=(antique,porcelain,kit,steel)[origin%4]
                def box9(x,y,t,u,v,h,m,tilt=None):p.box((x,side*y,z+t),(u,v,h),m,tilt)
                def rib(x,y,t,u,v,h,m):det.box((x,y*side,z+t),(u,v,h),m)
                def wheel(x,y,t,r,width,m,axis=Z,n=18):
                    p.rod(V((x,y*side,z+t))-V(axis)*width*.5,V((x,y*side,z+t))+V(axis)*width*.5,r,m,n)
                def rim(x,y,t,r,w,h,m,axis=Z,n=18):
                    det.ring((x,y*side,z+t),axis,r,w,h,m,n)
                def run(x0,x3,y,t,r,m):
                    det.rod((x0,y*side,z+t),(x3,y*side,z+t),r,m,9)
                def bays(pitch,edge=.1):
                    m=max(1,int((dist-2*edge)/pitch))
                    return [x1+edge+(k+.5)*(dist-2*edge)/m for k in range(m)]
                if code in 'PHV':
                    # Split pressure vessels and circulation galleries. Radial
                    # bands are load-bearing joints, not surface decals.
                    if code=='P':
                        count=max(1,int(dist/8.2))
                        for k in range(count):
                            x=x1+(k+.5)*dist/count
                            for t,r,h,m in [(.17,3.54,.34,cobalt),(.43,3.35,.19,steel),(1.97,2.69,2.95,kit),(3.49,2.37,.25,porcelain)]:
                                wheel(x,9.6,t,r,h,m,Z,32)
                            for t in (1.04,2.,2.96):
                                rim(x,9.6,t,3.17,.389,.602,steel,Z,32)
                                rim(x,9.6,t+.336,3.039,.175,.081,live,Z,32)
                            for j in range(12):
                                ang=j*tau/12
                                px=x+3.223*cos(ang);py=9.6+3.223*sin(ang)
                                wheel(px,py,1.99,.147,3.276,antique,Z,7)
                        rails(det,x1,x2,side*13.766,z)
                        for y in (4.6,5.17):run(x1,x2,y,1.28,.226,steel)
                    elif code=='H':
                        for x in bays(4.84):
                            box9(x,9.51,.21,4.56,8.21,.42,D)
                            for y in (7.6,11.32):
                                wheel(x,y,1.84,1.21,4.27,steel,X)
                                for j in range(12):
                                    rim(x+(j-5.5)*.338,y,1.84,1.44,.314,.136,antique if not j%5 else D,X,14)
                            for y in (6.2,12.8):run(x-2.12,x+2.12,y,2.95,.128,porcelain)
                    else:
                        for k,x in enumerate(bays(3.63)):
                            for y in (6.27,11.12):
                                wheel(x,y,1.843,1.515,3.06,porcelain if k%3 else kit,Y)
                                for end in (-1,1):
                                    wheel(x,y+end*1.587,1.843,1.382,.23,steel,Y)
                                    rim(x,y+end*1.72,1.843,1.121,.12,.104,antique,Y)
                                    wheel(x,y+end*1.733,1.843,.288,.163,D,Y)
                                for y0 in (y-.981,y+.981):rim(x,y0,1.84,1.596,.183,.19,steel,Y,14)
                                box9(x,y,.264,2.83,2.798,.528,D)
                        run(x1,x2,13.66,1.21,.137,kit)
                elif code in 'ESAT':
                    for k,x in enumerate(bays(2.756)):
                        tint=live if code in 'EA' else gold
                        y=11.93
                        if code=='A':
                            for yy in (6.18,11.112):
                                box9(x,yy,1.66,2.481,3.602,3.32,kit)
                                wheel(x,yy+1.894,1.711,1.062,.174,cobalt,Y)
                                rim(x,yy+1.982,1.711,1.09,.138,.118,porcelain,Y)
                                for j in range(5):
                                    ang=j*pi/5
                                    p.box((x,side*(yy+2.035),z+1.711),(1.984,.094,.138),steel,(0,ang,0))
                            continue
                        box9(x,y,1.67,2.58,2.394,3.34,accent if k%4==0 else kit)
                        box9(x,y+1.213,1.788,2.27,.226,2.97,cobalt)
                        for j in range(7):
                            rib(x,y+1.341,.61+j*.389,2.056,.156,.242,steel if code=='S' else D)
                            rib(x+(.69 if j%2 else -.714),y+1.43,.62+j*.389,.43,.03,.041,tint if (i+j+k)%4 else red)
                        if code=='T':
                            wheel(x,6.26,1.2,.94,2.4,D)
                            rim(x,6.26,2.57,1.23,.174,.41,antique)
                            wheel(x,6.26,2.756,.803,.43,sensor)
                        elif code=='S':
                            for n in range(2):
                                wheel(x-.65+1.3*n,6.38,1.453,.48,2.862,porcelain)
                                rim(x-.65+1.3*n,6.38,2.584,.535,.11,.27,antique)
                        else:
                            box9(x,6.231,1.323,2.29,2.441,2.646,cobalt)
                            for j in range(4):
                                rib(x,7.49,.41+j*.56,2.13,.082,.281,steel)
                                rib(x-.63,7.56,.45+j*.56,.65,.064,.083,tint)
                    for y in (9.,9.4):run(x1,x2,y,3.32,.133,antique if code=='S' else steel)
                elif code in 'WF':
                    for k,x in enumerate(bays(6.81)):
                        box9(x,9.13,.34,6.18,7.02,.68,steel)
                        for off in (-1.,1.):
                            box9(x+off*2.784,9.13,1.982,.456,5.1,3.09,kit)
                            rib(x+off*2.78,11.74,2.32,.29,.085,1.715,gold)
                        box9(x,9.28,3.453,6.14,1.48,.524,antique)
                        box9(x+sin(k)*1.6,9.33,2.792,1.626,1.672,1.11,porcelain)
                        wheel(x+sin(k)*1.6,9.33,2.116,.261,.397,steel)
                        if code=='F':
                            wheel(x,9.21,1.21,.73,3.56,D,X)
                            for j in (-1,1):rim(x+j*1.431,9.21,1.21,.826,.11,.36,ochre,X)
                        else:
                            wheel(x,9.13,1.047,1.53,.75,kit)
                            rim(x,9.13,1.51,1.536,.192,.213,antique)
                        rib(x-1.683,12.782,.398,1.792,.429,.468,antique)
                elif code=='K':
                    for k,x in enumerate(bays(4.76)):
                        for y in (6.423,11.36):
                            levels=1+(k+origin)%2
                            for j in range(levels):
                                t=.827+1.653*j
                                box9(x,y,t,4.41,3.43,1.649,porcelain if k==1 else accent)
                                box9(x,y+1.716,t,4.036,.131,1.26,kit)
                                for v in (-1.472,1.472):rib(x+v,y,t,.196,3.821,1.731,cobalt)
                                rib(x-.641,y+1.82,t+.28,.781,.091,.366,ochre)
                elif code in 'CNLR':
                    # Watch stations face the bow. Relief consoles follow the aisle.
                    for k,x in enumerate(bays(4.03)):
                        for y in (6.32,10.42):
                            wheel(x,y,.513,.214,1.,steel)
                            if code=='L':
                                wheel(x,y,1.,1.43,.147,porcelain)
                            else:
                                box9(x+.624,y,1.019,1.391,3.38,.17,porcelain)
                                box9(x+1.182,y,1.629,.28,3.17,1.146,cobalt,(0,.156,0))
                                box9(x+1.018,y,1.622,.119,2.92,.947,sensor,(0,.156,0))
                                for j in range(6):rib(x+.889,y-1.13+j*.45,1.581,.094,.218,.275 if j%2 else .428,live)
                            for j in ((-1,1) if code=='L' else (-1,)):
                                wheel(x+j*1.469,y,.25,.289,.5,steel)
                                box9(x+j*1.47,y,.592,.772,.788,.223,kit)
                                box9(x+j*1.84,y,1.023,.15,.824,.998,D)
                        if code=='C':
                            for j in (1.63,2.023,2.478):
                                rim(x,6.32,j,.777-(j-1.63)*.33,.037,.048,live,Z,23)
                    box9(cx,13.733,2.86,dist-.1,.23,.51,sensor)
                    rib(cx,13.952,2.96,dist-.3,.055,.094,live)
                elif code=='G':
                    for y in (5.89,9.08,12.272):
                        for t in (.613,2.178):
                            box9(cx,y,t,dist-.091,2.44,.36,porcelain)
                            rib(cx,y,t+.89,dist-.223,.373,.15,greens)
                            for j,x in enumerate(bays(1.356)):
                                for off in (-.526,.526):
                                    tree=V((x,(y+off)*side,z+t+.178))
                                    for k in range(4):
                                        ang=1.572*k+j
                                        tip=tree+V((.478*cos(ang),.47*sin(ang),.335+.077*sin(j+k)))
                                        web(det,tree,tip,plant if k else greens,.224,.101)
                        for x in np.linspace(x1+.066,x2-.066,5):rib(x,y,.995,.107,.131,1.99,steel)
                elif code in 'BM':
                    for k,x in enumerate(bays(3.48)):
                        for y in (7.49,11.923):
                            if code=='M' and k==0:
                                wheel(x,y,1.58,1.12,1.94,porcelain,Y)
                                wheel(x,y+1.,1.58,.916,.133,sensor,Y)
                                box9(x,y,.412,2.09,2.01,.824,D)
                                continue
                            for j in range(2 if code=='B' else 1):
                                box9(x,y,.74+j*1.556,1.98,3.76,.329,D)
                                box9(x,y,.942+j*1.556,1.785,3.482,.19,porcelain)
                                rib(x,y+.995,1.139+j*1.556,1.343,.717,.217,kit)
                                rib(x,y-1.588,1.378+j*1.556,1.99,.253,.73,steel)
                            for dx in (-.78,.78):
                                for dy in (-1.18,1.18):rib(x+dx,y+dy,.391,.18,.18,.782,steel)
                elif code=='Y':
                    for j in range(11):
                        x=j*2.642
                        for row in (1,2):
                            y=row*2.886
                            number=36+j*4+(-2,-1,1,2).index(side*row)
                            face=side*(-1 if row==1 else 1)
                            standby=number in (65,69,73)
                            body=porcelain if j not in (0,5,10) else kit
                            shell=cobalt if standby else kit
                            # A dry-side plinth, segmented composite coaming
                            # and a finite curved window on the aisle side.
                            def pod(u,r,h):return V((x+u,side*y+face*r,z+h))
                            wheel(x,y,.105,1.002,.21,cobalt,Z,20)
                            rim(x,y,.203,.995,.099,.095,steel,Z,20)
                            p.lathe((x,y*side,z),Z,[(.24,.928),(.499,.923),(.698,.764),
                                (1.173,.731),(2.454,.693),(2.79,.586),(3.001,.281)],shell,20)
                            for h,rad0 in ((.35,.968),(.514,.943),(2.714,.741)):
                                rim(x,y,h,rad0,.186,.102,steel,Z,20)
                            for edge in [-1,1]:
                                p.box(pod(edge*.672,-.028,1.609),(.281,.804,2.022),body,(.056*face,-edge*.054,0))
                                det.rod(pod(edge*.716,.324,.571),pod(edge*.629,.321,2.69),.086,antique,7)
                                det.rod(pod(edge*.749,-.232,.714),pod(edge*.811,-.171,1.898),.072,steel,7)
                                det.rod(pod(edge*.881,-.12,1.141),pod(edge*.732,-.128,1.024),.087,steel,7)
                                det.box(pod(edge*.793,.185,.938),(.11,.404,.467),kit)
                                det.box(pod(edge*.852,.19,.944),(.052,.347,.222),gold if standby else steel)
                            rim(x,y,2.942,.651,.423,.157,body,Z,18)
                            wheel(x,y,3.056,.435,.211,cobalt,Z,18)
                            rim(x,y,3.181,.346,.122,.091,live if standby else steel,Z,16)
                            wheel(x,y,3.37,.163,.57,steel,Z,10)
                            # Curved bezel glass and lips facing the nearest passage.
                            profiles=[(.732,.731,.856),(.898,.807,.938),(1.66,.828,.917),
                                      (2.362,.762,.862),(2.551,.68,.81),(2.701,.51,.727)]
                            pts=[]
                            for h,rx,ry in profiles:
                                for ii in range(9):
                                    ang=(ii-4)*.289
                                    pts.append(pod(rx*sin(ang),ry*cos(ang),h))
                            for k in range(5):
                                for ii in range(8):
                                    e=k*9+ii
                                    f=(e,e+9,e+10,e+1)
                                    p.geo([pts[l] for l in f],[(0,1,2,3) if face>0 else (3,2,1,0)],
                                        body if k in (0,4) else steel if ii in (0,7) else sensor)
                            for k in (0,8):
                                for j1 in range(5):det.rod(pts[j1*9+k],pts[(j1+1)*9+k],.063,porcelain,7)
                            det.box(pod(0.,.849,1.061),(1.074,.192,.382),kit)
                            det.box(pod(.221,.963,1.079),(.316,.045,.093),live if standby else ice)
                            for u in (-.362,-.233,-.103):det.box(pod(u,.964,1.078),(.074,.054,.135),gold if standby else steel)
                            if standby:
                                font('Berth %03d'%number,pod(0,.831,2.612),'%03d'%number,.219,ice,
                                     (pi/2,0,0 if face<0 else pi),o)
                    for y in (2.886,5.772):
                        run(x1,x2,y,3.624,.166,kit)
                        run(x1,x2,y+.281,3.685,.081,steel)
                        for j in range(11):
                            px=j*2.642
                            rib(px,y,3.623,.489,.622,.314,steel)
                            rib(px,y-.319,3.631,.388,.044,.11,gold if j in (7,8,9) else porcelain)
                    # A branch at each end, with a guarded cleaning and
                    # recirculation manifold along the outboard service aisle.
                    for px in [-3.77,29.51]:
                        for dx in (-.219,.219):
                            web(det,(px+dx,side*2.872,3.699),(px+dx,side*13.908,3.699),kit,.158,.221)
                        box9(px,13.989,1.81,1.27,1.027,3.62,kit)
                        for k in range(4):rib(px,13.429,.717+k*.483,1.11,.096,.322,steel)
                    for dx in (0.,.24):run(-3.77,29.51,13.712+dx,3.724,.111,antique if dx else steel)
                    for j,x in enumerate([-3.,4.94,17.18,22.68,28.8]):
                        box9(x,12.596,.242,2.146,3.85,.48,kit)
                        wheel(x,12.596,1.711,.786,2.72,porcelain)
                        for t in (.792,1.119,2.388):rim(x,12.596,t,.84,.113,.149,steel)
                        box9(x,13.426,1.77,.923,.19,.896,sensor)
                    if port:
                        for t in (1.292,2.86):
                            for lo,hi in [(a+.423,9.961),(14.46,b-.401)]:
                                run(lo,hi,14.5,t,.159,antique)
                        for y in (-10.192,-12.992,-15.198):
                            p.ring((12.21,y,1.9),Y,1.692,.214,.326,steel,42)
                        # Open cutaway of the emergency pressure trunk. The
                        # rings are clamped to two saddles and six continuous
                        # guide rails from the rescue aisle to the collar.
                        for yy in (10.192,12.992,15.198):
                            for sg in (-1,1):
                                box9(12.21+1.417*sg,yy,.538,.329,.53,1.077,steel)
                                rib(12.21+1.426*sg,yy,.138,.634,.71,.193,antique)
                        for theta in (-2.689,-2.271,-.862,-.463,.398,2.741):
                            xx=12.21+1.672*cos(theta);hh=1.9+1.672*sin(theta)
                            det.rod((xx,-10.083,z+hh),(xx,-15.607,z+hh),.112,kit if hh<1.9 else steel,9)
                        for yy in (11.591,14.194):
                            span=2.54 if yy<12 else 2.03
                            for k2 in range(12):
                                t0=pi+k2*pi/12.;t1=t0+pi/12.
                                def corner(t,dy):
                                    return V((12.21+1.581*cos(t),-yy+dy*span*.5,z+1.9+1.581*sin(t)))
                                strip0=[corner(t0,-1.),corner(t1,-1.),corner(t1,1.),corner(t0,1.)]
                                p.geo(strip0,[(0,1,2,3),(3,2,1,0)],kit if k2%3 else steel)
                        for sg in (-1,1):
                            for hh in (.629,1.184):
                                det.rod((12.21+sg*.817,-10.252,z+hh),(12.21+sg*.817,-15.595,z+hh),.045,
                                        live if hh<1. else antique,8)
                        box9(12.21,12.496,.449,1.673,6.121,.154,kit)
                        for k2 in range(4):rib(12.21,9.331+.17*k2,.068+.108*k2,1.782,.216,.135,antique if k2==0 else steel)
                elif code=='J':
                    # A two-deck repair slip, dorsal hoist and a tug in a cradle.
                    for k in (-1,1):
                        x=166.+k*8.67
                        box9(x,8.518,7.96,.76,13.17,.524,antique)
                        for y in (3.1,8.08,14.36):
                            box9(x,y,3.897,.561,.58,7.79,steel)
                            for sg in (-1,1):
                                web(det,(x,-y,z+5.88),(x+sg*1.829,-y,z+7.942),kit,.276,.344)
                        for dt in (.19,.52):run(x-1.62,x+1.62,10.,dt,.069,porcelain)
                        for j in range(11):rib(x,5.59+j*.8,2.886,.652,.112,.122,ice)
                        box9(166+k*6.661,7.52,.38,1.54,9.71,.76,kit)
                        rails(det,x-1.97,x+1.97,-13.921,z)
                    for y in (6.621,10.271):
                        box9(166,y,7.478,18.81,.762,.461,antique)
                        rib(166,y,7.202,17.66,.203,.091,ice)
                        for x in (163.,169.):
                            wheel(x,y,6.41,.051,1.84,steel)
                            wheel(x,y,5.583,.321,.373,antique)
                    # Shielded tail nozzles and the pressure bell of the recovery tug.
                    p.lathe((165.,-8.,z+3.028),X,[(-5.07,1.272),(-4.577,1.866),(-.856,1.866),(.166,1.565),(4.52,1.52),(5.88,.927),(6.386,.63)],porcelain,22)
                    for x in (161.,162.,164.,168.82):rim(x,8.,3.028,1.959 if x<165 else 1.581,.179,.327,kit,X,24)
                    for j in (-1,1):
                        y=8.+j*2.022
                        wheel(163.72,y,2.611,.676,6.962,steel,X,20)
                        rim(161.,y,2.611,.787,.22,1.05,antique,X,20)
                        wheel(160.13,y,2.611,.607,.829,cobalt,X)
                        for x in (162.,168.):
                            web(p,(x,-8.+j*1.545,z+2.23),(x,-8.+j*2.19,z+.375),steel,.336,.301)
                            box9(x,8.+j*2.19,.288,1.72,1.23,.576,cobalt)
                    for x in [167.44,168.05,168.66,169.27]:
                        rib(x,9.377,3.51,.461,.341,.721,sensor)
                        rib(x,9.568,3.869,.487,.086,.075,live)
                    for x in (160.62,162.71,165.96,169.86):
                        rim(x,8.,3.028,(1.929 if x<165 else 1.558),.141,.101,antique,X,26)
                    for j in (-1,1):
                        y=8.+j*2.022
                        for x in [160.41,161.71,163.12,164.54,165.92]:
                            rim(x,y,2.611,.738,.178,.146,porcelain,X,21)
                        for t in (2.36,2.58,2.8):
                            run(161.866,165.926,y+j*.673,t,.056,antique if t==2.58 else cobalt)
                        p.lathe((159.67,-y,z+2.611),X,[(-.695,.799),(-.219,.462),(.411,.506),(.411,.412),(-.219,.344),(-.695,.711)],cobalt,26,True)
                        rim(159.,y,2.611,.816,.116,.146,steel,X,26)
                        for x in (158.,174.):
                            box9(x,y,.146,1.68,1.28,.292,cobalt)
                            wheel(x,y,.828,.532,1.361,steel)
                            rim(x,y,1.24,.557,.08,.376,antique)
                    wheel(164.2,9.806,3.76,.494,.355,D,Y,24)
                    rim(164.2,10.002,3.76,.51,.097,.079,steel,Y,26)
                    for k in range(8):
                        t=k*pi/4
                        wheel(164.2+.435*sin(t),10.063,3.76+.435*cos(t),.036,.045,porcelain,Y,7)
                    for x in (162.32,167.22):
                        for y in (7.12,8.88):
                            web(det,(x,-y,z+4.238),(x,-y,z+5.516),steel,.102,.212)
                    for x in (159.32,172.68):
                        for j in range(4):
                            box9(x+j*.338,13.734,.068,.151,.711,.028,ochre,(0,0,.46))
                    box9(166,14.97,8.077,13.87,.326,.683,kit)
                    font('Dock / registered',(166,-15.15,z+8.098),'09-13-P    /    RECOVERY      •      BAY  01',.489,ice,parent=o)
                else:raise ValueError(code)
                suite(o,sn+' / '+en,p,.024)
                suite(o,sn+' / Service fittings',det)
                if code in 'JY' and not port:
                    start=a+min(.43*w,5.461)
                    tag=Parts()
                    tag.box((start,side*15.46,z+3.597),(min(w*.7,8.741),.151,.801),cobalt)
                    suite(o,sn+' / marker',tag)
                    font(sn+' / register',(start,side*15.555,z+3.58),sn+'    '+en.upper(),.39 if w>=16 else .336,ice,(pi/2,0,0 if port else pi),o)
    # Both outboard trunks enter with their pressure seals.
    sleeve=Parts()
    for y in np.linspace(-15.677,-58.114,24):
        sleeve.ring((12.21,y,1.9),Y,1.636,.192,.242,antique if y<-56 else steel,32)
    sleeve.ring((12.21,-36.82,1.9),Y,1.573,.097,42.43,kit,40)
    sleeve.box((12.21,-36.82,.566),(1.482,42.43,.156),cobalt)
    for v in (-1,1):
        sleeve.box((12.21+v*.676,-36.82,.648),(.053,42.43,.044),live)
    for t,r,span,m in [(-58.212,1.53,.24,kit),(-58.362,1.211,.172,cobalt),(-58.453,.502,.21,steel)]:
        sleeve.rod((12.21,t-span/2,1.9),(12.21,t+span/2,1.9),r,m,32)
    sleeve.ring((12.21,-58.467,1.9),Y,1.32,.078,.045,gold,40)
    suite(mounts10['LOCK'],'LOCK-P / evacuation trunk',sleeve,.009)
    hang=Parts()
    for z in (-8.483,-.499):hang.box((166,-31.82,z),(23.19,33.13,.29),kit)
    for side in (-1,1):
        x=166.+side*11.407
        hang.box((x,-31.82,-4.451),(.31,33.13,7.986),steel)
        for y in np.linspace(-15.86,-47.949,11):
            hang.box((x-side*.527,y,-4.46),(.976,.512,7.79),kit)
            hang.box((x-side*1.039,y,-4.46),(.069,.183,5.538),gold)
        hang.box((166.+side*4.69,-31.82,-8.279),(.284,33.12,.113),ochre)
        for j in range(5):
            width=2.05
            x=166.+side*(1.066+j*2.116)
            hang.box((x,-41.366,-4.464),(width,.32,7.813),cobalt if j%2 else kit)
            for t in (-1.28,-7.64):hang.box((x,-41.552,t),(width,.087,.19),ochre)
            hang.box((x,-41.587,-4.434),(.108,.175,5.079),steel)
    # Tie the loading trunk back into the frame and guide both shutters.
    for sign0 in (-1.,1.):
        x=166.+sign0*11.87
        for y in (-16.41,-21.537,-27.26,-33.73,-40.49,-47.82):
            hang.rod((x,y,-8.73),(x,y,-.144),.49,F[2],thick=.88)
            hang.box((x,y,-3.014),(.554,1.271,1.777),steel)
            hang.box((x+.29*sign0,y,-2.983),(.067,1.018,.387),ochre)
            for xx in (x-sign0*5.741,x-sign0*17.52):
                hang.box((xx,y,-.213),(11.521,.683,.412),F[8])
        for zz in (-8.29,-7.91,-2.06,-1.21):
            hang.rod((x,-15.17,zz),(x,-48.83,zz),.169,steel if zz<-1.3 else ochre,10)
    for x in (157.76,163.14,168.87,174.27):
        hang.box((x,-31.624,-.216),(.874,32.795,.413),F[2])
        for y in (-19.272,-24.648,-30.416,-36.62,-43.314):
            hang.box((x,y,.037),(1.292,3.644,.436),F[8])
            hang.box((x,y+.948,.271),(.942,.48,.067),antique)
    suite(mounts10['BAY'],'BAY-P / reinforced shutter',hang,.033)
    return stages
deck_roots=build_decks9()
