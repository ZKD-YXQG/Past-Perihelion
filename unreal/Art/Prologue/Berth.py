"""The last shift. Cassette lids close on a mechanical guide, one after the other."""
load('Deck');load('Crew')
s.cycles.max_bounces=4
s.cycles.diffuse_bounces=2
s.render.use_motion_blur=False
s.view_settings.exposure=-.68
for source in [cold,lamp,mint,keylit,warm]:
    source.cycles.emission_sampling='NONE'
# A captain's log viewed through a column of cassettes. Couches are assembled with
# their own spring isolators, ventilation, patch boxes, local circuitry and clocks.
couch=axis('Cradle  /  A')
body=Parts();loom=Parts();grid=Parts()
for x in (-1.,1.):
    body.box((x*.513,.111,1.33),(.104,.59,2.62),graphite)
    body.box((x*.457,.142,1.26),(.073,.56,2.46),porcelain)
    for i in range(6):
        z=.237+i*.424
        body.box((x*.511,-.198,z),(.127,.053,.393),chassis)
        body.box((x*.514,-.232,z),(.082,.027,.207),black)
        for j in [-1,1]:
            loom.rod((x*.514,-.21,z+.143*j),(x*.514,-.236,z+.143*j),.011,black,8)
        for j in range(13):
            loom.box((x*.511,-.254,z-.091+.015*j),(.078,.039,.006),bright if j%6 else steel,(-.391,0,0))
        loom.rod((x*.471,-.224,z-.19),(x*.471,-.224,z+.19),.007,black,8)
        if i in (1,4):loom.box((x*.508,-.252,z+.121),(.061,.007,.016),warm)
    for k in range(4):
        dx=(.422-.041*k)*x
        p=[(dx,.237,.229),(dx+.019*x,.167,.832),(dx+.022*x,.148,1.641),(dx,.126,2.026),(.343*x,.103,2.281),(.062*x,.177,2.332)]
        loom.cable(p,.014,black if k!=1 else copper,12)
    for k in range(6):
        z=.37+.313*k
        body.box((x*.387,.216,z),(.124,.311,.244),graphite,(0,0,-.422*x))
        body.box((x*.387,.024,z),(.09,.071,.201),steel,(0,0,-.422*x))
        loom.box((x*.398,-.004,z),(.082,.031,.161),black,(0,0,-.422*x))
        for j in [-1.,1.]:
            loom.box((x*.386,-.021,z+.061*j),(.041,.021,.017),dim,(0,0,-.422*x))
    body.rod((x*.376,-.188,.27),(x*.376,-.188,2.362),.026,bright,16)
    body.box((x*.391,-.196,1.691),(.076,.078,.821),black)
    grid.box((x*.391,-.239,1.691),(.024,.011,.748),lamp)
    for j in range(11):
        loom.ring((x*.376,-.188,.395+.176*j),Z,.034,.016,.034,graphite,24)
        loom.box((x*.421,-.205,.395+.176*j),(.057,.024,.026),steel)
for i in range(9):
    body.box((0,.342,.318+.214*i),(.721,.211,.247),gasket)
    body.box((0,.214,.318+.214*i),(.51,.21,.229),wick)
body.box((0,.446,1.423),(.94,.101,2.206),graphite)
body.box((0,-.009,.159),(1.066,.672,.27),chassis)
body.box((0,-.081,2.433),(.958,.486,.243),porcelain)
body.box((0,-.267,2.368),(.836,.176,.145),graphite)
grid.box((0,-.303,2.291),(.547,.081,.016),lamp)
body.box((0,-.381,.804),(.963,.136,1.15),porcelain)
body.box((0,-.441,.862),(.864,.072,.836),chassis)
body.box((0,-.49,.808),(.746,.039,.377),black)
body.box((0,-.522,.827),(.717,.059,.246),panel)
for j in range(12):
    loom.box((-.349+.062*j,-.518,.558),(.051,.037,.023),steel)
    grid.box((-.349+.062*j,-.541,.558),(.019,.007,.005),mint if j%4 else warm)
    loom.box((-.339+.062*j,-.466,.396),(.041,.044,.201),graphite)
for j in [-1.,1.]:
    body.box((j*.37,-.432,1.106),(.076,.112,.213),graphite)
    for k in range(6):
        grid.box((j*.37,-.499,1.04+.025*k),(.032,.021,.007),lamp if k<4 else thin)
