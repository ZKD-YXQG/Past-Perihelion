"""Deck 07: service wear, crew-specific fittings, and the three cold-store branches.
Camera-only dressing. Distances are in metres. No external maps, clock changes
or material edits to the game-export master. Loaded after the shared sets.
"""
# SPDX-License-Identifier: MIT


def finish9(m, amount, finish='surface'):
    """Object space keeps marks attached to the moving trolley and lock leaves.
    Fixed work surfaces share their origins, so debris crosses the deck seams.
    """
    n, wire = graph(m)
    shader = m.node_tree.nodes['Principled BSDF']
    def value(channel):
        socket=shader.inputs[channel]
        if socket.is_linked:
            return socket.links[0].from_socket
        return tuple(socket.default_value)[:3] if socket.type=='RGBA' else socket.default_value
    def op(kind,*args):
        return n('Math',dict(enumerate(args)),operation=kind).outputs[0]
    def paint(coord, stretch, size, detail=2.0):
        q=n('VectorMath',{0:coord,1:stretch},operation='MULTIPLY')
        return n('TexNoise',{'Vector':q.outputs[0],'Scale':size,'Detail':detail,'Roughness':.582}).outputs[0]
    def remap(source,lo,hi,to_lo=0.,to_hi=1.):
        return n('MapRange',{0:source,1:lo,2:hi,3:to_lo,4:to_hi},clamp=True).outputs[0]

    co=n('TexCoord').outputs['Object']
    x,y,z=n('SeparateXYZ',{0:co}).outputs
    # Pigment drift between washed areas, abrasive wiping and cured residue.
    cloud=paint(co,(1.,1.,1.),4.26,4.)
    grain=paint(co,(1.2,1.1,.13),88.)
    patches=remap(cloud,.516,.753)
    drying=remap(grain,.507,.697)
    residue=op('MULTIPLY',patches,drying)
    strength=op('MULTIPLY_ADD',residue,1.05,op('MULTIPLY',patches,.41))
    if finish=='visor':
        # A perimeter bloom on the cold edge of the laminate. Leave a clear
        # read of the eyes and the centre of every instrument.
        edge=op('MAXIMUM',remap(z,.267,.082),remap(op('ABSOLUTE',y),.361,.521))
        strength=op('MULTIPLY',edge,op('ADD',strength,.396))
        fade=op('MULTIPLY_ADD',strength,.414,1.)
        bump=.000046
        base_rough=.27
    elif finish=='deck':
        # Two dull trolley grooves and much finer trailing wiper lines.
        shift=remap(x,-20.,-9.,.727,.013)
        track=op('SUBTRACT',y,shift)
        lateral=op('ABSOLUTE',op('SUBTRACT',op('ABSOLUTE',track),.312))
        wheel=remap(lateral,.118,.019)
        grain=paint(co,(.011,1.,.5),57.,2.6)
        polish=op('MULTIPLY',wheel,remap(grain,.352,.603))
        salt=paint(co,(.17,1.,1.),35.,3.)
        chips=op('MULTIPLY',remap(salt,.49,.72),patches)
        grit=op('MULTIPLY_ADD',chips,1.31,op('MULTIPLY',strength,.73))
        strength=op('MULTIPLY_ADD',polish,.67,grit)
        fade=op('MAXIMUM',.48,op('MULTIPLY_ADD',strength,-.316,1.03))
        bump=.00025
        base_rough=.173
    elif finish=='satin':
        # Directional cleaning marks on plated hand rails and grommets.
        strength=op('MULTIPLY_ADD',patches,.56,op('MULTIPLY',drying,.48))
        fade=op('MULTIPLY_ADD',strength,-.21,1.02)
        bump=.000069
        base_rough=.191
    else:
        fade=op('MAXIMUM',.57,op('MULTIPLY_ADD',strength,-amount,1.006))
        bump=.000095
        base_rough=.131
    albedo=n('VectorMath',{0:value('Base Color'),'Scale':fade},operation='SCALE')
    rough=op('MULTIPLY_ADD',strength,base_rough,value('Roughness'))
    relief={'Height':grain,'Strength':.27,'Distance':bump}
    if shader.inputs['Normal'].is_linked:
        relief['Normal']=value('Normal')
    wire(n('Bump',relief).outputs[0],shader.inputs['Normal'])
    wire(albedo.outputs[0],shader.inputs['Base Color'])
    wire(op('MINIMUM',.887,rough),shader.inputs['Roughness'])


