"""The leading shock, a luminous shock layer and a cooler separated wake.
Metres in hull space. This is an artistic reconstruction, not a CFD solution.
The aft flow uses an advected 3D field across both views of the descent.
Time zero is atmospheric interface. The vehicle loses its own propulsion
before this stage. Only the air and liberated ablative material emit light.
"""
airborne=shot=='bowshock'
originTime=0. if airborne else 12.
s.cycles.transparent_max_bounces=17
s.cycles.volume_step_rate=3.72
s.cycles.volume_max_steps=21
s.render.motion_blur_shutter=.287
streamRng=random.Random(15947)
def hot7(t):
    # First the lip. The shock strengthens before propagating to the rear.
    return (.012+.988*smooth((t+.03)/3.7))*(1.-.971*smooth((t-5.9)/4.051))*(1.-smooth((t-8.67)/2.081))

def map7(socket,fn,steps=64):
    kcurve(socket,'default_value',lambda v:fn(v*sec+originTime),steps)
def streamMat7(kind):
    m=transparent7('Shock layer / '+kind)
    n,L=graph(m)
    def ma(op,x,y=0):return n('Math',{0:x,1:y},operation=op).outputs[0]
    def mul(x,y):return ma('MULTIPLY',x,y)
    def add(x,y):return ma('ADD',x,y)
    def inv(x):return ma('SUBTRACT',1.,x)
    def cut(x,a,b):
        return n('MapRange',{'Value':x,'From Min':a,'From Max':b},interpolation_type='SMOOTHSTEP').outputs[0]
    def ramp(x,items):
        v=n('ValToRGB',{0:x});r=v.color_ramp
        r.interpolation='EASE'
        r.elements.remove(r.elements[1])
        for j,(p,c) in enumerate(items):
            node=r.elements.new(p) if j else r.elements[0]
            node.position=p;node.color=(*c,1.)
        return v.outputs[0]
    obj=n('TexCoord').outputs['Object']
    ref=n('SeparateXYZ',{0:obj})
    x=ref.outputs[0]
    low=inv(cut(ref.outputs[2],-58.,52.))
    distance=cut(x,-458.,227.)
    tip=cut(x,138.,266.)
    # The wind is swept along local -X. Slow the coordinates, never the camera.
    def roll(scale,advect,detail,rough,distort,j):
        clock=n('Value').outputs[0];salt=n('Value').outputs[0]
        map7(clock,lambda t:advect*(t-.033*max(t-5.,0.)**2)+13.02*j)
        map7(salt,lambda t:t*1.81+j*.27,12)
        shift=n('CombineXYZ',{0:clock,1:1.391*j,2:8.311*j}).outputs[0]
        w=n('VectorMath',{0:obj,1:scale},operation='MULTIPLY').outputs[0]
        a=n('VectorMath',{0:w,1:shift},operation='ADD').outputs[0]
        return n('TexNoise',{'Vector':a,'W':salt,'Scale':1.,'Detail':detail,'Roughness':rough,'Distortion':distort},noise_dimensions='4D').outputs[0]
    front=kind=='front'
    boundary=kind=='wall'
    shadow=kind=='wake'
    wakelet=kind=='vorticity'
    # Layer frequencies straddle the visible width of the boundary filaments.
    eddy=roll((.0113,.061,.0831),3.84,4.171,.619,.417,1 if front else 3 if boundary else 4)
    fines=roll((.0243,.24,.266),7.86,3.23,.53,.484,9 if front else 3 if boundary else 6)
    turbulence=add(mul(eddy,.72),mul(fines,.28))
    knot=cut(turbulence,.321 if front else .39,.711)
    patch=add(mul(.843,knot),mul(.157,fines))
    grazing=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    side=ma('POWER',grazing,2.51 if front else 1.331)
    # Retain non-luminous gaps. In particular, no opaque sheath across the
    # windows or the reactor, even at maximum heating.
    leading=mul(add(.216,mul(.784,tip)),ma('POWER',distance,1.462))
    strength=n('Value').outputs[0];ionisation=n('Value').outputs[0]
    map7(ionisation,lambda t:smooth((t-2.3)/2.6)*(1.-smooth((t-6.53)/3.42)))
    map7(strength,lambda t:hot7(t if front else t-.34 if boundary else t-.648)*(1.+.046*sin(t*16.21)+.064*sin(9.41*t)))
    if front:
        uneven=add(.237,mul(.763,patch))
        layer=mul(uneven,add(mul(.76,tip),add(.163,mul(3.81,side))))
        watts=mul(5.231,mul(leading,layer))
        hue=add(mul(.48,patch),add(mul(.33,tip),mul(.29,side)))
    elif boundary:
        layer=mul(ma('POWER',patch,1.61),add(.171,mul(2.16,side)))
        watts=mul(6.97,mul(add(.41,mul(.59,low)),mul(layer,ma('POWER',distance,1.59))))
        hue=add(mul(.613,patch),add(mul(.126,tip),mul(.253,side)))
    elif shadow:
        # Very thin coloured emission along the detached shear front.
        layer=mul(ma('POWER',patch,2.16),add(.02,mul(1.61,side)))
        watts=mul(2.931,mul(layer,ma('POWER',distance,1.34)))
        hue=add(.21,mul(.511,patch))
    elif wakelet:
        cache=n('TexCoord').outputs['Generated']
        u=n('SeparateXYZ',{0:cache}).outputs[0]
        taper=mul(cut(u,.0,.29),inv(cut(u,.83,1.)))
        watts=mul(5.77,mul(taper,mul(ma('POWER',patch,2.62),add(.121,mul(.821,side)))))
        hue=add(.053,mul(.83,patch))
    palette=ramp(hue,[(.08,(.126,.007,.002)),(.311,(.791,.043,.004)),(.517,(1.,.211,.016)),
                      (.726,(1.,.586,.21)),(.951,(1.,.904,.754))])
    plasma=ramp(hue,[(.061,(.17,.009,.079)),(.376,(.603,.029,.113)),(.581,(.647,.133,.58)),
                    (.741,(.594,.366,1.)),(.895,(1.,.831,.866)),(1.,(.914,.948,1.))])
    violet=mul(ionisation,add(.046,mul(.931,inv(low))) if not front else add(.324,mul(.64,side)))
    color=n('MixRGB',{0:violet,1:palette,2:plasma}).outputs[0]
    output=n('Emission',{0:color,1:mul(watts,strength)})
    L(n('AddShader',{0:n('BsdfTransparent').outputs[0],1:output.outputs[0]}).outputs[0],m.node_tree.nodes.get('Material Output').inputs[0])
    return m

