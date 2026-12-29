"""The leading shock, a luminous shock layer and a cooler separated wake.
Metres in hull space. This is an artistic reconstruction, not a CFD solution.
The aft flow uses an advected 3D field across both views of the descent.
Time zero is atmospheric interface. The vehicle loses its own propulsion
before this stage. Only the air and liberated ablative material emit light.
"""
airborne=shot=='bowshock'
originTime=0. if airborne else 12.
# Looking along the deployed arrays can pass through both faces of
# seven eddies, the slipstream and the upper cloud sheets on a single ray.
# Terminating a transparent path here paints black fins on the horizon.
s.cycles.transparent_max_bounces=64
s.cycles.volume_step_rate=3.6
s.cycles.volume_max_steps=39
s.render.motion_blur_shutter=.287
streamRng=random.Random(15947)
load('UpperAir')
load('FlowVolume')
# Turbulent lines torn off the shoulders and radiators, curled around their
# local slipstreams. Each one is closed in section, tapered away downstream.
wake7=streamMat7('vorticity') if airborne else None
for side in ([-1,1] if airborne else []):
    for k,(lead,start,z0,radius,spread) in enumerate([(198.,38.,-11.,4.6,12.),(159.,33.,21.,3.71,17.),(102.,25.,-33.,4.86,23.),(29.,47.,-4.62,6.2,42.),(-113.,45.66,21.9,4.81,24.1),(*leaf_station(2,7,1),5.61,19.47)]):
        span=434.+streamRng.uniform(-12.,186.)
        if k==5 and side<0:continue
        def twist(t,a):
            x=lead-t*span
            phase=9.64*t+side*(k+.23)
            r=(1.62+radius*t**.61)*smooth(t/.09)
            y=side*(start+spread*t+sin(phase)*6*t)
            z=z0+27.*t*t+sin(phase+.733)*9.1*t
            return (x,y+cos(a)*r*1.31,z+r*sin(a))
        surface7('Separated flow',np.linspace(.001,1.,129),20,twist,wake7)

# Simulate diffuse interreflection of gas on the panels with large, off-surface
# area emitters. Avoid baking a red light into the ship's albedo.
def spall7():
    # Chunks shed from hot seams accelerate into the passing flow. At this
    # distance a 1/190 s exposure draws them into short luminous dashes.
    rr=random.Random(13085)
    hot=[]
    for i,color in enumerate([(1.,.194,.041),(1.,.793,.406),(.931,.43,.313)]):
        m=material('Ion track',color,.41,.51,0)
        map7(emiss(m),lambda t:hot7(t-.06)*[6.1,13.42,5.731][i])
        hot.append(m)
    for n in range(141):
        t0=rr.uniform(.11,11.5)
        u=rr.uniform(.23,1.44)
        z0=rr.gauss(-14.1,10.47)
        point=V((rr.uniform(144.,225.),-44.69+abs(z0)*.111,z0))
        speed=rr.uniform(361.,719.)
        items=[]
        for j in range(18):
            ofs=V((rr.gauss(0,12.),rr.gauss(0,1.84),rr.gauss(0,2.181)))
            width=rr.uniform(.062,.284)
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
    # A single sparse survey-space stratus bank is installed by Outflow.py.
    # The far diffuser catches the leading pulse later than the nose.
    for lane in range(7):
        x,y,z=leaf_station(2,lane+1,1)
        x+=2.01
        profile=[(0.,-2.,.1),(-3.,-.83,2.1),(-6.,1.14,2.813),(-19.,2.31,4.61),
                 (-61.,4.92,6.24),(-162.,19.8,10.31),(-312.,29.,13.4)]
        def leafFlow(row,a):
            dx,dz,r=row
            return (x+dx,y+1.67*r*cos(a),z+dz+r*sin(a))
        surface7('Panel eddy',spline7(profile),21,leafFlow,wake7)
    for source,aim in [((-125,91,65),leaf_station(1,4,1)),((-163,149,52),leaf_station(2,7,1))]:
        lamp=light('Panel heat',source,aim,(1.,.31,.112),0,41.,'AREA',59.,hull)
        fade(lamp.data,lambda t:hot7(t*sec-.67)*229581.,n=54)

    def plunge7(t):
        time=clock8(t,sec,fps)
        center=offset(time-ENTRY)
        eye,aim,mm,roll=flight_eye(time)
        return center+V(eye),center+V(aim),mm,roll
    camera(plunge7)
    worldlight=s.world.node_tree.nodes.get('Background')
    map7(worldlight.inputs[1],lambda t:.023+.062*smooth((t-.14)/9.365))
    for obj in s.objects:
        if obj.type=='LIGHT' and obj.data.type=='SUN':
            power=obj.data.energy
            fade(obj.data,lambda t:power*(.316+.684*smooth((t-.057)/.429)),n=41)
    # High-altitude sightlines are dark. Scattered blue light returns as the
    # flight descends through the cloud deck.
    haze7=next(t for t in s.compositing_node_group.nodes if t.bl_idname=='ShaderNodeMix')
    for f,g in [(1,(.022,.051,.101,1)),(.35*N,(.031,.062,.119,1)),(.64*N,(.083,.135,.223,1)),(.97*N,(.233,.319,.39,1))]:
        kv(haze7.inputs[7],'default_value',g,f)
    for node in s.compositing_node_group.nodes:
        if node.bl_idname=='ShaderNodeMath':
            map7(node.inputs[1],lambda t:.643-.023*smooth((t-1.24)/4.1))
        if node.bl_idname=='CompositorNodeGlare' and node.inputs['Type'].default_value=='Fog Glow':
            node.inputs['Strength'].default_value=.347;node.inputs['Threshold'].default_value=.731