for i in range(106):
    x=-.306+.00396*i
    z=.824+.064*exp(-((i-54)/3)**2)-.048*exp(-((i-49)/1.82)**2)+.017*exp(-((i-72)/5.3)**2)
    grid.box((x,-.556,z),(.0041,.007,.0051),keylit)
font('Loop',(0,-.555,.896),'BIO    /    CORE                                             M I N    0.2%',.024,mint,parent=couch)
font('Relay',(.181,-.555,.813),'SLEEP',.041,dim,parent=couch)
font('Type',(0,-.36,2.375),'A S T E R I A       |       W A T C H       /       0 7',.037,dim,parent=couch)
body.put('Suspension',couch,.011,3)
loom.put('Umbilical',couch,.0016,1)
grid.put('Light',couch)
def clone7(src,parent=None):
    dup=src.copy();s.collection.objects.link(dup);dup.parent=parent
    for child in src.children:clone7(child,dup)
    return dup
row=[couch]+[clone7(couch) for j in range(5)]
rail=Parts()
rail.box((-2.57,.081,1.684),(1.34,.48,3.4),graphite)
rail.box((-2.357,-.17,1.72),(.642,.091,.872),black)
rail.box((-2.357,-.218,1.72),(.591,.042,.773),panel)
font('Circuit',(-2.362,-.245,1.942),'07  /  CRYO',.066,mint)
font('Circuit',(-2.362,-.245,1.804),'03',.121,dim)
for j in range(23):
    rail.box((-2.58+.02*j,-.248,1.597),(.009,.012,.044+sin(.34*j)**2*.127),mint if j%2 else thin)
for j in range(16):
    rail.box((-2.332,-.194,2.231+.034*j),(.631,.128,.016),steel)
    rail.box((-2.332,-.194,1.216-.034*j),(.631,.128,.016),chassis)
