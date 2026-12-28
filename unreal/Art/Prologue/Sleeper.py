"""Hush / individual thermoregulated berths. Every insert, including the
close-up, is derived from this same master. Local -X is toward the aisle.
"""
def dielectric8():
    m=material('Indigo filter / privacy',(.021,.104,.123),.138,.229,coat=.633)
    p=m.node_tree.nodes['Principled BSDF']
    p.inputs['Coat Roughness'].default_value=.163
    n,link=graph(m)
    v=n('TexCoord').outputs['Generated']
    h=n('SeparateXYZ',{0:v}).outputs[2]
    frost=n('TexNoise',{'Vector':v,'Scale':5.83,'Detail':3.,'Roughness':.563})
    vein=n('Math',{0:frost.outputs[0],1:.31,2:h},operation='MULTIPLY_ADD')
    ramp=n('ValToRGB',{0:vein.outputs[0]})
    ramp.color_ramp.interpolation='B_SPLINE'
    ramp.color_ramp.elements[0].color=(.061,.235,.236,1)
    ramp.color_ramp.elements[1].color=(.018,.069,.103,1)
    ramp.color_ramp.elements.new(.495).color=(.029,.098,.143,1)
    link(ramp.outputs[0],p.inputs['Base Color'])
    rough=n('MapRange',{'Value':frost.outputs[0],'From Min':.237,'From Max':.76,'To Min':.137,'To Max':.296})
    link(rough.outputs[0],p.inputs['Roughness'])
    return m
visor=dielectric8()
# Measured sections (z, half width, fore projection, aft projection).
# The crown returns all the way to the neck of the air handler. There is
# no sphere or independent helmet slipped over the occupant in a close-up.
berth8=((-1.164,.181,.21,.149),(-1.145,.254,.291,.221),(-1.098,.331,.355,.268),
        (-1.024,.384,.409,.294),(-.881,.43,.443,.326),(-.56,.476,.465,.34),
        (-.237,.521,.49,.353),(-.09,.539,.512,.361),(.082,.562,.543,.37),
        (.148,.571,.564,.379),(.33,.578,.587,.373),(.551,.556,.59,.367),
        (.718,.528,.563,.35),(.878,.488,.514,.31),(.965,.437,.457,.291),
        (1.018,.361,.39,.264),(1.058,.268,.34,.22),(1.097,.114,.167,.128),
        (1.106,.052,.086,.062))
def section8(z):
    for a,b in zip(berth8,berth8[1:]):
        if z<=b[0]:return [tween(i,j,(z-a[0])/(b[0]-a[0])) for i,j in zip(a[1:],b[1:])]
    return berth8[-1][1:]
def skin8(a,z,pad=0.):
    w,h,d=section8(z)
    return V((-.023-(h+pad if cos(a)>0 else d+pad)*cos(a),(w+pad)*sin(a),z))
def band8(g,low,high,pad,mat,start=-pi,end=pi,steps=54,loops=0):
    layers=sorted(set([low,high]+[row[0] for row in berth8 if low<row[0]<high]+
                      [tween(low,high,i/(loops+1)) for i in range(1,loops+1)]))
    loops8(g,[[skin8(tween(start,end,i/steps),z,pad) for i in range(steps+1)] for z in layers],mat,False,True,open_sides=True)
def sleeve8(g,a0,a1,z0,z1,pad,thick,mat,steps=16):
    for j in range(steps):
        a,b=tween(a0,a1,j/steps),tween(a0,a1,(j+1)/steps)
        g.geo([skin8(phi,z,r) for r in (pad,pad+thick) for z in (z0,z1) for phi in (a,b)],
              [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],mat)