def workshop9():
    # Medical surfaces age from repeated handling and cleaning. The film
    # time may be remapped; no dirt mask uses a time input or object ID.
    for m,k in ((bone,.196),(opal,.183),(duck,.237),(steel,.207),(spruce,.219),
                (canvas,.248),(mango,.281),(cove,.282),(seal,.277)):
        finish9(m,k)
    for m in (bronze,bright,chassis,tint,panel):
        finish9(m,.17,'satin')
    for m in tuple(bpy.data.materials):
        if m==visor or m.name.startswith('Electrochrome /'):
            finish9(m,.12,'visor')
        if m==floor or m.name.startswith(('Anti-slip mineral','Ribbed graphite')):
            finish9(m,.3,'deck')

    marine=powder8('Water / basalt blue',(.022,.129,.225),156.,.488)
    coral=powder8('Medical / carmine enamel',(.489,.041,.023),165.,.392,.05,.122)
    honey=powder8('Personal kit / textile',(.433,.265,.129),277.,.731)
    pewter=powder8('Glove wear / raw titanium',(.362,.391,.4),108.,.389,.039,.632)
    chalk=material('Linen stock',(.763,.734,.639),0,.618)
    chalk.cycles.emission_sampling='NONE'
    for m in (marine,coral,honey,pewter):finish9(m,.194)
    reservoir=axis('07 / service equipment')
    wear=Parts()
    rs=random.Random(8041)
    if transit:
        concourse9(reservoir,wear,rs,marine,coral,honey,pewter,chalk)
    ward9(reservoir,wear,marine,honey,pewter,chalk)
    households9(reservoir,marine,honey,pewter)
    if shot in ('crossing','vault'):
        lockgear9(random.Random(704),pewter,chalk)
    if wear.faces:wear.put('Wiper lines / crescent scuffs',reservoir)


def floor9(g,rs,x,y,z,span,m):
    # Arc-shaped heel transfer, broken up into joined flecks. Keep these
    # thin at source but sufficiently broad to survive a moving frame.
    rot=rs.uniform(-2.14,2.14)
    a,b=cos(rot),sin(rot)
    n=rs.randrange(6,15)
    for i in range(n):
        if rs.random()<.31:continue
        t=span*(i/n-.5)
        u=t+.88*span/n
        c=1.236*t*t
        d=1.236*u*u
        w=.003+rs.uniform(0,.009)
        g.geo([(x+a*p-b*q,y+a*q+b*p,z) for p,q in ((t,c),(u,d),(u,d+w),(t,c+.67*w))],
              [(0,1,2,3)],m)


def fairlead9(g,x,y,z,w,k,mat):
    # Crimped pipe with a tapered socket, knurled shutoff and spring lock.
    g.lathe((x,y,z),Z,[(-w*.5,.036),(-w*.5+.044,.053),(w*.5-.021,.053),(w*.5,.042)],mat,21)
    for dz in (-.412*w,.392*w):
        g.ring((x,y,z+dz),Z,.058,.008,.027,bright,20)
        g.ring((x,y,z+dz-.017),Z,.061,.009,.009,seal,20)
    g.rod((x,y,z),(x,y-k*.094,z),.047,bronze,16)
    g.rod((x,y-k*.096,z),(x,y-k*.128,z),.035,cove,12)
    g.box((x,y-k*.128,z+.034),(.033,.029,.127),mango)


