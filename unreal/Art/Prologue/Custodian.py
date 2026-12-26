"""The primary intelligence. A solo figure in a ceramic shell at the centre of the prism."""
def chair7():
    seat=part7('Throne')
    a=Parts();d=Parts()
    a.lathe((0,.044,0),Z,[(.018,.736),(.063,.677),(.101,.631),(.126,.558)],MIRROR,64)
    for q in range(3):a.ring((0,.044,.052+.033*q),Z,.746-.046*q,.198,.018,AQUA if q==0 else DARK,64)
    a.box((0,.026,.363),(.768,.771,.52),PEARL)
    a.box((0,-.017,.63),(.823,.872,.121),DARK)
    for sig in (-1.,1.):
        a.box((sig*.463,.046,.589),(.253,.982,.922),OPAL,(0,.076*sig,0))
        a.box((sig*.49,-.188,1.057),(.293,.841,.128),INK,(-.083,0.,0))
        a.box((sig*.49,-.209,1.136),(.298,.829,.021),PRISM,(-.083,0.,0))
        for k in range(9):
            a.box((sig*(.42+.017*k),-.465,.616),(.009,.078,.757),MIRROR if k%3 else GILT,(0,.076*sig,0.))
        for k in range(12):
            d.box((sig*.49,-.532+.037*k,1.196-.003*k),(.229,.011,.009),AQUA if k%2 else MIRROR)
        d.cable([(sig*.369,-.487,.429),(sig*.369,-.487,.939),(sig*.369,-.554,1.04),(sig*.369,-.554,1.22)],.009,AQUA,6)
        for j in range(6):
            y=.254+.093*j
            a.box((sig*(.371+.031*j),y,1.12),(.133,.061,1.961),MIRROR if j%3==0 else OPAL,(0,sig*(.055+.037*j),0.))
    a.box((0,.371,1.175),(.72,.224,1.414),DARK,(-.11,0,0))
    a.box((0,.346,1.647),(.499,.118,.571),SILK,(-.11,0,0))
    for j in range(25):
        t=(j-12)/12
        p=(t*.96,.611+.294*abs(t),.176)
        crest(a,p,(.111,.148,1.92+1.219*((1-abs(t))**1.69)+.29*cos(t*14.7)),[GLASS,MIRROR,PEARL,PRISM,OPAL][j%5],j,(t*.481,.274),5)
        d.rod(p,(1.31*t,p[1]+.139,2.431+.851*abs(cos(4.9*t))),.013,AQUA if j%3 else BEAM,7)
    a.put('Chair   /   refraction index',seat,.015,2);d.put('Command pads',seat)
    return seat
def ring7():
    halo=part7('Diadem')
    a=Parts()
    for i in range(84):
        t=tau*i/84
        x=1.187*sin(t);z=1.187*cos(t)
        deep=(.39 if i%7==0 else .113)+.115*sin(5*t)**4
        a.rod((x,.0,z),(x*(1+deep),0,z*(1+deep)),.011 if i%7 else .019,GILT if i%3 else AQUA,7)
        a.box((x,0,z),(.041,.071,.046),PRISM,(0,t,0))
        if i%7==0:
            crest(a,(x*1.11,0,z*1.11-.094),(.041,.04,.19),BEAM,t)
    for r,w,m in [(1.007,.019,MIRROR),(1.102,.009,AQUA),(1.166,.009,GILT),(1.207,.007,BEAM),(1.293,.003,INK)]:
        a.ring((0,0,0),Y,r,w,.016,m,144)
    a.put('Sidereal index',halo)
    return halo
def shells7(parent,kind,pts,mat,n=44,sub=1):
    vs=[];fs=[]
    for j,(x,y,z,rx,ry) in enumerate(pts):
        for i in range(n):
            a=tau*i/n
            vs.append(V((x+rx*sin(a),y-ry*cos(a),z)))
            if j:
                i0=(j-1)*n+i;i1=(j-1)*n+(i+1)%n
                fs.append((i0,i1,i1+n,i0+n))
    fs.extend([tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))])
    o=mesh(kind,vs,fs,[mat],None,parent,True)
    if sub:
        m=o.modifiers.new('Rolled edges','SUBSURF');m.render_levels=sub;m.levels=1
    return o