def isolate8():
    # The wall hardware carries the patient. A cleanable floor remains under the toe.
    frame=axis('Cradle')
    B=Parts();F=Parts();E=Parts()
    for x,y,z,d,w,h,r,m in [(.641,0,1.61,.412,1.516,3.187,.296,opal),(.43,0,1.68,.256,1.338,2.91,.498,duck),
         (.311,0,1.73,.119,1.266,2.594,.459,cove),(.245,0,1.43,.097,1.041,2.141,.429,canvas),
         (.262,0,2.854,.29,1.49,.481,.184,bone),(.097,0,2.873,.071,1.021,.27,.131,duck)]:
        pill8(B,(x,y,z),(d,w,h),r,m,0)
    for z,x,w,d,t,m in [(.048,-.053,1.434,1.56,.084,seal),(.127,-.034,1.4,1.52,.119,cove),
                         (.197,-.044,1.359,1.477,.057,bronze),(.229,-.049,1.396,1.522,.047,opal),
                         (.262,.029,1.19,1.272,.043,spruce)]:
        pill8(B,(x,0,z),(d,w,t),w*.317,m)
    for z,x,w,r in [(2.64,-.108,.946,.061),(.154,-.786,.644,.043)]:
        pill8(F,(x,0,z),(.07,w,r),r*.41,seal,0)
        pill8(E,(x-.039,0,z),(.011,w*.867,r*.401),r*.18,filament8,0)
    # Closed-loop supply and return, condensate sight glass & insulated couplers.
    for k in (-1,1):
        y=k*.648
        B.rod((.366,y,.266),(.366,y,2.609),.094,opal,20)
        for z,delta in ((.586,-.52),(1.912,-.23)):
            a=V((.384,y,z+.162));b=V((delta,.453*k,z-.086))
            B.rod(a,b,.084,cove,18)
            F.rod(a,a.lerp(b,.6),.091,bronze,18)
            F.rod(b-V((0,.12,0)),b+V((0,.12,0)),.083,opal,16)
            for i in range(4):F.ring(a.lerp(b,.12+.083*i),b-a,.098,.013,.017,seal,16)
        for i in range(2):
            q=.031*i
            pipe8=radiused8([(.39,y,2.767),(.16-q,y,2.73),(.091-q,.742*k,2.476),
                (.152-q,.751*k,2.172),(.191-q,.751*k,1.884),(.115-q,.726*k,1.476),
                (.086-q,y,1.239),(.198,y,.879)])
            polyline('Humidity / circulation',pipe8,.019 if i else .027,bronze if i else spruce,frame)
        for j in range(12):
            pill8(F,(.208,k*.66,2.088+.035*j),(.208,.227,.02),.009,seal,0,4)
        # Flexible gasket has a deliberately different surface from the shroud.
        pill8(B,(.019,y,1.381),(.336,.211,1.137),.089,opal,0)
        pill8(B,(-.159,y,1.375),(.067,.143,.93),.683,duck,0)
        pill8(E,(-.196,y,1.376),(.019,.026,.714),.013,status8,0)
        for j in range(3):
            F.rod((-.174,y,.972+j*.039),(-.212,y,.972+j*.039),.015,bronze,12)
    tub=axis('Isolation tub',(-.072,0,1.431),frame)
    tub.rotation_euler=(0,.344,0)
    shell=Parts();liner=Parts();sealpack=Parts();glazing=Parts();rails=Parts()
    # A fabric cocoon below the shoulder, raised ceramic seams, an opaque
    # aft support and a single compound-curvature front laminate.
    band8(shell,-1.164,.073,.0,bone,steps=72)
    band8(shell,.073,1.106,0,opal,1.201,tau-1.201,53)
    band8(glazing,.073,1.106,0,visor,-1.201,1.201,69)
    for z,depth,w,h,m in [(-1.169,.029,.206,.231,duck),(1.106,.012,.065,.087,duck)]:
        shell.lathe((-.033,0,z),Z,[(-depth,w),(depth,h)],m,48)
    band8(sealpack,.044,.093,.011,seal)
    band8(sealpack,.059,.082,.014,bronze)
    band8(sealpack,.084,.101,.008,opal)
    band8(sealpack,1.006,1.037,.013,duck)
    band8(sealpack,1.032,1.047,.016,bronze)
    band8(sealpack,-1.091,-1.014,.021,duck)
    band8(sealpack,-1.084,-1.063,.024,bronze)
    for k in (-1,1):
        # A longitudinal lock fork, hinge bearings, manual latches and cable strain relief.
        for angle,radius,material8,shift in [(1.217,.034,seal,.019),(1.244,.024,bronze,.041),
                  (1.146,.019,opal,.025),(1.073,.009,status8,.017)]:
            path8=[skin8(k*angle,row[0],shift) for row in berth8 if .081<=row[0]<1.105]
            polyline('Canopy • continuous lip',radiused8(path8,2),radius,material8,tub)
        for z in (.212,.798):
            loc=skin8(k*1.49,z,.006)
            rails.lathe(loc,(0,k,0),[(-.068,.108),(.013,.117),(.033,.102),(.044,.086)],duck,28)
            for h,r,m in [(.044,.081,bronze),(.052,.061,opal),(.058,.029,seal)]:
                rails.rod(loc+V((0,h*k,0)),loc+V((0,(h+.012)*k,0)),r,m,24)
            for j in range(4):
                theta=pi*j/2
                p=loc+V((.046*cos(theta),.068*k,.046*sin(theta)))
                rails.rod(p,p+V((0,.006*k,0)),.007,bronze,8)
        for j in range(6):
            z=-.916+j*.119
            radius=section8(z)[0]
            for a,b in [(.826,1.184),(1.216,1.446)]:
                sleeve8(liner,a*k,b*k,z,z+.109,.007,.011,canvas if j%3 else opal,5)
        for z in (-.626,-.181):
            a=skin8(1.134*k,z,.038)
            railTilt=(0,0,-.912*k)
            pill8(rails,a,(.112,.121,.149),.033,duck,0)
            rails.box(a+V((-.033,.041*k,0)),(.057,.121,.094),mango,railTilt)
            rails.box(a+V((-.041,.071*k,-.019)),(.022,.091,.014),seal,railTilt)
        # A floating diagnostic ribbon follows the glass, not the wall bay.
        for j in range(11):
            z=.196+j*.023
            band8(sealpack,z,z+.009,.01,status8 if j<6 else bronze,.828*k,.916*k,6)
        for a,r,m in ((.859,.013,spruce),(.898,.006,bronze)):
            polyline('Lower casing • piping',radiused8([skin8(k*a,row[0],.014)
                         for row in berth8 if -1.10<row[0]<=.149],2),r,m,tub)
        # Lateral thermal intake and cartridge seat.
        for i in range(2):
            z=-.94-i*.071
            sleeve8(liner,.266*k,.734*k,z,z+.029,.01,.01,seal,11)
            for j in range(9):
                a=(.293+j*.048)*k
                sleeve8(liner,a,a+.014*k,z,z+.029,.02,.003,bronze,1)
    # The quilted foot end is serviceable from the side. A recessed round
    # water coupling replaces a protruding drawer on the centre of the case.
    for z,mat,pad in [(-.943,duck,.007),(-.926,bronze,.009)]:
        band8(liner,z,z+.009,pad,mat,-.82,.82,32)
    for i in range(-7,8):
        a=i*.082
        band8(liner,-.912+.073*abs(i)/7.,-.471,.006,canvas if i%2 else opal,a-.038,a+.038,4)
    for k in (-1.,1.):
        for angle,radius,m,offset in [(.826,.021,seal,.014),(.805,.009,status8,.036),(.734,.02,opal,.026)]:
            pts8=[skin8(angle*k,row[0],offset) for row in berth8 if -1.08<=row[0]<=.081]
            polyline('Thermal divider',radiused8(pts8,2),radius,m,tub)
        for j in range(5):
            z=-.724+j*.058
            band8(liner,z,z+.012,.022,bronze,.559*k,.698*k,6)
    rails.lathe((-.508,0,-.698),(-1,0,0),[(-.054,.115),(.002,.129),(.011,.128),(.021,.094)],duck,48)
    for offset,r,t,m in [(.023,.097,.007,bronze),(.028,.087,.006,print8),(.029,.066,.008,seal)]:
        rails.ring((-.508-offset,0,-.698),X,r,t,.012,m,48)
    rails.rod((-.536,0,-.698),(-.541,0,-.698),.041,opal,32)
    rails.box((-.546,0,-.698),(.01,.05,.012),spruce)
    rails.box((-.546,0,-.698),(.011,.012,.05),spruce)
    # The diagnostic screen is a slim recessed bridge between two side locks,
    # not a box mounted on the pressure glass.
    for x,z,w,d,h,r,m in [(-.474,-.166,.672,.14,.363,.147,duck),(-.539,-.166,.634,.061,.351,.117,bronze),
                            (-.566,-.166,.628,.027,.342,.113,cove)]:
        pill8(rails,(x,0,z),(d,w,h),r,m,0)
    ui=Parts()
    arrayplate(ui,-.578,0,-.154,.48,.191,'VITALS    /    OXYGEN','wave',tub,keylit if dormant else mint)
    for k in range(5):
        pill8(ui,(-.584,-.161+k*.034,-.301),(.021,.029,.012),.005,seal,0,5)
        pill8(ui,(-.597,-.161+k*.034,-.301),(.009,.018,.006),.003,keylit if k<3 else thin,0,4)
    if not over:label((-.599,.115,-.301),'R E S E R V E    /    0 1',.019,print8,tub)
    ui.put('Biomonitor / 2 channels',tub,.00023,1)
    for q,name8,bead in [(B,'Flight cradle / thermal frame',.008),(F,'Oxygen and water',.0014),(E,'Status',.0011)]:
        q.put(name8,frame,bead,2)
    for q,name8 in [(liner,'Soft wall / thermal baffle'),(shell,'Poured medical composite'),(sealpack,'Seal pack'),(glazing,'Sun screen')]:
        obj=q.put(name8,tub)
        if q==glazing:obj.data.polygons.foreach_set('use_smooth',[True]*len(obj.data.polygons))
        if q==shell:
            for z in obj.data.polygons:
                z.use_smooth=len(z.vertices)==4
    rails.put('Thermal locks',tub,.0026,2)
    return frame