def concourse9(root9,wear,rs,marine,coral,honey,pewter,chalk):
    base,trim,tube=Parts(),Parts(),Parts()
    def origin(i):return ENTRY_X-.38-.901-i*1.802
    def mark(x,k,y,z,legend,size,ink):
        font('Screen print / '+legend,(x,k*y,z),legend,size,ink,(pi/2,0,0 if k>0 else pi),root9)
    # In the low tracking shot, kicker plates and the tactile direction
    # strip occupy the lower third. Linear scuffs follow each extrusion.
    for i in range(9):
        x=origin(i)
        for j in range(rs.randrange(4,10)):
            floor9(wear,rs,x+rs.uniform(-.71,.71),rs.uniform(-.54,.54),.00287,
                   rs.uniform(.046,.216),cove if j%3 else steel)
        for k in (-1,1):
            for j in range(4):
                floor9(wear,rs,x+rs.uniform(-.73,.73),k*rs.uniform(.829,1.123),.01524,
                       rs.uniform(.067,.136),cove if j%2 else graphite)
            # Lower access plate, six torx heads, replaceable loom
            # retainers and weathering concentrated under the rail.
            pill8(base,(x,k*1.58,.399),(1.416,.033,.24),.064,cove,1)
            if (i+(k>0))%3==1:
                pill8(base,(x,k*1.553,.396),(1.311,.024,.168),.039,steel,1)
                for j in range(2):
                    xx=x-.446+.831*j
                    trim.box((xx,k*1.539,.394),(.108,.022,.048),seal)
                    trim.box((xx,k*1.525,.406),(.088,.011,.013),pewter)
                mark(x,k,1.539,.4,'BUS   /   %02d'%((9-i)*2+(k>0)),.061,duck)
            else:
                pill8(base,(x,k*1.553,.392),(1.298,.023,.156),.069,seal,1)
                for j in range(12):
                    trim.box((x-.449+.081*j,k*1.545,.396),(.036,.031,.16),duck,(0,.351,0))
                for u in (-.589,.589):
                    for dz in (-.036,.036):trim.rod((x+u,k*1.572,.396+dz),(x+u,k*1.522,.396+dz),.012,bronze,9)
            for j in range(10):
                u=rs.uniform(-.702,.689)
                wear.box((x+u,k*1.591,.551+rs.uniform(-.019,.013)),(rs.uniform(.011,.138),.003,.005),pewter if j%3 else seal)
            # Isolate the rubber grip from the junction sleeve.
            if i in (0,2,5,7):
                tube.rod((x-.32,k*1.466,.921),(x+.315,k*1.466,.921),.036,seal,18)
                for u in (-.326,.324):
                    tube.ring((x+u,k*1.466,.921),X,.039,.01,.036,bronze,18)
                for j in range(9):
                    tube.ring((x-.22+.056*j,k*1.466,.921),X,.0384,.004,.014,cove,18)
        if i in (2,4,7):
            for k in (-1,1):
                for j in range(3):
                    base.box((x-.239+.179*j,k*.372,.00308),(.033,.294,.00052),duck,(0,0,.587*k))
            font('Deck registration',(x+.326,0,.00328),'K-04    /    RETURN',.074,chassis,(0,0,-pi/2),root9)
    # Four different wall occupations: decon kit, clean-air plenum,
    # condensate glycol bypass and controls. Avoid the entrance reader.
    def regulator(x,k,supply):
        pill8(base,(x,k*1.602,1.698),(1.21,.157,1.257),.107,duck,1)
        pill8(base,(x,k*1.527,1.698),(1.136,.077,1.172),.097,seal,1)
        for side in (-1,1):
            centre=x+side*.366
            tube.rod((centre,k*1.431,1.178),(centre,k*1.431,2.154),.042,pewter,18)
            fairlead9(tube,centre,k*1.431,1.43,.37,k,mango if side>0 else marine)
            for z in (1.235,1.861,2.079):
                base.box((centre,k*1.501,z),(.156,.142,.063),cove)
                tube.ring((centre,k*1.431,z),Z,.061,.013,.043,bronze,24)
            polyline('Insulated return',radiused8([(centre,k*1.43,1.935),(centre,k*1.43,2.172),
                     (centre-side*.192,k*1.436,2.222),(x+side*.136,k*1.47,2.062),
                     (x+side*.131,k*1.476,1.89),(x+side*.136,k*1.505,1.582)]),.021,honey if side>0 else marine,root9)
        for i in range(2):
            h=1.505+i*.329
            for r,z,m in ((.142,1.448,steel),(.122,1.436,pewter),(.107,1.42,bone)):
                tube.rod((x,k*(z+.041),h),(x,k*z,h),r,m,32)
            for j in range(13):
                a=pi*(1.275*j/12-.137)
                trim.box((x+.085*cos(a),1.416*k,h+.085*sin(a)),(.018,.008,.005),coral if j<3 else seal,(0,-a,0))
            a=.966+i*.883
            trim.rod((x,k*1.408,h),(x+.073*cos(a),k*1.408,h+.073*sin(a)),.006,coral,8)
            tube.rod((x,k*1.418,h),(x,k*1.395,h),.012,seal,12)
        mark(x,k,1.469,1.239,supply,.056,chalk)
    regulator(origin(4),-1,'02    /    GLYCOL')
    regulator(origin(8),1,'03    /    WATER')
    x=origin(0)-.205
    # The fire point is surface-mounted beside the emergency release.
    pill8(base,(x,-1.613,1.61),(.938,.12,1.152),.117,cove,1)
    pill8(trim,(x,-1.535,1.611),(.877,.061,1.093),.083,seal,1)
    for n in range(2):
        a=x-.195+n*.373
        tube.lathe((a,-1.408,1.5),Z,[(-.334,.076),(-.316,.113),(-.286,.131),
                       (.209,.131),(.244,.119),(.271,.089),(.288,.041)],coral if n else bone,32)
        for z in (1.309,1.657):
            base.box((a,-1.51,z),(.303,.131,.058),steel)
            tube.ring((a,-1.408,z),Z,.141,.016,.061,cove,32)
            trim.box((a,-1.263,z),(.126,.029,.047),pewter)
        tube.rod((a,-1.408,1.768),(a,-1.408,1.903),.039,bronze,18)
        trim.box((a+.021,-1.408,1.878),(.218,.071,.038),mango)
        trim.box((a,-1.408,1.912),(.169,.063,.026),chassis,(0,-.26,0))
        tube.ring((a,-1.408,1.49),Z,.133,.007,.112,duck,32)
        mark(a,-1,1.271,1.49,'O2' if n==0 else 'CO2',.064,chalk)
        polyline('Fire point / regulator',radiused8([(a,-1.408,1.841),(a-.186,-1.377,1.86),
            (a-.167,-1.351,1.71),(a-.167,-1.335,1.452),(a-.115,-1.37,1.209)]),.013,graphite,root9)
    mark(x,-1,1.495,2.034,'FIRE    /    BREATHING',.059,chalk)
    for i in (1,3,6):
        x=origin(i)
        for j in range(2):
            u=x-.342+.684*j
            hue=coral if i==1 else marine if i==3 else spruce
            trim.box((u,-1.508,2.217),(.486,.022,.14),hue)
            mark(u,-1,1.494,2.218,('EVA','MED','AIR')[i//3]+'    %02d'%(16-i*2+j),.073,chalk)
            for v in (-.23,.23):
                trim.rod((u+v,-1.537,1.12),(u+v,-1.515,1.12),.016,bronze,10)
    # Flexible emergency packs retained under real webbing.
    for i,k,legend,hue in ((4,1,'TRAUMA',coral),(2,-1,'THERMAL',marine),(7,1,'SEALS',duck)):
        x=origin(i)
        pill8(base,(x,k*1.557,1.693),(.863,.188,.972),.133,cove,1)
        pill8(base,(x,k*1.436,1.683),(.811,.176,.875),.129,honey if k<0 else hue,1)
        for a in (-.281,.281):
            pill8(trim,(x+a,k*1.353,1.68),(.068,.066,.902),.026,seal,1)
            trim.box((x+a,k*1.306,1.47),(.099,.036,.107),steel)
            trim.box((x+a,k*1.281,1.47),(.073,.023,.044),chassis)
        pill8(trim,(x,k*1.344,1.682),(.425,.023,.162),.034,chalk,1)
        mark(x,k,1.325,1.683,legend,.089,cove)
        polyline('Rescue bag / web handle',radiused8([(x-.158,k*1.48,2.092),(x-.158,k*1.46,2.212),
                    (x+.158,k*1.46,2.212),(x+.158,k*1.48,2.092)]),.022,seal,root9)
        for j in range(7):
            trim.box((x-.18+j*.044,k*1.343,1.43),(.031,.015,.018),canvas)
    # Short conduit runs bridge blank sections, ending at a fixed conduit
    # body before the hatch, rather than crossing any moving panel.
    for i,k in ((0,1),(8,1),(0,-1),(5,1),(2,1)):
        x=origin(i)
        for j in range(2):
            z=2.419-.038*j
            polyline('Contact-free conduit',radiused8([(x-.68,k*1.714,z-.13),(x-.649,k*1.547,z),
                (x-.512,k*1.513,z),(x+.542,k*1.513,z),(x+.645,k*1.546,z-.018),(x+.653,k*1.723,z-.203)]),.016,bronze if j else cove,root9)
            for d in (-.316,.399):
                base.box((x+d,k*1.61,z),(.057,.179,.056),graphite)
        if i==0:base.box((x,k*1.617,2.263),(.621,.117,.128),cove)
        if i==0:mark(x,k,1.555,2.263,'AIR   LOCK',.071,chalk)
    for i in (0,7):
        x=origin(i)
        for j in range(7):
            trim.box((x-.649+.086*j,1.646,1.107),(.047,.079,.122),mango if j%2 else seal,(0,.46,0))
        if i==0:
            x-=.106
            pill8(base,(x,1.586,1.68),(.991,.189,.847),.092,marine,1)
            pill8(trim,(x,1.485,1.68),(.899,.038,.755),.082,bone,1)
            mark(x,1,1.463,1.94,'FIRE   LOCK',.077,seal)
            for j in range(6):
                trim.rod((x-.34,1.462,1.377+j*.074),(x+.34,1.462,1.377+j*.074),.011,duck,thick=.019)
    base.put('07 / wall cabinets',root9,.005,2)
    trim.put('07 / chequer and buckles',root9,.0013,1)
    tube.put('07 / return manifolds',root9,.001,1)



def ward9(root9,wear,marine,honey,pewter,chalk):
    arch,trim,life=Parts(),Parts(),Parts()
    # Divider planes land on a real berth pitch. Preserving 44 places
    # and both clear aft lanes is more important than spacing the colours.
    groups=((0,'A','036 — 047',marine),(3,'B','048 — 063',spruce),
            (7,'C','064 — 079',honey))
    for row,letter,span,shade in groups:
        if dormant and row!=7:continue
        x=(row-.5)*BERTH_PITCH
        pill8(arch,(x,0,3.037),(.303,3.656,.201),.094,steel,0)
        pill8(arch,(x-.075,0,2.923),(.326,2.944,.129),.062,cove,0)
        # Two suspension clevises and the folded aluminium branch indicator.
        for k in (-1,1):
            trim.box((x-.151,k*.649,2.871),(.052,.086,.286),pewter)
            trim.rod((x-.211,k*.649,2.967),(x-.178,k*.649,2.967),.016,bronze)
        pill8(arch,(x-.117,0,2.768),(.157,1.705,.294),.081,shade,0)
        pill8(arch,(x-.202,-.187,2.768),(.034,1.288,.233),.047,seal,0)
        label((x-.204,.646,2.772),letter,.204,chalk,root9)
        label((x-.226,-.169,2.766),span,.161,print8,root9)
        for k in (-1,1):
            # Return legs leave the floor open. Only the elbow is solid,
            # so the stasis lens can see across its right shoulder.
            arm=[(.78,3.141),(1.89,3.141),(2.057,3.009),(2.057,2.416),
                 (1.796,2.417),(1.796,2.536),(1.727,2.691),(1.568,2.799),
                 (1.416,2.871),(.78,2.913)]
            shaped_plate(arch,x,.298,[(k*y,z) for y,z in arm],shade)
            shaped_plate(trim,x-.157,.026,[(k*(1.584+.71*(y-1.584)),2.89+.71*(z-2.89)) for y,z in arm],cove)
            for j in range(4):
                trim.rod((x-.181,k*(1.25+j*.174),3.019),(x-.164,k*(1.25+j*.174),3.019),.011,bronze,8)
            tube=[(x-.15,k*1.661,3.186),(x-.201,k*1.781,3.046),
                  (x-.186,k*1.928,2.849),(x-.194,k*1.935,2.599),(x+.05,k*1.933,2.561)]
            polyline('Branch / pressure return',radiused8(tube),.024,pewter,root9)
            for j in range(3):
                trim.box((x-.158,k*1.928,2.484+j*.048),(.022,.175,.022),chalk if j!=1 else mango)
            # The removable riser bolts to the rail on two separate toes.
            # Clear the K-04 rotating brushes on the return to the parking spur.
            setback=.12 if row==0 and k>0 else 0.
            for delta in (-.171,.171):
                pill8(arch,(x+delta,k*(1.66+setback),.181),(.171,.187,.281),.041,shade)
                trim.box((x+delta,k*(1.551+setback),.136),(.112,.066,.047),bronze)
            pill8(arch,(x,k*(1.805+setback),.409),(.581,.422,.659),.107,shade)
            pill8(arch,(x,k*(1.602+setback),.422),(.513,.064,.427),.046,cove,1)
            for j in range(9):
                trim.box((x-.191+j*.047,k*(1.573+setback),.424),(.015,.026,.289),pewter,(0,.15,0))
            trim.box((x,k*(1.591+setback),.661),(.361,.043,.019),filament8)
            for j in range(3):
                a=(x-.13+j*.13,k*(1.818+setback),.743)
                b=(x-.13+j*.13,k*(1.818+setback),.83)
                life.rod(a,b,.042,bronze,12)
                # End at the actual water coupling on the canted tub.
                outlet=next((r for r in all_racks if r['berth_id']==36+4*row+(1 if k<0 else 2)),None)
                if outlet is None:continue
                tub=next(o for o in outlet.children if o.name.startswith('Isolation tub'))
                turn=outlet.rotation_euler.to_matrix()
                offset=tub.rotation_euler.to_matrix()
                tip=outlet.location+turn@(tub.location+offset@V((-.546,0,-.698)))
                axis9=turn@offset@V((-1.,0,0))
                if j==0:
                    life.lathe(tip,axis9,[(-.034,.076),(.043,.095),(.087,.091),(.152,.071),(.173,.064)],pewter,24)
                    for d in (.032,.061,.089):
                        life.ring(tip+d*axis9,axis9,.104,.023,.014,bronze if d==.061 else seal,24)
                branch=tip+.158*axis9+turn@V((0,(j-1)*.041,0))
                beam=(x-.116+j*.124,k*(1.834+setback+.075*j),1.109+.074*j)
                cord=radiused8([b,beam,branch+axis9*.222,branch])
                polyline('Cabinet / thermal supply',cord,.021,shade if j==0 else bronze if j==1 else seal,root9)
            # Oxide transfer on the service rails and a brushed brass
            # station threshold. Keep all changes flush with the floor.
            for j in range(4):
                trim.box((x-.207+j*.131,k*1.121,.0044),(.064,.459,.001),shade,(0,0,k*.386))
        trim.box((x-.303,0,.0044),(.036,1.182,.001),shade)
        trim.box((x+.303,0,.0044),(.015,1.182,.001),pewter)
        font('Access stripe '+letter,(x,.013,.00551),'SECTOR    /    '+letter,.179,duck,(0,0,-pi/2),root9)
    for row in range(-1,11):
        if dormant and row<5:continue
        x=row*BERTH_PITCH
        rs=random.Random(70760+row)  # shared scratches across the splice
        for j in range(10):
            floor9(wear,rs,x+rs.uniform(-.976,.976),rs.uniform(-.517,.517),.00389,
                   rs.uniform(.078,.238),steel if j%4 else cove)
        for k in (-1,1):
            for e in (-1,1):
                trim.box((x+e*1.011,k*1.166,.00436),(.136,.061,.0012),seal)
                trim.box((x+e*1.011,k*1.166,.00572),(.101,.031,.0011),pewter)
            # A longitudinal return main and retaining straps run between
            # the pressure skins, clear of the thermal shrouds.
            for j in (0,1):
                h=3.131+j*.091
                life.rod((x-1.321,k*2.142,h),(x+1.321,k*2.142,h),.034,bronze if j else seal,12)
                for d in (-.566,.411):
                    life.ring((x+d,k*2.142,h),X,.041,.012,.074,steel,12)
            for d in (-.566,.411):
                trim.box((x+d,k*2.142,3.252),(.074,.066,.339),cove)
    if arch.faces:arch.put('Ward / sector gate',root9,.006,2)
    trim.put('Ward / service traces',root9,.0013,1)
    life.put('Ward / manifolds',root9,.001,1)


def households9(root9,marine,honey,pewter):
    # Separate from the common pressure shell. The patient, assigned kit,
    # seals and local colour belong to the same service number on both cuts.
    paint_set=(marine,spruce,mango)
    assignments={65:(0,'M. SHEN','ENG'),69:(1,'Q. YE','GEO'),73:(2,'L. HE','FLT')}
    for q in all_racks:
        num=q['berth_id']
        station,tag,mark=assignments.get(num,((num*7+num//4)%3,'',''))
        painted=paint_set[station]
        # Attach additions to a sibling fixture. The exporter still owns
        # its one reference cassette, with its vertex and material indices.
        tub=next(x for x in q.children if x.name.startswith('Isolation tub'))
        home=axis('Cradle services %03d'%num,q.location,root9)
        home.rotation_euler=q.rotation_euler
        base=axis('Cowl %03d'%num,tub.location,home)
        base.rotation_euler=tub.rotation_euler
        side=1. if q.location.y>0 else -1.
        outside=abs(q.location.y)>4.
        dark=Parts();g=Parts()
        lane=0 if num<48 else 1 if num<64 else 2
        sealshade=(marine,spruce,honey)[lane]
        # Latch witness, adhesive overhaul tag and locking tab. The middle
        # slot is reserved for patient identity when the lid clears.
        if outside:
            # The rear row is visible in the gaps of the last travelling close-up.
            band8(g,.701,.901,.003,sealshade,-1.011,1.011,38)
            band8(g,.683,.699,.004,pewter,-1.011,1.011,38)
            band8(g,.904,.915,.004,bronze,-1.011,1.011,38)
            for j in range(4):
                a=.291+j*.069
                band8(g,.761,.866,.008,seal,a,a+.031,2)
        else:
            # Replacement thermal jackets are strapped over a portion of
            # the footwell. One or two bare ribs remain visible at each side.
            worn=station==0 and num not in assignments
            if station!=2:
                band8(g,-.918,-.481,.019,sealshade if not worn else duck,-.794,.794,33)
                for h in (-.914,-.503):
                    band8(g,h,h+.018,.022,bronze if worn else steel,-.8,.8,40)
                for k in (-1,1):
                    for j in range(4):
                        a=k*(.326+j*.108)
                        band8(g,-.876,-.543,.024,canvas if not worn else cove,a-.033,a+.033,3)
            if num not in assignments:
                # A crescent of bonded insulation covers the upper edge
                # on alternating patients. Diagnostics never clear these lids.
                z0=(.792,.882,.639,.998)[(num//4+int(side)+lane)%4]
                if z0<.931:
                    band8(g,z0,.996,.005,sealshade if num%3 else opal,-1.057,1.057,48)
                    band8(g,z0-.022,z0-.003,.006,bronze,-1.057,1.057,48)
                    for j in range(5):
                        a=side*(.266+.112*j)
                        band8(g,z0+.024,z0+.064,.009,bronze,a-.039,a+.039,3)
            for sign in (-1.,1.):
                # Base lip, enamel scratches and knurled maintenance caps.
                cap=skin8(.641*sign,.042,.018)
                g.rod(cap,cap+V((-.026,.011*sign,0)),.017,pewter,12)
                g.rod(cap,cap+V((-.027,.012*sign,0)),.009,seal,6)
                band8(g,.013,.038,.023,painted,.31*sign,.51*sign,8)
                for i in range(3):
                    zedge=-.426+.025*i
                    band8(g,zedge,zedge+.011,.014,pewter,.373*sign,.661*sign,9)
            # Upper thermal return. The hose loops terminate in panel
            # unions on both ends. No free-floating cylinders.
            side_y=.652*side
            dark.rod((.109,side_y,2.366),(-.316,side_y,2.366),.053,duck,16)
            for d in (-.288,-.265,-.142,-.018):
                dark.ring((d,side_y,2.366),X,.062,.017,.011,pewter,18)
            path=[(-.303,side_y,2.366),(-.412,side_y,2.366),
                  (-.444,side*.69,2.194),(-.415,side*.689,1.868),(-.267,side*.699,1.773),
                  (-.116,side*.688,1.723)]
            polyline('Service / fresh loop',radiused8(path),.022,painted,home)
            # Three branches expose different hardware toward the aisle.
            # Coupler, sample carrier or inertial wrist reader.
            place=side*.652
            if station==0:
                pill8(dark,(-.268,place,1.73),(.239,.219,.437),.064,marine,0)
                for i in range(3):
                    h=1.61+.118*i
                    dark.rod((-.341,place,h),(-.409,place,h),.049,bronze,15)
                    dark.rod((-.406,place,h),(-.417,place,h),.037,seal,14)
                    for k in (-1,1):
                        dark.rod((-.417,place+k*.014,h),(-.421,place+k*.014,h),.007,pewter,8)
                    for k in (-.082,.082):
                        dark.box((-.389,place+k,h),(.009,.019,.012),status8 if i==2 else pewter)
                for j in range(2):
                    polyline('Signal patch',radiused8([(-.417,place,1.61+.118*j),(-.49,place,1.61+.118*j),
                        (-.517,place+.031*side,1.57),(-.49,place+.033*side,1.423),
                        (-.316,place+.038*side,1.395),(-.133,place+.038*side,1.317)]),.011,
                        bronze if j else seal,home)
            elif station==1:
                pill8(dark,(-.225,place,1.763),(.188,.264,.45),.056,cove,0)
                for j in range(3):
                    y=place+(j-1)*.078
                    dark.lathe((-.334,y,1.75),Z,[(-.182,.023),(-.161,.031),(.142,.031),(.167,.021)],pewter,16)
                    for zseal in (1.612,1.892):
                        dark.ring((-.334,y,zseal),Z,.036,.008,.031,(spruce,honey,opal)[j],16)
                    dark.ring((-.334,y,1.731),Z,.035,.006,.112,tint,16)
                    dark.rod((-.334,y,1.92),(-.334,y,1.949),.031,duck,12)
                    for t in range(5):
                        dark.box((-.37,y,1.692+t*.02),(.012,.026 if t%2 else .018,.006), (pewter,opal,status8)[j])
                for zseal in (1.58,1.852):
                    dark.box((-.361,place,zseal),(.033,.257,.031),spruce)
            else:
                pill8(dark,(-.226,place,1.761),(.149,.212,.416),.058,honey,0)
                pill8(dark,(-.309,place,1.767),(.033,.181,.381),.053,seal,0)
                for i in range(6):
                    dark.box((-.332,place,1.681+.024*i),(.022,.127,.013),steel)
                for j in range(3):
                    dark.box((-.331,place,1.821+j*.014),(.009,.092,.006),bronze if j else status8)
                for h in (1.636,1.866):
                    dark.rod((-.329,place,h),(-.373,place,h),.043,bronze,16)
                    dark.rod((-.36,place,h),(-.381,place,h),.031,mango,12)
                polyline('Quick release',radiused8([(-.366,place,1.637),(-.431,place,1.646),
                    (-.433,place,1.855),(-.366,place,1.865)]),.017,mango,home)
            # Flexible hose clips and identifying bands around the hinge.
            for d in (1.937,2.163):
                dark.ring((-.427,side*.684,d),Z,.035,.022,.026,bright,12)
            for dx in (-.075,.075):
                for z in (1.581,1.934):
                    tip=(-.392,-.337,-.332)[station]
                    dark.rod((tip+.084,place+dx,z),(tip,place+dx,z),.011,pewter,10)
                    dark.rod((tip,place+dx,z),(tip-.003,place+dx,z),.005,seal,6)
            # Soft cases sit below the service box at assigned stations.
            if (num//4+int(side>0))%3==1:
                h=1.061
                pill8(dark,(-.246,place,h),(.182,.219,.352),.048,cove,0)
                pill8(dark,(-.345,place,h),(.057,.209,.337),.048,honey if num%3==0 else sealshade,0)
                for ring in (-.103,.103):
                    dark.box((-.378,place,h+ring),(.028,.23,.033),seal)
                    dark.box((-.394,place,h+ring),(.009,.071,.038),pewter)
        if num in assignments:
            # Data plates follow the individual shrouds on the existing angled
            # cradle frame. All operational text sits clear of the monitor.
            if not dormant:
                pill8(g,(-.582,.087,-.301),(.008,.189,.027),.009,seal,0,3)
                label((-.587,.087,-.301),'%03d  /  %s  —  %s'%(num,mark,tag),.0133,print8,base)
            for k in (-1,1):
                path9=[skin8(k*.886,z9,.021) for z9 in (.123,.164,.211,.32,.424,.512,.561,.62,.691,.748,.797)]
                polyline('Face seal / telemetry',radiused8(path9,2),.0052,painted,base)
                for h in (.125,.479,.787):
                    clip=skin8(k*.893,h,.023)
                    g.rod(clip,clip+V((-.006,k*.007,0)),.017,bronze,12)
                    g.rod(clip+V((-.002,k*.002,0)),clip+V((-.008,k*.009,0)),.009,seal,8)
            # Recessed fasteners, tiny touch buttons, engraved dosage ticks.
            for k in (-1,1):
                for h in (-.24,-.066):
                    g.rod((-.594,k*.256,h),(-.598,k*.256,h),.006,graphite,12)
                    g.rod((-.598,k*.256,h),(-.601,k*.256,h),.003,bright,6)
                for i in range(9):
                    g.box((-.583,k*.302,-.249+.022*i),(.005,.013,.004),painted if i==0 else bronze)
            if not dormant:
                for i in range(4):
                    g.box((-.592,.196+.015*i,-.299),(.003,.008,.007),painted if i<station+1 else pewter)
        if dark.faces:dark.put('Service kit / %03d'%num,home,.0018,1)
        if g.faces:g.put('Thermal liner / %03d'%num,base)


def lockgear9(rs,pewter,chalk):
    # Sensor bezel on each moving leaf. All offsets below lie in the
    # leaf's own 16 cm housing, including the cut-out lettering.
    for side in (-1,1):
        if shot!='crossing':continue
        key='07 • port leaf' if side>0 else '07 • starboard leaf'
        leaf=next(o for o in s.objects if o.name.startswith(key) and abs(o.location.x-ENTRY_X)<.081)
        g=Parts()
        for d in (.195,.666):
            for height in (.678,2.21):
                g.rod((-.119,d*side,height),(-.139,d*side,height),.017,pewter,12)
                g.rod((-.139,d*side,height),(-.142,d*side,height),.008,seal,6)
        for j in range(7):
            h=.62+j*.246
            g.box((-.151,.055*side,h),(.009,.031,.113),bronze if j%2 else seal)
            g.rod((-.153,.055*side,h),(-.16,.055*side,h),.005,pewter,8)
        for i in range(10):
            g.box((-.137,side*(.161+.059*i),.921),(.002,.024,.035),cove,(.41*side,0,0))
        # Opposing lips collect residue in the direction of travel.
        for j in range(9):
            z0=.642+rs.random()*1.417
            span=rs.uniform(.02,.064)
            g.box((-.1243,side*(.133+.5*span),z0),(.005,span,.005),steel if j%2 else graphite)
        if side>0:
            label((-.124,.43,2.146),'D E C K     /     0 7',.042,dim,leaf)
            pill8(g,(-.126,.431,.731),(.012,.311,.107),.022,seal,0)
            label((-.133,.43,.73),'BAY   /   A',.042,chalk,leaf)
        else:
            label((-.125,-.43,.727),'02   /   AUTO',.044,dim,leaf)
        g.put('Interlock / contact strips',leaf,.00089,1)

    # Couple latch handles to the deck cleaner's sprung cover. Preserve
    # the existing wheel sweep and lamp image on the deck.
    small=Parts()
    for sign in (-1,1):
        y=sign*.302
        small.box((-.539,y,.418),(.041,.066,.134),cove)
        small.rod((-.556,y,.425),(-.576,y,.425),.022,pewter,16)
        small.rod((-.576,y,.425),(-.581,y,.425),.014,seal,12)
        small.box((-.545,sign*.268,.298),(.036,.207,.023),seal)
        for i in range(5):
            small.box((-.5652,sign*(.202+.033*i),.299),(.005,.015,.021),mango,(sign*.452,0,0))
        for i in range(9):
            small.box((-.564,sign*(.162+i*.021),.31+rs.uniform(-.002,.002)),
                      (.002,rs.uniform(.009,.021),.004),steel)
        small.rod((-.408,sign*.241,.638),(-.408,sign*.241,.675),.019,pewter,10)
        polyline('Trolley / cartridge handle',radiused8([(-.408,.241*sign,.672),
            (-.414,.248*sign,.721),(-.331,.248*sign,.738),(-.18,.247*sign,.739),
            (-.091,.243*sign,.719),(-.086,.248*sign,.623)]),.011,bronze,porter_root)
    small.put('Trolley / catch and service screws',porter_root,.0014,1)

workshop9()