def core7(stand=False):
    seat=part7('Emissary' if stand else 'Keeper')
    chest=axis('Balance',(0.,0.,.31 if stand else 0.),seat)
    # Continuous flex spine, split mantle and cowl. A signet repeats the portal geometry.
    shells7(chest,'Vestment',[(0,.032,.648,.117,.11),(0,.032,.699,.218,.191),(0,.019,.81,.183,.152),
      (0,.044,.924,.146,.116),(0,.04,1.083,.172,.132),(0,.025,1.214,.24,.168),(0,.041,1.316,.247,.138),
      (0,.056,1.364,.196,.117),(0,.055,1.399,.086,.089)],INK)
    shells7(chest,'High collar',[(0,.041,1.344,.093,.09),(0,.04,1.416,.077,.076),(0,.039,1.562,.061,.059)],DARK)
    q=Parts();fine=Parts()
    for i in range(9):
        q.ring((0,.04,1.373+.013*i),Z,.091-.0029*i,.021,.006,MIRROR if i%2 else GILT,32)
    for i in range(4):
        a=1.32+.029*i
        q.ring((0,.034,a),Z,.145-.011*i,.031,.011,OPAL if i!=2 else GILT,48)
    for side in (-1,1):
        vs=[];fs=[]
        # Shoulder drape with a changing cross section and double-folded hem.
        for j in range(26):
            t=j/25
            for i in range(31):
                f=i/30;a=(f-.5)*3.91
                x=.177+.075*t+(.168+.082*t)*cos(a)
                y=.041+(.183+.129*t)*sin(a)+.121*t
                z=1.423-.061*cos(a)-t*(.27+.217*f+.324*f*f)-.041*cos(22*f)*t*t
                x+=.019*cos(33*f)*t
                vs.append((x*side,y,z))
                if j and i:
                    u=j*31+i;fs.append((u-32,u-31,u,u-1) if side<0 else (u-1,u,u-31,u-32))
        o=mesh('Mantle',vs,fs,[OPAL if side>0 else PEARL],None,chest,True)
        sh=o.modifiers.new('Silk','SOLIDIFY');sh.thickness=.009
        for j in (0,24,25):fine.cable(vs[j*31:(j+1)*31],.006 if j==24 else .003,GILT if j!=0 else DARK,6)
        # Brushed ceramic lapels and axial inlay
        q.rod((.169*side,-.084,1.364),(.018*side,-.173,1.127),.067,OPAL,thick=.023)
        q.rod((.152*side,-.104,1.374),(.013*side,-.176,1.156),.005,GILT,8)
        for j in range(5):
            q.rod((.193*side,-.032,1.124-.027*j),(.052*side,-.125,1.061-.026*j),.014,PRISM,thick=.012)
    q.box((0,-.154,1.219),(.088,.019,.088),GILT,(0,.785,0))
    q.box((0,-.169,1.219),(.069,.018,.069),DARK,(0,.785,0))
    q.box((0,-.179,1.219),(.046,.016,.046),AQUA,(0,.785,0))
    for sig in [-1,1]:
        shoulder=V((.239*sig,.016,1.297))
        elbow=V((.311*sig,-.022 if stand else -.103,1.003 if stand else 1.031))
        wrist=V((.307*sig,-.173 if stand else -.422,.774 if stand else 1.151))
        q.rod(shoulder,elbow,.084,INK,24)
        for p in [elbow,wrist]:
            if p==wrist:continue
            sphere('Slip joint',p,.059,DARK,chest,32)
            q.ring(p,X,.061,.013,.086,GILT,24)
        arm7=axis('Direct the field',elbow,chest)
        a=(wrist-elbow).normalized();dist=(wrist-elbow).length
        lower=Parts()
        lower.lathe((0.,0.,0.),a,[(.016,.047),(.061,.074),(dist*.67,.063),(dist-.061,.044),(dist-.014,.046)],PEARL,32)
        for j in range(6):lower.ring(wrist-elbow-a*(.032+j*.012),a,.051+j*.001,.007,.007,GILT if j%3 else INK,34)
        # Fingers point into the data volume. Four individual distal chains and opposable thumb.
        lower.put('Gauntlet',arm7)
        palm=axis('Touch',wrist-elbow,arm7)
        if not stand:
            def study(t):
                g=.061+.536*exp(-((t-(.59 if sig>0 else .311))/.222)**2)
                if broken:g=.084+.437*exp(-((t-.341)/.11)**2)-.113*smooth((t-.5)/.38)
                return (-g,sig*g*.28,-sig*g*.47)
            kcurve(arm7,'rotation_euler',study,28)
        palm.rotation_euler=(1.31 if stand else -.254,.097*sig,-.233*sig)
        q2=Parts()
        sphere('Metacarpal',(0,-.064,.0),(.057,.076,.024),PRISM,palm,32)
        for i in range(4):
            x=(i-1.5)*.024
            v=V((x,-.111,0))
            for j in range(3):
                tip=v+V((x*.086,-[.039,.027,.021][j]*(1-.09*abs(i-1)),.016-.0087*j if i==1 else -.016*j))
                q2.rod(v,tip,.0117-j*.00136,PEARL,10)
                q2.ring(tip,tip-v,.0106-j*.001,.003,.006,GILT,10)
                v=tip
        q2.rod((-.018*sig,-.031,.0),(-.062*sig,-.079,.012),.014,PEARL,12)
        q2.rod((-.062*sig,-.079,.012),(-.084*sig,-.118,.018),.012,PEARL,12)
        q2.put('Terminal joints',palm)
        # The legs do not share the torso pivot.
        hip=V((.141*sig,.019,1.013 if stand else .759))
        knee=V((.172*sig,-.067 if stand else -.46,.519 if stand else .645))
        ankle=V((.144*sig,.017 if stand else -.536,.132 if stand else .218))
        q3=Parts()
        q3.lathe(hip,knee-hip,[(0.,.113),(.09,.131),(.294,.104),((knee-hip).length,.084)],SILK,36)
        sphere('Patella',knee,(.099,.117,.098),DARK,seat,32)
        q3.lathe(ankle,knee-ankle,[(0,.066),(.184,.08),(.31,.096),((knee-ankle).length,.087)],INK,34)
        for j in range(6):q3.ring(ankle+(knee-ankle)*(.09+.027*j),knee-ankle,.077+j*.001,.009,.007,GILT if j!=2 else AQUA)
        q3.rod(knee+V((0,-.11,.04)),ankle+V((0,-.067,-.012)),.068,PEARL,thick=.022)
        sphere('Shoe',ankle+V((0,-.078,-.046)),(.085,.154,.071),DARK,seat,32)
        q3.box(ankle+V((0,-.071,-.105)),(.146,.232,.026),MIRROR)
        q3.put('Limbs',seat,.006,1)
    q.put('Fibre harness',chest,.003,1);fine.put('Hem',chest)
    # Featureless, mirror-polished mask. The original human base supplies cranial proportions.
    head=axis('Balance  /  mind',(0.,.038,1.444),chest)
    face,_=head7(head,0,True,OPAL)
    face.location=(0.,.003,-1.501)
    cap=Parts()
    sphere('Shell',(0.,-.009,.168),(.093,.081,.129),MIRROR,head,56)
    sphere('Occiput',(0.,.041,.174),(.112,.103,.151),PRISM,head,54)
    # Seam across the eye line and individual iridescent earpieces.
    for side in (-1.,1.):
        cap.rod((.089*side,-.006,.172),(.132*side,-.006,.172),.068,DARK,44)
        for j in range(5):
            cap.ring((side*(.126+j*.004),-.006,.172),X,.067-.0098*j,.006,.012,GILT if j%2==0 else AQUA,40)
        for j in range(7):
            a=.054*j
            cap.rod((.112*side,.01+.0031*j,.161),(.124*side,.136+.038*sin(j),.183+a*.42),.0041,GILT if j%3==0 else MIRROR,7)
            crest(cap,(.124*side,.129,.174+a*.42),(.008,.016,.046),PRISM)
    for k in range(5):
        trail=[(.126*sin(a),-.127*cos(a)-.027,.158+k*.006+.008*cos(2*a)) for a in np.linspace(-1.32,1.32,40)]
        cap.cable(trail,.00481,AQUA if k==2 else DARK,6)
    cap.put('Diadem   /   inner',head)
    return seat,head,chest