def spline7(values):
    # Smooth the convex profile without shrinking the gap at the leading lip.
    result=[]
    for i in range(len(values)-1):
        v0=np.array(values[max(i-1,0)]);v1=np.array(values[i]);v2=np.array(values[i+1]);v3=np.array(values[min(i+2,len(values)-1)])
        count=max(3,round(abs(v1[0]-v2[0])*.47))
        for j in range(count):
            t=j/count;tt=t*t;ttt=tt*t
            q=v1+(v2-v1)*t
            res=.5*(2*v1+t*(-v0+v2)+tt*(2*v0-5*v1+4*v2-v3)+ttt*(-v0+3*v1-3*v2+v3))
            result.append([q[0],*res[1:]])
    result.append(values[-1]);return result

def surface7(name,rows,count,fn,mat):
    pts=[];polys=[]
    for i,row in enumerate(rows):
        for j in range(count):
            a=tau*j/count
            pts.append(fn(row,a))
            if i:
                q=(i-1)*count+j
                c=(i-1)*count+(j+1)%count
                polys.append((q,c,c+count,q+count))
    return visible7(mesh(name,pts,polys,[mat],parent=hull,smooth=True))

# A real detached boundary separated from the pressure hull. The front runs
# approximately 13 metres ahead of the forebody, with a distinct lee wake.
outline7=[(266.,.11,.09,-3.),(264.,10.2,10.,-3.1),(260.,22.6,18.9,-3.18),
 (249.,35.,27.89,-3.42),(231.,44.93,34.8,-1.92),(205.,51.,40.,1.36),
 (176.,55.,45.,3.61),(138.,61.,51.,6.),(70.,71.7,58.,9.13),
 (-20.,85.,68.,11.1),(-88.,96.,76.,14.21),(-152.,109.,88.,18.4),(-224.,127.,98.,23.41),
 (-353.,165.,123.,32.),(-477.,188.,162.,42.)]
