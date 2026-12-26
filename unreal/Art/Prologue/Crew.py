"""Three clothed original characters. The cropped head topology and base paint use
Julien Kaspar's realistic base mesh for Blender Studio, CC BY 4.0. No rig or
application scripts are evaluated from the source file. Internal scene units: m.
"""
from mathutils.bvhtree import BVHTree
plates=Path(os.getenv('PP_PLATES',str(cache/'Maps')))
with bpy.data.libraries.load(str(plates/'realistic_human_base.blend')) as (src,dst):
    dst.meshes=[k for k in src.meshes if 'body' in k]
topology=dst.meshes[0]
with bpy.data.libraries.load(str(root/'Art/WatchSuit.blend')) as (src,dst):
    dst.objects=[k for k in src.objects if ' / ' in k and 'Helmet' not in k and 'Watch' not in k]
wardrobe=[q for q in dst.objects if q is not None and q.type=='MESH']
def cloth7(name,col,sheen=.34):
    m=material(name,col,0,.711)
    n,wire=graph(m);p=m.node_tree.nodes['Principled BSDF']
    tc=n('TexCoord').outputs['Object']
    linen=n('TexNoise',{'Vector':tc,'Scale':1154,'Detail':2.21,'Roughness':.71})
    wire(n('Bump',{'Height':linen.outputs[0],'Strength':.27,'Distance':.00021}).outputs[0],p.inputs['Normal'])
    p.inputs['Sheen Weight'].default_value=sheen
    return m
gasket=cloth7('Dacron',(.016,.022,.029))
wick=cloth7('Coolmax',(.082,.108,.122))
lashes=material('Lashes',(.018,.008,.004),0,.664)
iris=material('Amber iris',(.131,.043,.016),0,.213,0,.42)
pupil=material('Pupil',(.0021,.0006,.0002),0,.106,0,.741)
sclera=material('Sclera',(.68,.562,.46),0,.152,0,.611)
cobalt=material('Branch • EVA',(.044,.19,.29),.412,.341)
viridian=material('Branch • sampling',(.086,.302,.248),.351,.36)
gold=material('Branch • course',(.494,.191,.037),.362,.319)
branch=[cobalt,viridian,gold]
names=['M. SHEN','Q. YE','L. HE']
badges=['ENG     /    017','GEO     /    026','FLT     /    003']
def skin7(role):
    m=material('Epidermis  '+str(role),(.616,.417,.298),.0,.45)
    n,wire=graph(m);p=m.node_tree.nodes['Principled BSDF']
    pigment=n('VertexColor',layer_name='Tint').outputs[0]
    co=n('TexCoord').outputs['Object']
    fine=n('TexNoise',{'Vector':co,'Scale':1273,'Detail':3.9,'Roughness':.63})
    wide=n('TexNoise',{'Vector':co,'Scale':122,'Detail':3.44,'Roughness':.68})
    soft=n('Math',{0:wide.outputs[0],1:.361,2:.824},operation='MULTIPLY_ADD')
    albedo=n('VectorMath',{0:pigment,'Scale':soft.outputs[0]},operation='SCALE')
    wire(albedo.outputs[0],p.inputs['Base Color'])
    wire(n('Bump',{'Height':fine.outputs[0],'Strength':.227,'Distance':.000075}).outputs[0],p.inputs['Normal'])
    p.inputs['Subsurface Weight'].default_value=.231
    p.inputs['Subsurface Scale'].default_value=.00191
    p.inputs['Specular IOR Level'].default_value=.263
    return m