for i,c in enumerate(row):
    x=1.28*(i-1);c.location=(x,0,0)
    for dx in [-.602,.597]:
        rail.box((x+dx,.041,1.602),(.072,.846,3.178),graphite)
        rail.box((x+dx,-.397,1.626),(.046,.062,2.833),steel)
        rail.box((x+dx,-.443,2.271),(.019,.031,.402),warm if i%3==0 else mint)
    rail.box((x,.532,1.507),(1.28,.148,3.326),steel)
    rail.box((x,-.22,2.709),(1.23,1.22,.109),black)
    rail.box((x,-.768,2.628),(.54,.088,.051),lamp)
    light('Ceiling',(x,-.736,2.55),(x,0,1.77),(.72,.87,1.),28.,.74,'AREA',.082)
    # Counterbalanced pneumatic visor with frost in the inter-pane space.
    hatch=axis('Visor  /  counterweight',(0,-.329,1.346),c)
    seal=Parts();trim=Parts()
    mat=material('Laminated glass',(.024,.063,.094),.231,.218,0.,.21)
    n,wire=graph(mat);tex=n('TexCoord').outputs['Object']
    cond=n('TexNoise',{'Vector':tex,'Scale':4.18,'Detail':5.68,'Roughness':.667})
    grain=n('TexNoise',{'Vector':tex,'Scale':731,'Detail':3.14})
    glaze=n('Math',{0:cond.outputs[0],1:.13},operation='MULTIPLY')
    icecap=n('Math',{0:glaze.outputs[0],1:.214},operation='ADD')
    frost=n('BsdfTransparent',{0:(.66,.862,.983,1.)})
    mix=n('MixShader',{0:icecap.outputs[0],1:frost.outputs[0],2:mat.node_tree.nodes['Principled BSDF'].outputs[0]})
    wire(n('Bump',{'Height':grain.outputs[0],'Strength':.056,'Distance':.000051}).outputs[0],mat.node_tree.nodes['Principled BSDF'].inputs['Normal'])
    wire(mix.outputs[0],mat.node_tree.nodes['Material Output'].inputs[0])
    verts=[];inds=[];pts=[]
    for j in range(49):
        dx=(j/24-1)*.423;y=-.192+.145*(dx/.423)**2
        for z in [.031,.909]:verts.append((dx,y,z))
        if j:
            k=j*2;inds.append((k-2,k,k+1,k-1))
        pts.append((dx,y,.284))
        if j%6==0:
            trim.box((dx,y,.062),(.017,.019,.036),chassis)
    mesh('Cryogenic laminate',verts,inds,[mat],None,hatch,True)
    for j in [-1,1]:
        seal.box((j*.431,-.038,.485),(.056,.118,.944),graphite)
        seal.box((j*.425,-.101,.542),(.029,.018,.721),steel)
        trim.box((j*.419,-.116,.609),(.009,.006,.436),mint)
        for k in range(5):
            trim.rod((j*.443,-.083,.182*k+.111),(j*.443,-.118,.182*k+.111),.008,bright,8)
    for k,z in enumerate([.043,.902]):
        for v in range(9):
            trim.cable([(a,b,z+v*.006) for a,b,_ in pts],.0041,black if v<5 else chassis,7)
    seal.box((0,-.123,.011),(.903,.246,.087),chassis)
    seal.box((0,-.131,.904),(.941,.261,.108),graphite)
    seal.box((0,-.28,.902),(.803,.059,.092),steel)
    trim.box((0,-.313,.904),(.592,.011,.072),black)
    label0=badges[i] if i<3 else ('SUB     /    %03d'%(31+i))
    font('Number',(0,-.321,.903),label0,.041,dim,parent=hatch)
    seal.put('Lock',hatch,.011,2);trim.put('Guide',hatch)
    f0=.112+.272*i
    kcurve(hatch,'location',lambda t:(0,-.329-.07*(1-smooth((t-f0-.151)/.061)),1.346+.951*(1-smooth((t-f0)/.185))) if i<3 else (0,-.329,1.346),103)
    # The status bar goes from amber to standby only once the latch has seated.
    bar=material('Standby',(.889,.223,.026),.12,.22,2.59)
    delta=bar.node_tree.nodes['Principled BSDF'].inputs['Emission Color']
    end=f0+.213 if i<3 else 0.
    kv(delta,'default_value',(1.,.286,.024,1.),1+end*N)
    kv(delta,'default_value',(.143,.978,.765,1.),1+end*N+7)
    trim=Parts();trim.box((0,-.252,.071),(.433,.018,.009),bar)
    trim.put('Pulse strip',hatch)
    for sign in [-1,1]:
        sphere('Restraint',(.192*sign,.076,1.854),(.067,.153,.201),gasket,c,32)
        sphere('Restraint',(.202*sign,.057,1.691),(.044,.093,.075),wick,c,24)
    # The power bar settles to a low resting pulse when the seal is made.
    ar=Parts()
    ar.box((-.233,-.231,2.142),(.206,.026,.074),graphite)
    ar.box((-.233,-.248,2.142),(.192,.021,.054),black)
    for j in range(11):
        ar.box((-.309+.015*j,-.262,2.142),(.009,.012,.023),bar if j%5 else chassis)
    ar.put('Dimming bus',c,.0012,1)
    light('Eye light',(x-.304,-.221,1.951),(x,0,1.833),(.284,.697,1.),1.98,.031,'AREA',.27)
    light('Eye light',(x+.276,-.266,1.88),(x,0,1.87),(.987,.734,.586),1.27,.041,'AREA',.317)
    if i<3:
        p,neck=crew7(i,c,True)
        p.location=(0,-.082,.237)
        neck.rotation_euler=(.116,[.093,-.05,-.112][i],[-.069,.118,-.193][i])
        kcurve(neck,'rotation_euler',lambda t:(.078+.173*smooth((t+.02-f0)/.187),[.093,-.05,-.112][i],[-.069,.118,-.193][i]),34)
    else:
        d=Parts();d.box((0,-.172,1.852),(.81,.024,.822),black)
        d.box((-.21,-.191,1.663),(.257,.052,.029),thin);d.put('Shield',c)
rail.box((2.,0.,3.4),(13.,4.,.22),graphite)
rail.put('Transfer rack',None,.008)
light('Vault',(1.22,-2.21,1.986),(0.,.214,1.319),(.512,.742,1.),21.24,1.64,'AREA',.154)
# Camera starts on the open face of the engineer and ends beyond flight control.
camera(lambda t:((-2.046+3.81*t,-1.73-.75*t,2.023-.49*t),(-1.472+3.02*t,-.167-.198*t,1.827-.141*t),39-10.2*t,-5.+9.*t),aperture=4.3)
