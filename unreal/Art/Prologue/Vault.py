"""The upper dormitory. One instanced cassette with per-unit status wiring."""
dormant=shot=='pulse'
alarm=shot=='flash'
transit=shot=='crossing'
over=shot in ['vault','flash','crossing','stasis']
s.cycles.max_bounces=5
s.view_settings.exposure=-.461 if not dormant else -.02
G=Parts();D=Parts();Q=Parts();Rails=Parts()
# The canopy is a laminated dielectric with a silver sun film under the outer pane.
visor=material('Laminate',(.018,.038,.043),.51,.084,coat=.94)
vf=visor.node_tree.nodes.get('Principled BSDF')
vf.inputs['Coat Roughness'].default_value=.071
nn,ln=graph(visor)
tex=nn('TexCoord').outputs['Generated']
grain=nn('TexNoise',{'Vector':tex,'Scale':108.,'Detail':4.,'Roughness':.571})
mist=nn('TexNoise',{'Vector':tex,'Scale':7.4,'Detail':5.,'Roughness':.73})
frost=nn('Math',{0:mist.outputs[0],1:grain.outputs[0]},operation='MULTIPLY')
sheen=nn('MapRange',{'Value':frost.outputs[0],'From Min':.24,'From Max':.46,'To Min':.062,'To Max':.671})
ln(sheen.outputs[0],vf.inputs['Roughness'])
blister=nn('Bump',{'Height':grain.outputs[0],'Strength':.147,'Distance':.0005})
ln(blister.outputs[0],vf.inputs['Coat Normal'])
rack=axis('Cradle'); parts=[]
# Each couch hangs from a four-point isolation frame.
G.box((.671,0,1.492),(.476,1.471,2.993),graphite)
G.box((.399,0,1.515),(.317,1.069,2.844),steel)
G.box((0,0,.231),(1.183,1.241,.421),steel)
G.box((-.086,0,.248),(1.218,1.195,.226),black)
G.box((-.236,0,.363),(.882,1.201,.134),porcelain)
G.box((.36,0,2.55),(.468,1.299,.165),chassis)
G.box((.18,0,2.514),(.817,1.217,.092),graphite)
Q.box((-.091,0,2.457),(.161,.951,.027),lamp)
for side in [-1,1]:
    y=.696*side
    G.box((.352,y,1.482),(.276,.076,3.067),chassis)
    for j in range(3):
        z=.162+1.345*j
        D.rod((.261,y,z),(-.161,y,z),.047,bright,14)
        D.rod((-.163,y,z),(-.285,y,z+.117),.022,steel)
    D.rod((-.291,y,.262),(-.291,y,2.931),.0421,steel,24)
    for j in range(8):
        D.ring((-.291,y,.36+j*.298),Z,.051,.016,.024,black,24)
    for k in range(4):
        y0=y*.86
        p=[(.23+.039*k,y0,2.32),(.09+k*.063,y*.95,2.262),(-.074+.054*k,y,2.023),(-.091+.049*k,y,1.32),(.11+k*.05,y0,1.18)]
        D.cable(p,.019,black if k<2 else copper,9)
    for j in range(20):
        D.box((.207,y,2.414-j*.084),(.044,.129,.013),bright)
    Q.box((-.321,y,1.671),(.018,.038,.481),lamp)
    D.box((-.336,y,.831),(.116,.149,.287),black)
    D.box((-.416,y,.821),(.061,.12,.25),chassis)
    for j in range(3):D.box((-.452,y,.882-.055*j),(.03,.081,.026),tool)