def head7(parent,role,sleeping=False,porcelain_mask=None):
    face=axis('Life    /    '+names[role],(0,.025,-.041),parent)
    g=Parts()
    pts=[];colors=[];faces=[];remap={}
    paint=topology.color_attributes['Color']
    rr=random.Random(414+role)
    def rot(x,y,z):
        # Three distinct facial proportions, including chin, zygomatic arch and brow.
        jaw=1-smooth((z-1.557)/.105)
        temple=smooth((abs(x)-.036)/.045)*exp(-((z-1.655)/.039)**2)
        brow=exp(-((z-1.699)/.023)**2)*exp(-((abs(x)-.033)/.028)**2)
        front=smooth((-y-.073)/.041)
        if role==0:
            x*=1+.128*jaw+.013*temple
            y-=front*(.004*brow+.005*jaw)
        if role==1:
            x*=1-.106*jaw+.016*temple
            y+=front*(.005*brow+.004*jaw+.0083*smooth((-y-.143)/.018))
            y-=.0034*front*exp(-((z-1.602)/.013)**2)*exp(-(x/.02)**2)
            z+=.004*front*exp(-((z-1.602)/.013)**2)*(1-exp(-(x/.018)**2))
            z+=.0089*jaw
        if role==2:
            x*=1.039+.149*jaw+.037*temple
            y-=.002*front+.0071*brow*front+.003*jaw*front
            z-=.009*jaw
        if not sleeping and y<-.086:
            row=smooth((.024-abs(abs(x)-.03))/.011)*smooth((.02-abs(z-1.677))/.008)
            z+=row*(z-1.677)*[.195,.074,.136][role]
        if sleeping and y<-.09:
            level=1.6766
            part=smooth((.024-abs(abs(x)-.0304))/.011)*smooth((.026-abs(z-level))/.017)
            z+=(level-.0022-z)*part*.966
            y-=.0011*part
        return (x,y,z)
    for v in topology.vertices:
        x,y,z=v.co
        if z<1.473 or abs(x)>.108:continue
        remap[v.index]=len(pts);pts.append(rot(x,y,z))
        c=paint.data[v.index].color
        tint=[(.564,.513,.462),(.687,.604,.567),(.379,.336,.307)][role]
        front=smooth((-y-.071)/.034)
        zone=front*(1.-smooth((z-1.613)/.015))*(1.-.91*exp(-((z-1.605)/.014)**2-((x/.029)**4)))
        shadow=1.-[.213,.0,.354][role]*zone
        tone=V((c[0]*tint[0],c[1]*tint[1],c[2]*tint[2]))*shadow
        colors.append((*tone,1.))
    for p in topology.polygons:
        if all(i in remap for i in p.vertices):faces.append(tuple(remap[i] for i in p.vertices))
    skin=porcelain_mask or skin7(role)
    o=mesh('Face   /   '+names[role],pts,faces,[skin],None,face,True)
    o.data.color_attributes.new(name='Tint',type='FLOAT_COLOR',domain='POINT').data.foreach_set('color',np.array(colors,dtype=np.float32).ravel())
    sub=o.modifiers.new('Face curvature','SUBSURF');sub.render_levels=2;sub.levels=2
    if porcelain_mask:return face,o
    geo=BVHTree.FromPolygons(pts,faces)
    def hit(x,z):
        p,n,idx,d=geo.ray_cast((x,-.27,z),Y)
        return p if p is not None else V((x,-.101,z))
    browmat=material('Brow pigment',[(.023,.012,.006),(.054,.021,.012),(.031,.019,.014)][role],0,.63)
    for sign in [-1,1]:
        # Fine tapered eyebrow follicles follow the deformed surface instead of a decal.
        def arc(t):
            x=.0136+.044*t
            z=1.6961+.0047*sin(pi*t)-.0031*t+[-.0012,.0021,-.0008][role]
            return x*sign,z
        for j in range([174,121,198][role]):
            t=rr.random();x,z=arc(t)
            z+=rr.gauss(0,.00122)*(.49+.69*sin(t*pi))
            points=[]
            for k in range(4):
                r=k/3
                p=hit(x+r*sign*.0068,z+r*.0024*cos(pi*t)+.0007*sin(r*pi))
                points.append(p+V((0,-.00041-.00056*sin(r*pi),0)))
            g.cable(points,rr.uniform(.000091,.000263),browmat,4)
        if not sleeping:
            # Adult corneal diameter, iris rings and limbal tissue.
            shift=.002 if role==2 else 0.
            e=V((sign*.0299,-.1127-shift,1.6770))
            sphere('Bulbus',e,(.0143,.0147,.0143),sclera,face,48)
            q=e+V((.0006,-.01335,.0002))
            sphere('Limbus',q,(.00555,.0013,.00555),pupil,face,36)
            sphere('Iris',q+V((0,-.00041,0)),(.00509,.001363,.00509),iris,face,36)
            sphere('Pupil',q+V((0,-.00113,0)),(.0021,.00091,.0021),pupil,face,36)
        else:
            for j in range(45):
                t=j/44.;x=(.019+.022*t)*sign
                p=hit(x,1.6746+.0009*cos(t*tau))
                v=V((sign*(t-.13)*.0016,-.00245,-.00096))*sin(pi*t)
                g.rod(p+V((0,-.0006,0)),p+v,.000179,lashes,4)
    g.put('Brows  /  lashes',face)
    # Fitted cap built on a surface of the skull, with a rolled rim and headset.
    weave=Parts();rim=[];edge=[];verts=[];loops=[]
    for i in range(97):
        a=tau*i/96;fr=max(0.,cos(a))
        limit=1.761-.797*fr**1.62
        for j in range(27):
            b=limit*j/26.
            p=V((.0938*sin(a)*sin(b),-.041-.115*cos(a)*sin(b),1.665+.148*cos(b)))
            if j==26:
                rim.append(p);edge.append(p+V((0,0,.006)))
            verts.append(p)
            if i and j:
                h=i*27+j;loops.append((h-28,h-27,h,h-1))
    mesh('Thermal cap',verts,loops,[gasket],None,face,True)
    weave.cable(rim,.0051,gasket,10);weave.cable(edge,.0028,wick,8)
    for sign in (-1.,1.):
        h=V((sign*.021,-.02,1.663))
        sphere('Acoustic pad',(sign*.083,-.033,1.657),(.024,.066,.08),gasket,face,44)
        for j,r in enumerate([.062,.055,.045,.039]):
            weave.lathe((sign*(.093+.005*j),-.041,1.658),X,[(-.006,r),(.006,r)],(black,chassis,branch[role],graphite)[j],44)
        for j in range(10):
            a=tau*j/10
            weave.rod((sign*.112,-.041+.032*cos(a),1.658+.032*sin(a)),(sign*.119,-.041+.032*cos(a),1.658+.032*sin(a)),.0023,bright,7)
        weave.box((sign*.085,-.078,1.709),(.011,.082,.012),branch[role],(0.,.37*sign,-.49*sign))
        for j in range(3):
            weave.box((sign*.082,-.117,1.707-j*.006),(.011,.019,.003),cold if j==0 else steel)
        # A soft enclosed cowl goes below the ear and behind the chin.
        sphere('Hood   /   cheek',(sign*.073,-.027,1.583),(.024,.072,.075),gasket,face,36)
        weave.cable([(sign*.098,-.074,1.631),(sign*.084,-.094,1.586),(sign*.061,-.078,1.522)],.0053,gasket)
    weave.put('Contact   /   passive',face,.00046,1)
    return face,o