rows7=spline7(outline7)
for j,tag in enumerate(['front','wall','wake'] if airborne else []):
    material7=streamMat7(tag)
    def cross(row,a):
        x,ry,rz,z=row
        aft=clamp((254.-x)/316.)
        turbulence=sin(3*a+.008*x)*.073+sin(8*a+.0267*x)*.017+cos(15*a+.031*x)*.021
        heat=1.+turbulence*aft
        q=[1.,.882,1.081][j]*heat
        h=1.+.041*sin(2*a)+.023*cos(5*a)
        return (x+(j==2)*2.53-(j==1)*6.67,q*ry*cos(a),q*h*rz*sin(a)+z+.89*j)
    surface7('Shock / '+tag,rows7,97,cross,material7)
# Turbulent lines torn off the shoulders and radiators, curled around their
# local slipstreams. Each one is closed in section, tapered away downstream.
wake7=streamMat7('vorticity') if airborne else None
for side in ([-1,1] if airborne else []):
    for k,(lead,start,z0,radius,spread) in enumerate([(198.,38.,-11.,4.6,12.),(159.,33.,21.,3.71,17.),(102.,25.,-33.,4.86,23.),(29.,47.,-4.62,6.2,42.),(-112.,96.,22.36,3.982,29.),(-165.,126.,35.,5.61,19.47)]):
        span=434.+streamRng.uniform(-12.,186.)
        if k==5 and side<0:continue
        def twist(t,a):
            x=lead-t*span
            phase=9.64*t+side*(k+.23)
            r=(1.3+radius*t**.61)*smooth(t/.09)
            y=side*(start+spread*t+sin(phase)*6*t)
            z=z0+27.*t*t+sin(phase+.733)*9.1*t
            return (x,y+cos(a)*r*1.31,z+r*sin(a))
        surface7('Separated flow',np.linspace(.001,1.,129),20,twist,wake7)

# Simulate diffuse interreflection of gas on the panels with large, off-surface
# area emitters. Avoid baking a red light into the ship's albedo.
for ix,(src7,dest7,energy7,colour7,size7) in enumerate([
    ((279,-19,-18),(219,-17,-6),596617.,(1.,.582,.322),49),
    ((210,-65,-21),(194,-36,-7),324545.,(1.,.146,.033),65),
    ((138,-16,-61),(164,-14,-6),728612.,(1.,.314,.074),85),
    ((57,-71,-24),(20,-35,-15),262751.,(1.,.172,.029),117),
    ((-99,-88,-27),(-112,-44,11),173577.,(1.,.231,.053),119),
    ((166,-43,65),(155,-15,27),138741.,(.725,.379,1.),117),
    ((-218,-43,-62),(-202,-11,-16),141226.,(1.,.211,.127),79)]):
    lamp=light('Radiative exchange',src7,dest7,colour7,0,size7,'AREA',27.,hull)
    fade(lamp.data,lambda t:hot7(originTime+sec*t-.072*ix)*energy7*(1.+.11*sin(ix*2.84+t*91.)),n=85)

def spall7():
    # Chunks shed from hot seams accelerate into the passing flow. At this
    # distance a 1/190 s exposure draws them into short luminous dashes.
    rr=random.Random(13085)
    hot=[]
    for i,color in enumerate([(1.,.194,.041),(1.,.793,.406),(.931,.43,.313)]):
        m=material('Ion track',color,.41,.51,0)
        map7(emiss(m),lambda t:hot7(t-.06)*[6.1,13.42,5.731][i])
        hot.append(m)
    for n in range(62):
        t0=rr.uniform(.11,11.5)
        u=rr.uniform(.23,1.44)
        z0=rr.gauss(-11.,14.17)
        point=V((rr.uniform(147.,231.),-36.81+abs(z0)*.28,z0))
        speed=rr.uniform(361.,719.)
        items=[]
        for j in range(18):
            ofs=V((rr.gauss(0,12.),rr.gauss(0,1.84),rr.gauss(0,2.181)))
            width=rr.uniform(.047,.241)
            items.append((ofs,width,rr.choice(hot),rr.uniform(1.34,5.87)))
        if t0+u<originTime or t0>originTime+sec:continue
        stuff=Parts()
        for ofs,width,paint,span in items:stuff.rod(ofs,ofs+V((-span,-.054*span,.012*span)),width,paint,4)
        o=visible7(stuff.put('Ablated seam',hull))
        for a in [0.,.09,.18,.32,.47,.62,.81,1.]:
            d=speed*u*a*(.74+.283*a)
            pos(o,point+V((-d,-.044*d-.17*sqrt(d),.12*d+4.*sin(a*3.1))),event7(t0+a*u-originTime))
            kv(o,'scale',(max(.0001,.942*sin(a*pi)**.622),)*3,event7(t0+a*u-originTime))