# Low recline, with opaque thermochromic faceplate.
tub=axis('Isolation tub',(.032,0,1.387),rack)
tub.rotation_euler=(0,.263,0)
B=Parts()
B.lathe((0,0,0),Z,[(-1.161,.285),(-1.122,.404),(-.891,.467),(-.041,.487),(.547,.528),(.775,.492),(.97,.349),(1.079,.107)],porcelain,56)
B.lathe((-.078,0,0),Z,[(-1.01,.307),(-.872,.421),(-.29,.46),(.083,.491),(.44,.501),(.688,.481),(.89,.36),(.98,.238)],black,56)
if shot=='stasis':
    # Remove the concealed half of the opaque backing at the viewing port.
    # The external casing, black faceplate and recline are identical at 41 s.
    keep=[(face,slot) for face,slot in zip(B.faces,B.ids)
        if not (max(B.pts[j].z for j in face)>.113 and min(B.pts[j].x for j in face)<.015)]
    B.faces=[f for f,m in keep];B.ids=[m for f,m in keep]
B.ring((0,0,.12),Z,.579,.093,.086,chassis,72)
B.ring((0,0,.12),Z,.589,.032,.02,copper,72)
for j in range(6):B.ring((0,0,-.651-.047*j),Z,.492,.064,.029,graphite,64)
for side in [-1,1]:
    for z,h in [(-.447,.998),(.579,.666)]:
        B.box((-.158,.49*side,z),(.203,.182,h),graphite)
        B.box((-.253,.506*side,z),(.095,.167,h*.91),porcelain)
        B.box((-.322,.506*side,z),(.052,.155,h*.43),steel)
        B.box((-.353,.506*side,z),(.019,.025,h*.24),warm)
        for j in [-1,1]:
            B.rod((-.397,.503*side,z+j*h*.332),(-.276,.503*side,z+j*h*.332),.027,black,8)
    for j in range(4):
        B.rod((-.315,.401*side,-1.013+.098*j),(-.371,.401*side,-.996+.098*j),.02,copper)
    B.rod((-.42,.48*side,.191),(-.42,.48*side,.96),.02,bright)
    B.box((-.401,.46*side,.873),(.124,.085,.083),steel)
B.box((-.506,0,-.278),(.109,.742,.577),chassis)
B.box((-.553,0,-.293),(.049,.731,.52),graphite)
B.box((-.517,0,-.788),(.165,.452,.321),porcelain)
B.box((-.611,0,-.796),(.039,.409,.271),black)
for i in range(17):
    B.box((-.634,-.168+.021*i,-.792),(.013,.006,.221),steel)
body=B.put('Pressure shell',tub,.005)
cap=sphere('Sun screen',(-.153,0,.519),(.494,.484,.517),visor,tub,96)
brow=Parts()
for z in [.965,.977,1.009]:
    brow.box((-.396,0,z),(.141,.581,.014),bright)
brow.box((-.425,0,1.042),(.295,.667,.083),graphite)
brow.box((-.526,0,1.012),(.059,.429,.02),cold)
brow.put('Canopy guide',tub,.004)
for B,n,b in [(G,'Plenum',.026),(D,'Loom',.003),(Q,'Practical',.002)]:B.put(n,rack,b)
if not dormant:
    for m in [mint,keylit,lamp,cold]:
        if alarm:
            x=emiss(m)
            for second,factor in [(0,1.),(3.78,1.),(3.937,.08),(4.012,1.27),(4.37,.021),(5.12,.07),(5.33,.52),(5.56,.03),(9,.002)]:
                if second==0:initial=x.default_value
                kv(x,'default_value',initial*factor,1+fps*second)
else:
    for m in [lamp,cold,thin]:emiss(m).default_value*=.018
    emiss(warm).default_value=.32
    emiss(keylit).default_value=2.56
# Shared frame, separate glass diagnostic layer for live berths.
P=Parts()
arrayplate(P,-.593,0,-.266,.617,.265,'CRYO    /    LIFE   SUPPORT','wave',tub,keylit if dormant else mint)
for i in range(7):
    P.box((-.606,.207-.069*i,-.491),(.032,.051,.022),black)
    P.box((-.625,.207-.069*i,-.491),(.007,.029,.009),warm if i==0 else thin)