def crew7(role,parent,sleeping=False,upper=False):
    person=axis('Watch   /   '+names[role],parent=parent)
    suit=axis('Safety suit',parent=person);suit.rotation_euler.z=-pi/2;suit.scale=(.01,)*3
    for item in wardrobe:
        if upper and item.get('joint',0)<1:continue
        q=item.copy();q.animation_data_clear();q.parent=suit;s.collection.objects.link(q)
        q.rotation_euler=(0,0,0);q.location=(0,0,0);q.scale=(1,1,1)
        for mod in list(q.modifiers):
            if mod.type=='ARMATURE':q.modifiers.remove(mod)
        for slot in q.material_slots:
            if slot.material and slot.material.get('slot')==3:
                slot.link='OBJECT';slot.material=branch[role]
    h,o=head7(person,role,sleeping)
    soft=Parts()
    soft.lathe((0,.009,1.493),Z,[(-.058,.133),(-.012,.126),(.024,.099),(.049,.089),(.056,.078)],gasket,56)
    for k in range(16):
        r=.132-.0027*k
        soft.ring((0,.009,1.468+k*.005),Z,r,.015,.003,wick if k%3==0 else gasket,56)
    for side in [-1,1]:
        soft.cable([(side*.114,-.011,1.646),(side*.134,-.024,1.579),(side*.127,-.061,1.508),(side*.116,-.081,1.452)],.0064,black,12)
        for k in range(6):
            soft.ring((side*.132,-.027-k*.0019,1.573-k*.0041),Z,.0076,.002,.0023,bright if k==0 else graphite,12)
        for j in range(4):
            z=1.351-.036*j
            soft.box((.146*side,-.156,z),(.056,.037,.015),branch[role],(0,0,side*.31))
    soft.box((0,-.184,1.391),(.148,.012,.044),graphite)
    soft.box((-.061,-.191,1.391),(.009,.005,.037),branch[role])
    font('Pressure seal',(0,-.191,1.396),names[role],.019,dim,parent=person)
    font('Serial',(0,-.191,1.379),badges[role],.0087,mint,parent=person)
    for sign in [-1.,1.]:
        soft.rod((.127*sign,-.111,1.478),(.121*sign,-.126,1.402),.009,steel,18)
        for j in range(8):
            soft.ring((.126*sign,-.112-j*.0014,1.473-.0068*j),Z,.012,.0047,.0034,black if j%4 else bright,18)
        for i in range(9):
            a=sign*(i+1)*.123
            soft.box((.157*sin(a),-.157*cos(a),1.441),(.011,.007,.014),chassis if i%3 else bright,(0,0,a))
            soft.box((.161*sin(a),-.161*cos(a),1.441),(.006,.002,.009),black,(0,0,a))
        for i in range(3):
            x=sign*(.205+.026*i)
            soft.box((x,-.092,1.361),(.024,.026,.083),graphite,(0,sign*.141,sign*.23))
            soft.box((x,-.106,1.362),(.012,.017,.062),chassis if i%3 else branch[role],(0,sign*.141,sign*.23))
            for k in range(5):soft.box((x,-.118,1.343+.0077*k),(.011,.009,.003),black,(0,sign*.141,sign*.23))
            soft.rod((x,-.097,1.382),(x,-.118,1.382),.0034,keylit if i==role else black,12)
    soft.put('Inner baffle',person,.0006,1)
    if not sleeping:fieldkit7(h,role)
    else:hypnos7(h,role)
    # Rotate the complete headset around the first cervical vertebra.
    neck=axis('C1', (0,.001,1.548),person)
    h.parent=neck;h.location-=neck.location
    return person,neck


