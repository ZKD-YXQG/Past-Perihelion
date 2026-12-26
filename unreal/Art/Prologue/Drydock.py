"""ASTERIA | geostationary works · installation of pressure barrels, hull and thrusters."""
load('Terra')
sky(.94,78.,-8)
s.view_settings.exposure=.33
s.render.use_motion_blur=False
s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1
s.cycles.glossy_bounces=2;s.cycles.sample_clamp_direct=34
optics(.81,.32,.046)
ship=axis('ASTERIA   /   PP-07')
old,F=ark(ship)
D,H,Night,rust,red,window,ebony,led,steel,redcoat,bay,cell=F
ochre=alloy('Dock • thermal barrier',(.54,.213,.037),.52,.363,8.,.019)
chalk=alloy('Dock • aerogel enamel',(.673,.678,.647),.51,.336,12.,.011)
reveal=material('Anchor lights',(.82,.936,1.),.04,.214,14.)
actinic=material('Welding arc',(.267,.624,1.),0,.19,46.)
spark=material('Metal splash',(1.,.34,.057),.31,.277,23.)
for lamp in (reveal,actinic,spark,led,bay,red):lamp.cycles.emission_sampling='NONE'
# Retain the actual groups from the modelling source, including intact pressure collars.
def assemble():
    old.hide_render=True
    with bpy.data.libraries.load(str(root/'Art/Asteria.blend')) as (src,dst):
        dst.collections=[k for k in src.collections if k in ('common','deck','flight','whole')]
    # The Blender source also contains a grounded version using a different basis for the deck.
    master=next(q for c in dst.collections for q in c.objects if q.name.startswith('00 longitudinal'))
    bpy.context.view_layer.update()
    inv=master.matrix_basis.inverted()
    drive=axis('Main drive · pneumatic carriage',parent=ship)
    bow=axis('Ablation shield · jack screws',parent=ship)
    mid=axis('Pressurised barrels',parent=ship)
    stabilizer=axis('Radiator packages',parent=ship)
    cargo=axis('Water shielding · cargo',parent=ship)
    pods=[axis(f'Vector {i+1:02}',parent=drive) for i in range(6)]
    for c in dst.collections:
        for part in c.objects:
            if part.type!='MESH':continue
            k=int(part.name[:2])
            base={1:bow,13:bow,2:mid,3:mid,4:stabilizer,7:drive,9:cargo,10:mid,11:mid}.get(k,ship)
            if k==6 and 'rail' in part.name:base=mid
            if k==8:base=pods[int(part.name.split('chamber ')[1][:2])]
            data=part.data
            old_slots=[m['slot'] for m in data.materials]
            for i,slot in enumerate(old_slots):data.materials[i]=F[slot]
            data.transform(M.Scale(.01,4) @ inv @ part.matrix_basis)
            o=ob('YARD   /   '+part.name,data,base)
            if shot=='weld':
                # Outboard tie bar and flight lights are fitted after the seam inspection.
                if k==7:o.hide_render=True
                if base==pods[2]:
                    lamps={j for p in data.polygons if old_slots[p.material_index]==10 for j in p.vertices}
                    for j in lamps:
                        v=data.vertices[j];v.co.y=-39.3+.83*(v.co.y+39.3);v.co.z=9.7+.83*(v.co.z-9.7)
    def rail(parent,vector,start,end):
        kcurve(parent,'location',lambda t:V(vector)*(1.-smooth((t-start)/(end-start))),40)
    if shot=='foundry':
        rail(mid,(0,0,119),-.02,.69);rail(stabilizer,(-4,139,38),.22,.917)
        rail(bow,(198,0,0),.03,.822)
        rail(cargo,(0,-103,-42),.32,.98)
        rail(drive,(-177,0,0),.12,.942)
        for i,item in enumerate(pods):
            x,y,z,r=bell[i]
            rail(item,(-44-i*5.3,y*.57,z*.52),.3+i*.064,.85+i*.069)
    if shot=='weld':
        for i,item in enumerate(pods):
            x,y,z,r=bell[i]
            rail(item,(-44-i*5.3,y*.57,z*.52),(.3+i*.064-1)*1.33,(.85+i*.069-1)*1.33)
    return mid,bow,drive,stabilizer,pods,cargo
# Axially symmetric service rail with two mechanically independent frames.
def truss(a,b,width,n,trim=steel):
    g=Parts();a,b=V(a),V(b);d=b-a
    y=d.orthogonal().normalized()*width*.5;z=d.normalized().cross(y)
    legs=[y+z,-y+z,-y-z,y-z]
    for j,v in enumerate(legs):
        u=legs[(j+1)%4]
        g.rod(a+v,b+v,width*.064,trim,8)
        for i in range(n):
            p=a+d*(i/n);q=p+d/n
            g.rod(p+v,p+u,width*.039,D,6)
            g.rod(p+(u if i%2 else v),q+(v if i%2 else u),width*.028,H,6)
            g.rod(p+v,p+v+d/(6*n),width*.076,ochre if i%4==0 else D,8)
            if i%3==0:g.box(p+v,(width*.207,)*3,ebony)
    return g