spall7()
# The final camera is exactly on the rigid-body path, as is the view from
# the ground that follows. The observer does not share the ship's roll.
if airborne:
    load('CloudDeck')
    # Two intervening banks obscure the edge of the highland shelf. These
    # occupy world coordinates, so the vehicle actually flies into the weather.
    bank7=field('Mountain cloud',(.542,.607,.761),.00189,0.,.663,5.73,.561)
    for at,r in [((-2961,1141,755),(1812,2461,317)),((-1984,854,517),(1987,1938,272)),
                 ((-2202,-519,632),(1121,1861,231)),((-1424,541,484),(941,1618,337))]:
        slab=sphere('Ice vapour',at,r,bank7,None,32)
        slab.visible_glossy=False;slab.visible_shadow=False;slab.visible_diffuse=False
    # The far diffuser catches the leading pulse later than the nose.
    for lane in range(7):
        y=52.1+13.16*lane
        x=-119.-6.81*lane
        z=23.+3.21*lane
        profile=[(0.,-2.,.1),(-3.,-.83,2.1),(-6.,1.14,2.813),(-19.,2.31,4.61),
                 (-61.,4.92,6.24),(-162.,19.8,10.31),(-312.,29.,13.4)]
        def leafFlow(row,a):
            dx,dz,r=row
            return (x+dx,y+1.67*r*cos(a),z+dz+r*sin(a))
        surface7('Panel eddy',spline7(profile),21,leafFlow,wake7)
    for source,aim in [((-125,91,65),(-155,91,29)),((-163,149,52),(-162,132,38))]:
        lamp=light('Panel heat',source,aim,(1.,.31,.112),0,41.,'AREA',59.,hull)
        fade(lamp.data,lambda t:hot7(t*sec-.67)*229581.,n=54)

    def plunge7(t):
        center=offset(sec*t-14.32)
        # Retreat from the aft quarter before the bright limb rolls into view.
        dist=674.-197.*t
        phi=-.676+.869*t
        aim=center+V((10.+57.*t,.0,-11.-15.*t))
        eye=center+V((dist*sin(phi),-dist*cos(phi),31.+123.*sin(t*pi*.81)))
        return eye,aim,30.6-1.68*t,-13.19+19.1*t
    camera(plunge7)
    worldlight=s.world.node_tree.nodes.get('Background')
    map7(worldlight.inputs[1],lambda t:.009+.076*smooth((t-2.41)/8.182))
    for obj in s.objects:
        if obj.type=='LIGHT' and obj.data.type=='SUN':
            power=obj.data.energy
            fade(obj.data,lambda t:power*(.156+.844*smooth((t-.291)/.497)),n=16)
    # High-altitude sightlines are dark. Scattered blue light returns as the
    # flight descends through the cloud deck.
    haze7=next(t for t in s.compositing_node_group.nodes if t.bl_idname=='ShaderNodeMix')
    for f,g in [(1,(.009,.027,.068,1)),(.35*N,(.017,.04,.107,1)),(.64*N,(.083,.135,.223,1)),(.97*N,(.233,.319,.39,1))]:
        kv(haze7.inputs[7],'default_value',g,f)
    for node in s.compositing_node_group.nodes:
        if node.bl_idname=='ShaderNodeMath':
            map7(node.inputs[1],lambda t:.93-.31*smooth((t-1.24)/4.1))
        if node.bl_idname=='CompositorNodeGlare' and node.inputs['Type'].default_value=='Fog Glow':
            node.inputs['Strength'].default_value=.347;node.inputs['Threshold'].default_value=.731
else:
    # Same pressure-driven wake, but enough dense air now to see a dark trail.
    soot=field('Soot entrained in snow',(.068,.078,.093),.037,0.,11.51,6.342)
    for j in range(6):
        bloom('Wake',(-106.,-38.,3.),(132.,31.,25.),soot,-2.12+1.51*j,3.12,(-241.,-7.,52.),hull)