def fieldkit7(h,role):
    # Identification lighting is on the inside of the frame. The outer shell
    # picks up real reflections from the three studio panels.
    mask=Parts()
    pale=material('ABS',(.193,.225,.244),.386,.328)
    band=material('Status',[(.226,.673,.988),(.216,.983,.679),(.997,.448,.12)][role],.0,.243,1.97)
    shell=material('Face shield',[(.027,.122,.191),(.074,.143,.129),(.23,.096,.024)][role],.091,.099,0,.32)
    n,wire=graph(shell)
    trans=n('BsdfTransparent',{0:[(.69,.814,.937,1),(.857,.928,.911,1),(.906,.814,.619,1)][role]})
    refl=n('MixShader',{0:[.274,.142,.347][role],1:trans.outputs[0],2:shell.node_tree.nodes['Principled BSDF'].outputs[0]})
    wire(refl.outputs[0],shell.node_tree.nodes['Material Output'].inputs[0])
    p=V((0,-.04,1.672))
    def glass(t,v):
        a=t*1.384
        zhi=[.037,.038,.047][role]+.006*sin(t*pi)**2
        zlo=[-.025,-.021,-.039][role]-.009*sin(t*pi)**2+.007*exp(-(t/.146)**2)
        z=tween(zlo,zhi,v)
        return p+V((.109*sin(a),-.125*cos(a)*cos(z*5)+.22*z,z))
    verts=[];faces=[]
    for i in range(65):
        t=i/32-1
        for j in range(13):
            verts.append(glass(t,j/12))
            if i and j:
                k=i*13+j;faces.append((k-14,k-1,k,k-13))
    mesh('Wraparound   / glare shield',verts,faces,[shell],None,h,True)
    for v in [0,1]:
        pts=[glass(i/32-1,v) for i in range(65)]
        polyline('Viton',pts,.0038 if v or role==2 else .0017,black,h)
        polyline('Lip',[p+V((0,-.0011,.003*v)) for p in pts],.0024 if v else .0009,branch[role] if v else bright,h)
    for sign in [-1,1]:
        mask.box((.099*sign,-.079,1.681),(.024,.042,.063),graphite,(0,.051,sign*.36))
        mask.ring((.112*sign,-.076,1.669),X,.021,.009,.009,chassis,32)
        mask.rod((.107*sign,-.076,1.669),(.119*sign,-.076,1.669),.011,black,24)
        for i in range(3):
            mask.box((.093*sign,-.106,1.699-.005*i),(.017,.014,.0023),band if i==0 else bright,(0,.051,sign*.36))
        if role==1 or role==0:
            for i in range(4):
                q=glass((.414+.021*i)*sign,.268)
                mask.box(q,(.00063,.00032,.002 if i%3 else .004),band)
    if role==0:
        # Engineer carries an optical micrometer on the temple.
        q=glass(.485,.561)
        for j,r in enumerate([.024,.022,.019,.014,.012]):
            mask.rod(q+V((0,-.004*j,0)),q+V((0,-.004*(j+1),0)),r,[black,chassis,graphite,band,black][j],32)
        mask.box((.089,-.126,1.683),(.032,.033,.038),graphite,(0,0,.29))
        mask.box((.094,-.143,1.683),(.017,.01,.019),branch[role],(0,0,.29))
        for j in range(7):mask.box((.077+.0031*j,-.144,1.666),(.0011,.007,.003),bright)
    if role==2:
        # Pilot boom. Dash pot, adjustable joint, foam shield.
        mask.cable([(-.1,-.079,1.658),(-.109,-.104,1.627),(-.094,-.15,1.588),(-.052,-.177,1.59),(-.021,-.177,1.596)],.0039,black)
        sphere('Mic',(-.019,-.177,1.596),(.022,.012,.011),gasket,h,28)
        mask.rod((-.1,-.108,1.63),(-.115,-.108,1.63),.012,steel,24)
        mask.rod((-.114,-.108,1.63),(-.118,-.108,1.63),.009,black,24)
    mask.box((0,-.127,1.757),(.068,.019,.019),graphite,(-.422,0,0))
    mask.box((0,-.138,1.758),(.048,.006,.008),black,(-.422,0,0))
    for j in range(4):
        mask.box((-.016+.011*j,-.142,1.758),(.007,.002,.003),band if j<=role else steel,(-.422,0,0))
    mask.put('Engineering   /   field kit',h,.00063,2)