if not over:label((-.607,.04,-.469),'P R E S S U R E    /    O K',.029,dim,tub)
P.put('Controller',tub,.00021)
if not over:
    dot=sphere('Scanner',(-.609,0,-.266),.0041,keylit if dormant else cold,tub,16)
    for j in range(1,N+1):
        t=((j-1)/fps*.439+.084)%1.;v=(t*2.2)%1
        amp=.281*exp(-((v-.53)/.027)**2)-.139*exp(-((v-.58)/.034)**2)+.053*exp(-((v-.37)/.055)**2)+.061*exp(-((v-.76)/.089)**2)
        pos(dot,(-.608,.617*(.45-.52*t),-.266+.265*amp),j)
        kv(dot,'scale',(.0041 if v<.43 or v>.61 else .0061,)*3,j)
# A linked duplicate has its own transform but shares its meshes with the master.
def copytree(src,where):
    dup=src.copy();s.collection.objects.link(dup);dup.parent=where
    for c in src.children:copytree(c,dup)
    return dup
slots=[]
for i in (range(5,11) if shot=='stasis' else range(11) if over else range(3)):
    for j in ([-2,-1,1,2] if over else [1,-1]):
        a=i*2.642
        y=j*2.86
        slots.append((a,y,(1 if j>0 else -1)*1.031))
rootRack=axis('Vault • fwd')
all_racks=[]
for j,(x,y,u) in enumerate(slots):
    if j==0:q=rack;q.parent=rootRack
    else:q=copytree(rack,rootRack)
    q.location=(x,y,0);q.rotation_euler.z=u
    all_racks.append(q)
for j,q in enumerate(all_racks):
    label((-.065,-.01,2.741),'0 7   /   %03d'%((56 if shot=='stasis' else 36)+j),.098,dim,q)
    label((-.068,0,2.634),'C O L D    S T O R A G E',.026,thin,q)
# The single service aisle passes through acoustic baffles every two bays.
g=Parts();e=Parts();d=Parts()
for i in range(-2,12):
    x=i*2.642
    g.box((x,0,-.107),(2.641,16.67,.178),black)
    g.box((x,0,3.652),(2.641,16.67,.41),graphite)
    for j in range(-5,6):
        g.box((x,j*1.443,-.045),(2.627,1.435,.097),floor)
        if abs(j)%2:
            g.box((x,j*1.443,3.266),(2.581,.815,.4),graphite)
            for k in range(4):
                g.rod((x-1.36,j*1.443-.256+k*.166,3.06),(x+1.36,j*1.443-.256+k*.166,3.06),.049,steel if k%2==0 else black)
        else:
            g.box((x,j*1.443,3.311),(2.53,1.236,.201),steel)
    for j in [-1,1]:
        g.box((x,7.408*j,1.681),(2.639,.767,3.64),black)
        g.box((x,6.995*j,1.62),(2.517,.239,2.577),chassis)
        for k in (.68,1.53):
            e.box((x,j*k,.008),(2.404,.018,.006),lamp if i%4 else warm)
        g.box((x,1.74*j,.086),(2.618,.19,.171),graphite)
        g.box((x,3.159*j,3.174),(2.266,.459,.36),black)
        e.box((x,3.159*j,2.959),(2.109,.188,.093),cold)
        for k in (2.47,4.66,6.63):
            e.box((x, k*j,3.16),(2.331,.107,.168),cold)
        g.rod((x-1.36,j*1.383,.129),(x+1.36,j*1.383,.129),.033,steel)
        for t in (-1,1):
            e.box((x,1.878*j+.206*t,2.947),(2.274,.034,.043),lamp)
    if i%2==0:
        g.box((x+.313,0,3.241),(.674,12.,.197),graphite)
        e.box((x+.313,0,3.118),(.251,8.13,.047),lamp)
        for j in [-1,1]:
            p=x+.162
            g.box((p,4.567*j,1.526),(.411,.336,3.221),graphite)
            e.box((p,4.376*j,1.632),(.062,.069,2.414),cold)
        if over or i<5:
            soft=light('Dorsal lamp',(x-.464,0,3.012),(x+.845,0,.2),ice,69 if not dormant else 1.3,2.084,'AREA',6.33)
            if alarm:lightswitch(soft.data,[(0,69),(3.8,69),(4.064,7),(4.23,66),(4.5,1.54),(5.31,11),(5.48,.71)])
    if i%2==1:
        for j in [-1,1]:
            rb=light('Return strip',(x-1.,1.3*j,.321),(x,3.2*j,1.82),aqua,18 if not dormant else .192,1.7,'AREA',.162)
            if alarm:lightswitch(rb.data,[(0,15),(3.67,15),(4.387,1.2),(4.61,.31)])
