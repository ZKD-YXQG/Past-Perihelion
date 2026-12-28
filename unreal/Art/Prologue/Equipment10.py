"""Outer utilities, feedthroughs and gallery details."""
# SPDX-License-Identifier: MIT

def finish10(shop):
    w=shop.tint
    # Overlapping covers break up the pressure drums. Seams are referenced to
    # each envelope's footprint. Habitation has a different vocabulary from
    # the equipment workshop and the navigation saddle.
    for idx,(begin,end,tag,_) in enumerate(BLOCKS):
        lo,hi=STATIONS[begin],STATIONS[end]
        width=hi-lo;cx=(lo+hi)*.5
        beam,high=[(17.47,22.11),(18.51,18.29),(16.99,20.94),(18.74,22.31),
            (17.45,19.32),(18.17,24.47),(16.8,18.34),(17.03,16.23),(16.71,19.91)][idx]
        g=Parts();b=Parts()
        for side in (-1.,1.):
            def v(x,y,z):return V((x,side*y,z))
            def rib(a,c,r,mat,height=None):
                g.rod(v(*a),v(*c),r,mat,9,thick=height)
            shield=tag in ('BIO','LAB','CRYO','BOW')
            color=w['Ceramic'] if shield else F[8]
            def aside(x):return beam+.84+.331*math.sin(pi*(x-lo)/width)
            for up in (.0,1.):
                y=beam+.781
                z=11.38 if up else -9.423
                if tag!='DOCK' or side>0 or up:
                    rib((lo+.747,y,z),(hi-.747,y,z),.467,F[2],.816)
                    for d in (-1.,1.):
                        rib((lo+.74,y+.341,z+.229*d),(hi-.74,y+.341,z+.229*d),.131,w['Nickel'])
            # Cover seam of the service collar visible on each side.
            for endx,sg in [(lo+.211,1.),(hi-.21,-1.)]:
                y1=beam+.981
                for z in (-9.,9.538):
                    rib((endx,y1,z),(endx+sg*1.58,y1,z+1.73),.419,w['Saffron'],.641)
                    b.box(v(endx+sg*1.57,y1,z+1.611),(.936,.82,.51),F[0])
                for j in range(4):
                    if tag=='DOCK' and side<0 and j<2:continue
                    h=j*3.843-7.61
                    x=endx+sg*.757
                    b.box(v(x,y1,h),(1.404,1.62,3.452),F[0])
                    b.box(v(x,y1+.764,h),(1.129,.633,3.209),F[8])
                    b.box(v(x,y1+1.108,h+.978),(.839,.114,.139),w['Cold'] if j==3 else F[3])
            # Externally reachable pumps and service lockers with per-bank
            # colour tags. A real unbroken pipe joins adjacent pressure cells.
            if not(tag=='DOCK' and side<0):
                rails=[(-1.22,.209,0.),(-1.96,.281,-.153),(-2.7,.199,-.372)]
                if tag=='CRYO' and side<0:rails=[(-2.99,.252,0.),(-3.779,.19,-.117)]
                zbase=6.52 if tag=='CRYO' and side<0 else .0
                for j,(z,r,shift) in enumerate(rails):
                    y=beam+1.191+shift
                    start=lo+.94;stop=hi-.94
                    h=z+zbase
                    path=[v(start,y-1.63,h),v(start+.671,y,h),v(stop-2.,y,h),v(stop-.61,y-.35,h),v(stop,y-1.71,h)]
                    mat=[w['Brass'],F[0],w['Insulation']][j]
                    shop.pipe(g,path,r,mat,9)
                    for x in np.linspace(start+2.14,stop-2.42,1+int(width/6.71)):
                        shop.joint(b,v(x,y,h),X,r,mat)
                        b.box(v(x,y-.483,h),(.186,.831,.388),F[0])
                # Offset expansion pads and catwalks are aligned to the banks.
                n=max(3,int(width/6.116))
                for k in range(n):
                    u=(k+.5)/n;x=lo+2.+u*(width-4.)
                    y=aside(x)
                    if tag=='CRYO' and side<0 and abs(x-12.21)<5.7:continue
                    slot=(k*7+idx+int(side))%6
                    if slot in (0,1,4):
                        b.box(v(x,y,6.47),(4.23,1.089,3.316),F[2],(0,0,.0))
                        b.box(v(x,y+.574,6.41),(3.922,.266,3.013),color)
                        b.box(v(x+.56,y+.747,6.66),(2.321,.195,1.79),F[6])
                        for j in range(5):
                            b.box(v(x+.538,y+.868,6.019+j*.306),(2.072,.232,.177),F[8],(.094,0,0))
                        for j in range(3):b.box(v(x-1.25+j*.291,y+.734,5.479),(.189,.141,.281),w['Saffron'])
                    elif slot==2:
                        p=v(x,y,6.31)
                        g.rod(p-V(Y)*.678,p+V(Y)*1.38,1.739,F[2],16)
                        b.ring(v(x,y+1.363,6.31),Y,1.797,.414,.33,F[8],20)
                        b.ring(v(x,y+1.435,6.31),Y,1.367,.174,.273,w['Saffron'],18)
                        for j in range(3):
                            b.box(v(x,y+1.593,6.31),(.152,.186,2.298),F[8],(0,pi*j/3,0))
                    if k%4==2:
                        rib((x-2.1,y,-8.78),(x+1.91,y,-4.03),.343,F[0],.681)
                        rib((x+1.91,y,-8.78),(x-2.1,y,-4.03),.327,F[8],.511)
                    else:
                        b.box(v(x,y-.27,-6.72),((width-4.)/n-.282,.36,3.467),F[2] if k%2 else F[8])
                        b.box(v(x,y,-6.041),(2.62,.23,.122),F[3] if k%3 else w['Cold'])
            # Segmented shoulder armour carries distinct inset service plates.
            n=max(3,int(width/7.25))
            for j in range(n):
                t=(j+.5)/n;x=lo+width*t
                y=beam+.288*math.sin(pi*t)
                mat=color if j%5 else w['Cobalt']
                b.box(v(x,y+.229,10.26),(width/n-.369,.434,1.616),mat)
                b.box(v(x,y+.478,10.762),(width/n-.721,.11,.197),F[0])
                for k in range(4):
                    b.box(v(x+(-1.59+.408*k),y+.473,9.944),(.229,.098,.472),F[3] if j%3==1 else F[2],(0,.28,0))
                # Slanted load ribs tie down the shoulder instead of a repeated clerestory.
                if j and j<n-1:
                    a=high-1.243
                    rib((x-1.16,y+.688,11.62),(x,15.75,13.79),.491,F[2],.914)
                    rib((x,15.75,13.79),(x,12.257,a+.09),.612,F[0],1.118)
                    rib((x,12.257,a+.09),(x,7.62,high-.152),.51,F[8],1.088)
                    rib((x+.531,15.69,13.94),(x+.531,12.414,a+.098),.101,w['Saffron'])
                    b.box(v(x,12.273,a+.296),(1.344,.911,.823),F[8])
            # Collector rails run between the collars along the top on the longer cells.
            if width>31.:
                for j in (0,1):
                    shop.pipe(g,[v(lo+width*f,9.13+j*.882,z0) for f,z0 in
                        [(.119,14.611),(.24,high-.019),(.77,high-.019),(.86,14.7)]],
                        .291 if j else .338,w['Brass'] if j else F[0],10)
        shop.attach(g,tag+' / auxiliary services',tag,'HAB',.018)
        shop.attach(b,tag+' / equipment lids',tag,'JACKET',.033)
    # Detailing along the inside of the D07 move. Sill plates, anti-slip
    # bars, guide rails, junction covers, manual release and pressure windows.
    base=frames10=deck_roots[7,6]
    # Terminate the rail before the local D07 interlock
    # (its orange indicators extend to X=31.252 at final preload).
    for group,x0,x1 in ((base,24.677,31.151),(deck_roots[7,7],32.763,53.)):
        g=Parts();b=Parts()
        for side in [-1.,1.]:
            x0_=x0 if x0<32 else 36.692
            g.box(((x0+x1)/2,side*1.267,.046),(x1-x0,.092,.018),w['Saffron'])
            for h in (.236,1.313,2.993):
                g.rod((x0_,side*1.609,h),(x1-.733,side*1.609,h),.052,F[8],10)
                for j,x in enumerate(np.arange(x0_+.262,x1,.869)):
                    g.box((x,side*1.54,h),(.066,.166,.144),F[0])
                    if j%3==0 and h<.33:g.box((x,side*1.456,h),(.097,.022,.054),w['Flow'])
            g.box(((x0_+x1)/2,side*1.667,3.251),(x1-x0_,.414,.626),F[2])
            for j,x in enumerate(np.arange(x0_+.208,x1,.764)):
                g.box((x,side*1.432,3.184),(.711,.054,.551),F[8] if j%3 else F[0])
                g.box((x,side*1.417,3.245),(.567,.058,.294),w['Ceramic'] if j%2 else F[1])
                g.box((x+.184,side*1.387,3.107),(.132,.034,.049),w['Brass'])
            for j,x in enumerate(np.arange(x0+.406,x1-.48,1.423)):
                b.box((x,side*.693,.012),(1.394,1.041,.023),F[0] if j%2 else F[2])
                for k in range(6):
                    b.box((x-.41+k*.144,side*1.011,.025),(.038,.242,.008),F[6])
            for j in range(2):
                y=side*(1.039+.187*j)
                g.rod((x0,y,3.553),(x1,y,3.553),.083, F[8] if j else w['Saffron'],9)
            for x in np.arange(x0+.18,x1-.273,1.541):
                b.box((x,side*1.05,3.459),(.184,.872,.127),F[0])
                b.box((x,side*.923,3.393),(.127,.451,.063),w['Cold'])
        shop.attach(g,'D07 / rail clips and power boxes',group,'INTERIOR',.012)
        shop.attach(b,'D07 / grooved floor, strip lamps',group,'INTERIOR',.006)
    # Two permanently exposed pneumatic cylinders retract the locks
    # into the side walls. Rotor slots flank the observation window.
    for leaf in tuple(bpy.context.scene.objects):
        if not leaf.name.startswith('07-08-X / pressure leaf'):continue
        side=1 if leaf.name.endswith('001') else -1
        g=Parts()
        # Faceplate mated to the recessed 32.654 m sliding cassette.
        x=32.616
        def slab(y,z,width,height,thick,depth,mat):
            g.box((x-depth*.466,side*y,z+.06),(thick*.466,width,height),mat)
        slab(.712,1.515,1.344,2.868,.059,.038,F[2])
        slab(.704,1.041,1.187,1.793,.046,.069,F[1])
        slab(.704,2.357,1.176,.701,.047,.076,w['Cobalt'])
        slab(.704,2.362,.856,.393,.049,.111,F[6])
        slab(.704,2.372,.812,.356,.051,.14,F[5])
        slab(.702,1.578,.952,.117,.046,.109,w['Saffron'])
        slab(.107,1.428,.11,2.592,.075,.108,F[8])
        slab(.201,1.428,.041,2.592,.072,.108,w['Saffron'])
        for j in (0,1):
            slab(.723,.467+j*.709,.564,.426,.05,.106,F[2])
            for k in range(5):slab(.722,.32+j*.709+.075*k,.516,.038,.04,.14,F[8])
        for yy in (.30,1.116):
            for zz in (.257,.797,1.75,2.734):
                g.rod((x-.066,side*yy,zz+.06),(x-.031,side*yy,zz+.06),.041,w['Brass'],8)
        shop.attach(g,'Door / glazed leaf overlay',leaf,'HATCH',.007)
    # The D07 controls belong to the aft vestibule. Mount their backs
    # against the aft web so a moving BIO sleeve cannot cross a handle.
    group=deck_roots[7,6];g=Parts()
    for side in (-1.,1.):
        g.box((31.706,side*1.497,1.586),(.036,.121,2.97),F[8])
        g.box((31.594,1.406*side,1.58),(.19,.203,3.019),F[0])
        for j in range(10):
            z=.277+j*.284
            g.box((31.491,1.406*side,z),(.071,.159,.239),F[8] if j%3 else F[2])
            g.box((31.439,1.407*side,z),(.042,.052,.144),w['Cold'] if j%2 else w['Arc'])
        g.box((31.426,side*1.431,1.414),(.212,.223,.667),F[2])
        g.box((31.299,side*1.431,1.424),(.058,.181,.341),F[5])
        for j in range(3):g.box((31.267,side*1.426,1.348+j*.079),(.03,.124,.028),w['Flow'])
    g.box((31.561,0,3.038),(.21,2.791,.344),F[2])
    g.box((31.426,0,3.037),(.104,1.989,.251),F[6])
    shop.type(group,'Seal 07',(31.362,0,3.05),'D07    /    COMPUTE     08',.135,w['Ceramic'],(-1,0,0))
    def lights(name,color,levels):
        m=material(name,color,0,.212,.0)
        m.cycles.emission_sampling='NONE'
        m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.005,.021,.024,1.)
        lamp=emiss(m)
        for t,r in levels:
            lamp.default_value=r;lamp.keyframe_insert(data_path='default_value',frame=1+t*60)
        return m
    amber=lights('Cabin 07 / pressure checks',(1.,.354,.12),[(0,2.3),(22.21,2.5),(22.27,.049)])
    ready=lights('Cabin 07 / clear',(.117,1.,.688),[(0,.01),(22.25,.01),(22.31,5.71),(22.54,2.87)])
    for side in (-1,1):
        for j in range(5):g.box((31.438,(1.075+j*.052)*side,3.),(.062,.031,.117),amber)
        g.box((31.409,.0+side*.611,2.826),(.069,1.012,.051),ready)
    shop.attach(g,'D07 / pressure check indicators',group,'INTERIOR',.013)
    # Service tags and sleeves on the tank assembly.
    for side in 'PS':
        s=sign(side)
        for j in (1,2):
            key=f'T{j}-{side}';x,y,z=shop.plan.nodes[key]['pos'];R=7.88
            g=Parts();b=Parts()
            for k in range(12):
                a=tau*k/12.
                if k in (0,6,9):continue
                def pt(dx,rho,angle):return V((x+dx,y+s*rho*cos(angle),z+rho*sin(angle)))
                for q in [-1,1]:
                    g.rod(pt(q*3.81,R+.109,a),pt(q*13.721,R+.109,a),.178,F[8],thick=.113)
                    g.rod(pt(q*7.01,R+.169,a-.141),pt(q*6.17,R+.169,a+.141),.087,F[0],thick=.143)
                if k in (1,2,11):
                    for q in [-1,1]:
                        u=q*10.72
                        centre=pt(u,R+.362,a)
                        b.box(centre,(3.206,.599,1.692),F[2],(a*s,0,0))
                        b.box(pt(u,R+.716,a),(2.787,.181,1.332),w['Ceramic'],(a*s,0,0))
                        b.box(pt(u-.62,R+.842,a),(.849,.087,.808),w['Cobalt'],(a*s,0,0))
                        for k2 in range(3):
                            b.box(pt(u+.534+k2*.211,R+.842,a),(.136,.084,.78),w['Saffron'],(a*s,0,0))
            for q in (-1.,1.):
                for u in (5.721,6.69,13.82):
                    b.ring((x+q*u,y,z),X,R+.269,.49,.674 if u<6. else .23,F[0] if u!=6.69 else F[3],52)
                for angle in (.221,-.569):
                    for dy in (.19,.461):
                        route=[pt(q*t,R+h,angle+dy*.114) for t,h in [(6.68,.191),(8.12,.602),(12.452,.622),(14.24,.102)]]
                        shop.pipe(g,route,.108,w['Brass'] if dy<.2 else F[8],10)
            for x1 in (-14.,14.):
                g.rod((x+x1,y,z+R),(x+x1,y,z+R+2.92),.22,F[2],10)
                b.box((x+x1,y,z+R+2.894),(.691,.661,.347),w['Saffron'])
            g.rod((x-14.,y,z+R+2.78),(x+14.,y,z+R+2.78),.154,F[8],9)
            shop.attach(g,key+' / vacuum break collars',key,'MASS')
            shop.attach(b,key+' / gauges and locks',key,'MASS',.037)