def hypnos7(h,role):
    # Soft opaque thermode, two sealed biopotential leads and acquisition lights.
    array=Parts()
    def headband(t,v):
        a=t*1.521
        mid=1.6768+.0072*exp(-((t/.174)**2))+.0021*t*t
        height=.022+.005*exp(-((abs(t)-.31)**2/.037))-.0081*abs(t)**3
        return V((.101*sin(a),-.043-(.113+.0028*cos(pi*v))*cos(a),mid+v*height))
    pts=[];fs=[]
    for i in range(57):
        for j in range(11):
            pts.append(headband(i/28-1,j/5-1))
            if i and j:
                k=i*11+j;fs.append((k-12,k-1,k,k-11))
    mesh('EEG   /   rest interface',pts,fs,[gasket],None,h,True)
    for v in [-1,1]:
        polyline('Piping',[headband(i/36-1,v) for i in range(73)],.0021,wick,h)
    for side in [-1,1]:
        a=.32*side
        q=headband(a,.0)
        array.box(q,(.039,.007,.026),graphite,(0,0,.47*side))
        array.box(q+V((.0021*side,-.0041,.0)),(.032,.004,.019),black,(0,0,.47*side))
        for j in range(7):
            p=headband(a+(j-3)*.026,.0)+V((.003*side,-.007,0))
            array.box(p,(.0011,.001,.004+.004*(j%2)),thin if j!=role*2+1 else mint)
        array.box((side*.096,-.089,1.675),(.022,.023,.031),steel,(0,0,.271*side))
        array.cable([(side*.099,-.078,1.681),(side*.088,-.082,1.737),(side*.046,-.063,1.787)],.0031,black,9)
    # Supple transparent nasal line and printed cheek electrodes.
    array.cable([(-.079,-.06,1.676),(-.067,-.115,1.629),(-.034,-.141,1.613),(0,-.148,1.62),(.034,-.141,1.613),(.067,-.115,1.629),(.079,-.06,1.676)],.00145,dim,7)
    array.put('Thermal leads',h,.00037,2)