g.box((29.822,0,1.59),(1.12,17.131,4.68),graphite)
if over:hatch(28.942,'08')
if not transit:g.box((-6.8,0,1.59),(1.,17.131,4.68),black)
g.put('Rack gallery',None,.012)
e.put('Floor strips')
if transit or shot=='stasis':pass
elif over:
    if alarm:
        flash=light('Solar pulse',(12.433,.172,2.804),(.14,0,1.),(.603,.792,1.),0,3.12,'AREA',2.492)
        lightswitch(flash.data,[(0,2), (1.27,12),(2.5,913),(3.54,75017),(3.93,156020),(4.063,298242),(4.33,72),(4.597,0)])
        for k in range(4):
            emergency=light('Auxiliary',(4.82+k*4,.1,2.86),(7.+4*k,0,.531),(1.,.137,.032),0,.93,'AREA',2.41)
            lightswitch(emergency.data,[(0,0),(4.63,0),(5.12,83),(5.76,21),(6.834,29),(7.14,102),(8.2,16),(8.68,33)])
        camera(lambda t:((4.16+1.37*t,.15-.19*t,1.424-.043*t),(14+1.6*t,0,1.371-.046*t),28.,2.55+1.88*t+.38*sin(24*t)*exp(-((t-.36)/.16)**2)),82)
    else:
        camera(lambda t:((-3.372+19.463*t,-.263+.582*t,2.694-1.571*t),(3.22+19.61*t,1.65-3.03*t,1.382+.177*t),21.07+3.41*t,3.3-5.24*t),27,4)
else:
    # Close-up of the first berth. Lens-space rack offset and a slow focus pull.
    r=all_racks[0]
    def w(v):return r.location+r.rotation_euler.to_matrix()@V(v)
    key=light('Edge panel',w((-1.171,.717,2.14)),w((-.21,0,1.41)),ice,4.73 if dormant else 21.,.092,'AREA',1.024)
    light('Reading switch',w((-1.021,-.496,.781)),w((-.671,0,1.527)),heat,2.5 if dormant else 5.14,.03,'AREA',.52)
    if dormant:
        a=light('Emergency breath',w((-1.17,-.078,1.064)),w((-.568,0,1.086)),aqua,.489,.533,'AREA',.212)
        lightswitch(a.data,[(0,.071),(1.67,.071),(2.8,1.216),(3.5,1.62),(4.5,2.98),(6.1,2.44),(7.,3.21)])
        for t,gain in [(0,.054),(1.7,.091),(2.82,1.12),(3.51,1.98),(5.17,1.13),(6.32,2.14),(7.612,1.231)]:kv(emiss(keylit),'default_value',gain,1+fps*t)
        camera(lambda t:(w((-1.977+.474*t,.25-.335*t,1.365-.278*t)),w((-.658,.033,1.234-.056*t)),34.14-4*t,-17+6*t),24,4.7)
    else:
        camera(lambda t:(w((-1.947+.328*t,-.641+.872*t,2.132-.921*t)),w((-.477,.06,1.95-.704*t)),34.8+1.03*t,6.2-11*t),28,3.6)