def yard():
    gantry=axis('KEPLER   /   assembly dock 03')
    def rail(*args):return truss(*args).put('Spine · web',gantry)
    rail((-344,65,-82),(327,65,-82),15,43,H)
    rail((-316,32,-73),(306,32,-73),5.8,64)
    rail((-365,76,-98),(354,76,-98),4.3,57)
    d=Parts()
    for j in range(15):
        x=-310+43.8*j
        rail((x,64,-82),(x,0,-67),6.41,7)
        d.box((x,27,-72),(6.7,14.,5.9),H)
        for k in range(7):
            d.box((x+2.7,21.5+1.86*k,-72),(1.66,1.66,4.9),D)
            d.rod((x+1.8,21.5+1.86*k,-69),(x+1.8,21.5+1.86*k,-65.8+.4*(k%3)),.52,steel,8)
        for h in range(5):
            z=-94.+h*.56
            d.rod((x-22,59,z),(x+22,59,z),.211,D if h%2 else H,8)
            d.box((x+h*5.,59,-93.25),(.384,1.12,4.3),H)
        if j%3==0:
            d.rod((x,11,-68),(x,11,-46),2.5,steel,12)
            d.ring((x,11,-51),Z,3.,.62,2.,ochre,14)
            d.box((x,10,-44),(16,13,4.),D)
            d.box((x,2.5,-44),(12,3,4.),ochre)
            d.box((x,1,-44),(9,.09,.28),reveal)
            for dy in [-9.,9.]:
                d.rod((x,11+dy,-67),(x,11+dy,-46),.64,D,9)
        d.box((x,4,-68),(3.,6.,6.),steel)
        d.box((x,.89,-67),(1.,.22,.88),bay if j%2==0 else reveal)
        for k in range(9):
            d.box((x-20+4.7*k,56,-79),(1.49,1.41,1.45),Night)
            d.box((x-20+4.7*k,55,-79),(.67,.93,.51),led if k%2 else D)
    for i,x in enumerate([-284,-190,-98,8,112,233,313]):
        crown=77+17*(i%3)
        rail((x,76,-82),(x,109,2),10,7)
        rail((x,109,2),(x,105,crown),8.,9)
        rail((x,112,crown),(x,38,crown),5.4,9)
        rail((x,108,crown-30),(x,59,crown),3.2,8)
        d.rod((x,109,crown-.5),(x,107,crown+27),.38,H,9)
        d.rod((x,107,crown+27),(x,107,crown+28),.42,red)
        for u in (-1,1):
            d.box((x+u*5,105,crown),(2,15,16.),D)
            for k in range(7):
                d.box((x+u*6.2,105,crown-6+1.98*k),(.79,12.,1.41),H if k!=2 else ochre)
        d.box((x,39,crown),(9.,15.,9.),ochre)
        d.box((x,38,crown-5.),(9.2,11.1,1.88),Night)
        d.box((x,38,crown-6.),(8.1,9.6,.34),reveal)
        for k in range(3):
            xx=x+3.1*k-3.1
            d.rod((xx,32,crown-1.),(xx,32,crown-16-.77*k),.19,steel,8)
            d.ring((xx,32,crown-16-.77*k),Z,.82,.62,2.,D,10)
        d.rod((x,105,27),(x+3,105,27),12,steel,12)
        d.ring((x+3.5,105,27),X,10.,2.9,1.1,ochre,24)
        for k in range(12):
            d.box((x+5.,106,20+1.48*k),(2.1,13.,1.04),D)
        if i%2==0:light('Yard flood',(x,32,crown-7),(x-20,7,0),(.61,.784,1),7450,13.,height=9.,parent=gantry)
        d.rod((x-23,73,-84),(x,102,14),1.,steel)
        d.rod((x+23,73,-84),(x,102,14),1.,steel)
    d.put('Kepler · counterweight and umbilicals',gantry,.048,1)
    # Unpressurised anchor works at both ends. Nothing encircles the habitable volume.
    for v in (-1,1):
        tower=Parts()
        x=v*353.
        rail((x,77,-98),(x,78,28),11.,12)
        for k in range(4):
            yy=78+k*15
            tower.lathe((x,yy,32),Y,[(-7.,6.),(-5.,9.),(5.,9.),(7.,6.)],chalk,24)
            for j in range(8):tower.ring((x,yy-4.5+j*1.3,32),Y,9.1,.46,.42,steel if j!=5 else ochre,26)
            for j in range(10):
                a=tau*j/10
                tower.box((x+9.1*sin(a),yy,32+9.1*cos(a)),(1.,3.9,1.),led if j%2 else bay,(0,a,0))
        tower.rod((x,78,-67),(x,78,88),4.1,D,18)
        tower.ring((x,78,88),Z,10.,7.,4.,H,22)
        tower.rod((x,78,90),(x,78,123),.49,steel)
        tower.rod((x,78,123),(x,78,125),.62,red)
        tower.put('Personnel transfer',gantry)
    return gantry
def crawler(location,base,index,flight=None):
    tug=axis('Pallet tug  %02d'%index,location,base)
    q=Parts()
    q.box((0,0,0),(8.81,6.7,5.3),D)
    for a in (-1,1):
        q.box((0,a*3.,0),(6.76,2.06,4.4),chalk)
        q.box((1.2,a*4.,0),(3.8,.31,2.),ochre)
        for d in (-1,1):
            z=d*2.32;y=a*2.77
            q.rod((-5,y,z),(5,y,z),.8,H,10)
            for i in range(3):
                q.ring((-3+3*i,y,z),X,.87,.31,.69,ebony,12)
            q.lathe((-5.8,y,z),X,[(-1.16,.89),(.36,.42),(1.,.82)],steel,18)
            q.rod((-7.01,y,z),(-6.98,y,z),.48,actinic,16)
            q.rod((3.5,y,z),(6.4,y,z),.21,steel)
            q.box((6.4,y,z),(.74,.66,.66),red if a<0 else reveal)
        q.box((2.84,0,a*2.61),(2.,3.18,.62),ebony)
        for k in range(8):q.box((1.91+.273*k,0,a*2.99),(.118,2.84,.28),steel)
    q.box((4.28,0,0),(.92,3.,3.),H)
    q.box((4.8,0,0),(.19,1.11,1.27),window)
    q.put('Waldo • tractor',tug,.072,1)
    if flight is not None:kcurve(tug,'location',flight,20)
    return tug
