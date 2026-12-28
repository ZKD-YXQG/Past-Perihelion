"""Axial dry-break coupling at TAP1-P, laid out in the pump frame."""
# SPDX-License-Identifier: MIT
def spool10(shop,line):
    w=shop.tint
    x,y,z=-91.52,-28.,-13.82
    group=axis('CP 171 / interlocked dry break',(x,y,z),mounts10['frame'])
    group['Stage']='Joint';group['Address']=line['id']
    g,l,t=Parts(),Parts(),Parts()
    gold=w['Brass'];white=w['Ceramic'];rubber=F[6];nickel=w['Nickel'];orange=w['Saffron']
    def ring(g,a,r,h,width,m):
        g.ring((a,0,0),X,r,width,h,m,44)
    def radial(x,r,t):return (x,r*cos(t),r*sin(t))
    # Parent line supplies both retracted halves. Positive X is the inlet.
    g.lathe((0,0,0),X,[(-13.65,.563),(-3.91,.563),(-3.621,.721),(-2.283,.721),
            (-2.283,.472),(-13.65,.472)],orange,36,True)
    g.lathe((0,0,0),X,[(.079,.612),(.079,.931),(.46,.931),(.789,1.046),
            (1.534,1.046),(2.147,.834),(2.621,.593),(3.129,.563),(8.52,.563),
            (8.52,.472),(.47,.472)],nickel,48,True)
    g.rod((.689,0,0),(.793,0,0),.549,rubber,36)
    g.rod((-2.94,0,0),(-2.66,0,0),.489,rubber,36)
    for u in (-5.124,-4.649,3.65,4.122,6.9):
        ring(g,u,.652,.124,.156,gold if u<0 else F[2])
    for u in (-3.713,-2.907,-2.71,-2.556,2.4,2.254,1.931,1.664,.694,.36,.174):
        r=.94 if u<0 or u>2.3 else .989 if u<.49 else 1.127
        ring(g,u,r,.096,r-.615,F[8] if u<0 else F[0])
    for u in np.arange(-3.591,-2.99,.097):
        ring(g,u,.881,.061,.174,gold)
    for u in np.arange(4.31,6.04,.435):
        ring(g,u,.588,.166,.046,orange)
    for u in (.22,.411,.673,1.431):
        ring(g,u,1.024 if u<.61 else 1.1,.089,.18,w['Cobalt'])
    # Saddle straps on two ends connect a small support rail to the blind pipe.
    for u in (-3.53,2.117):
        ring(g,u,1.161,.46,.394,F[2])
        g.rod((u,0,-.916),(u,0,-5.931),.348,F[8],thick=.601)
        g.rod((u,0,-4.418),(u,3.,-6.),.241,F[2],thick=.319)
        g.box((u,0,-5.938),(.91,1.122,.43),orange)
    g.box((-.66,0,-6.096),(13.47,.88,.451),F[0])
    for j in range(12):
        a=tau*j/12.
        for v in (.491,1.571,-2.617):
            r=1.099 if v==1.571 else .967 if v>0 else .874
            g.rod(radial(v-.16,r,a),radial(v+.16,r,a),.059,nickel,6)
        g.rod(radial(1.04,1.084,a),radial(1.448,1.084,a),.144,F[2],thick=.173)
    # Lock sleeve travels inside the socket. A loose collar can only turn
    # once the captured male spigot has reached the face.
    l.lathe((0,0,0),X,[(-3.081,.682),(-.817,.682),(-.616,.799),(-.107,.799),
        (-.107,.584),(.614,.584),(.661,.533),(.661,.489),(-3.081,.489)],nickel,48,True)
    ring(l,-.691,.873,.432,.325,gold)
    for u in (-.112,.164,.273,.453):ring(l,u,.611,.072,.09,F[6])
    for u in (-.95,-1.634,-1.801):ring(l,u,.751,.087,.142,F[2])
    ring(t,-.24,1.013,.941,.126,F[0]);ring(t,-.276,1.096,.432,.097,orange)
    for u in (-.67,.152):ring(t,u,1.109,.092,.144,nickel)
    for j in range(18):
        a=tau*j/18.
        t.box(radial(-.202,1.097,a),(.47,.092,.159),gold if j%3 else F[2],(a,0,0))
        if j%3:continue
        t.rod(radial(-.62,1.083,a),radial(.36,1.083,a),.144,white,thick=.239)
        t.rod(radial(.258,1.083,a),radial(.467,.958,a+.079),.111,white,thick=.211)
    g.box((1.369,-.847,.815),(.764,.348,.633),F[2],(-.27,0,0))
    g.box((1.375,-1.046,.849),(.693,.052,.422),F[6],(-.27,0,0))
    font('CP-171 • stamp',(1.377,-1.161,.811),'CP 171',.151,white,(pi/2-.27,0,0),group)
    for k in (-1.,1.):
        g.rod((1.381+k*.307,-1.087,.812),(1.381+k*.307,-1.124,.812),.027,nickel,6)
    status=material('CP-171 / powered',(.103,.914,.611),.173,.167,.0)
    status.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.007,.047,.038,1.)
    status.cycles.emission_sampling='NONE'
    for f,power in [(0,0),(47.422,0),(47.502,5.114),(47.74,3.2)]:
        keyframe=1+60*(18.6+(f-43.8)*.62 if f else 0)
        lamp=emiss(status);lamp.default_value=power
        lamp.keyframe_insert(data_path='default_value',frame=keyframe)
    for j in range(6):
        g.box((1.141+j*.091,-1.089,.952),(.071,.063,.096),status,(-.27,0,0))
    for h in (-1.,1.):
        # Low-voltage continuity loop and four curved steel conduit clamps.
        shop.pipe(g,[V((2.24,-.721,h*.36)),V((2.65,-1.11,h*.411)),V((3.33,-1.11,h*.478)),
                     V((4.01,-.789,h*.33)),V((5.11,-.45,h*.3))],.071,gold,10)
        for j in range(3):
            g.rod((3.689+j*.62,-.14,.313*h),(3.689+j*.62,-.72,.414*h),.076,F[0],8)
    shop.valve(g,(-6.2,0.,0.),X,.549,orange)
    fixed=shop.attach(g,'CP171 / pressure-seat and sensor',group,'MASS',.009,tag=line['id'])
    fixed['From']=line['src'];fixed['To']=line['dst'];fixed['OD m']=line['r']*2;fixed['Shutoff']=True
    plunger=shop.attach(l,'CP171 / transfer stem',group,'MASS',.014)
    collar=shop.attach(t,'CP171 / keyed dogs',group,'MASS',.014)
    for f,dx in [(43.8,-1.668),(44.28,-1.668),(44.64,-1.51),(45.881,-.097),(46.123,0.)]:
        for ob in (plunger,collar):pos(ob,(dx,0.,0.),1+60*(18.6+(f-43.8)*.62))
    for f,angle in [(46.123,0.),(46.263,.047),(47.106,.68),(47.328,.702)]:
        kv(collar,'rotation_euler',(angle,0.,0.),1+60*(18.6+(f-43.8)*.62))
    light('CP-171 / service lamp',(-91.42,-32.46,-11.91),(-91.52,-28.,-13.86),(.814,.92,1.),223.,3.28,'AREA',1.,parent=dock)
    light('CP-171 / warm edge',(-93.27,-27.92,-11.11),(-91.81,-28.,-13.82),(1.,.609,.372),112.,1.73,'AREA',.93,parent=dock)
