"""Aegir ring plane and its outer moon. All bodies are 3D, with a single stellar key per shot."""
def destination(where,r,turn=-.23):
    m=material('Eos • fractured ice shelf',(.23,.37,.46),.015,.65)
    n,L=graph(m);bs=m.node_tree.nodes.get('Principled BSDF')
    def op(name,a,b):return n('Math',{0:a,1:b},operation=name).outputs[0]
    def mix(t,a,b):return n('MixRGB',{0:t,1:a,2:b}).outputs[0]
    def fraction(a,start,stop):
        return n('MapRange',{'Value':a,'From Min':start,'From Max':stop},interpolation_type='SMOOTHSTEP').outputs[0]
    p=n('TexCoord').outputs['Generated']
    lat=op('ABSOLUTE',op('SUBTRACT',n('SeparateXYZ',{0:p}).outputs[2],.5),0)
    def density(p,scale,rough=.6,dist=.7):
        return n('TexNoise',{'Vector':p,'Scale':scale,'Detail':6.,'Distortion':dist,'Roughness':rough}).outputs[0]
    relief=density(p,6.1,.617,1.12)
    highlands=density(p,48,.67,.43)
    # Generated Z spans [0,1]. At |latitude| <= 12 degrees land and sea
    # must be ice-free even at the highest terrain-noise sample.
    relief_line=op('ADD',lat,op('MULTIPLY',.092,op('SUBTRACT',highlands,.5)))
    frost=op('MULTIPLY',fraction(lat,.104,.142),fraction(relief_line,.131,.217))
    coast=fraction(relief,.472,.516)
    ocean=mix(fraction(relief,.349,.49),(.003,.029,.063,1.),(.023,.153,.177,1.))
    land=mix(fraction(highlands,.38,.617),(.044,.114,.068,1.),(.233,.229,.105,1.))
    cap=mix(fraction(op('ADD',relief,op('MULTIPLY',.51,highlands)),.55,.92),(.122,.245,.356,1.),(.866,.916,.967,1.))
    ice=mix(frost,mix(coast,ocean,land),cap)
    stream=n('VectorMath',{0:p,1:(.94,.88,2.24)},operation='MULTIPLY').outputs[0]
    cloud=fraction(density(stream,13,.582,1.51),.513,.718)
    L(mix(cloud,ice,(.884,.918,.945,1.)),bs.inputs['Base Color'])
    L(n('Bump',{'Height':highlands,'Strength':.24,'Distance':r*.0018}).outputs[0],bs.inputs['Normal'])
    L(op('ADD',.16,op('MULTIPLY',.65,op('MAXIMUM',frost,coast))),bs.inputs['Roughness'])
    rim=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    L(op('MULTIPLY',op('POWER',rim,3.71),.63),bs.inputs['Emission Strength'])
    bs.inputs['Emission Color'].default_value=(.243,.598,1.,1)
    body=sphere('Eos • transfer target',where,r,m,None,240);body.rotation_euler=(turn,.231,.89)
    return body

def belt(primary,outer=2.13):
    """Stratified bands, with radial gaps due to shepherd moons."""
    rr=random.Random(10568);r=primary.scale.x
    root0=axis('Shepherd plane',primary.location)
    root0.rotation_euler=(.428,.246,.116)
    primary.rotation_euler.x=.43
    primary.rotation_euler.y=.246
    primary.rotation_euler.z=.116
    carbon=[material('Ice grains '+str(i),(.49*q,.53*q,.56*q),.03,.89,.031)
            for i,q in enumerate((.05,.076,.123,.19,.27,.368,.521,.641))]
    B=Parts()
    for j in range(356):
        x=j/356
        if .394<x<.463 or .842<x<.864 or rr.random()<.059:continue
        a=(1.196+(outer-1.196)*x)*r;b=a+(outer-1.196)*r*(.2+.78*rr.random())/356
        bright=.43+.13*sin(61*x)+.097*sin(31*x)+.21*rr.random()
        bright*=min(1,(1.-x)*5)*min(1,x*8)*(.46 if x<.34 or x>.888 else 1.)
        mat=carbon[round(7*min(1,max(.0,bright)))]
        count=256
        pts=[(radius*cos(tau*i/count),radius*sin(tau*i/count),0) for radius in (a,b) for i in range(count)]
        B.geo(pts,[(i,i+count,count+(i+1)%count,(i+1)%count) for i in range(count)],mat)
    bands=B.put('Aegir • outer debris ring',root0)
    bands.visible_glossy=False
    return root0

def crossing_stones():
    """A thin offshoot of the ring cuts the approach corridor. Not another meteoroid event."""
    rr=random.Random(4637)
    rocks=[stone('Carbonaceous fragment',regolith(),k*57,3) for k in range(7)]
    for k in range(327):
        a=V((rr.uniform(-107.,583.),rr.uniform(-13,87),rr.gauss(43,13)+50))
        r=.16+rr.random()**5*3.17
        velocity=V((-48.4+rr.uniform(-6.,6.),-4.26,-5.12))
        a.y-=68
        if k<4:
            a=V((284.+81*k,-85.-4*k,61.+5*k));r=1.34+.93*k
            velocity=V((-35.,6.7,-3.2))
        obj=rocks[k] if k<len(rocks) else clone(rocks[k%7],a)
        obj.animation_data_clear()
        obj.scale=(r,r,r)
        for t in (0.,.42,.68,1.):
            # The closest pieces visibly bend away as the port coils come online.
            d=max(0,t-.468)
            pos(obj,a+velocity*sec*t+V((0,-1.,.59))*(186.*d*d if k<4 else 17*d*d),1+t*(N-1))
            kv(obj,'rotation_euler',(k*.217+t*.341,k*1.297-t*.375,.4*t),1+t*(N-1))
    # Dielectric field lines hit the leading edge and wash aft in succession.
    for j in range(7):
        field=material('Folding field %02d'%j,(.102,.698,1.),0,.158,1.)
        mat=field.node_tree
        nn,li=graph(field)
        p=field.node_tree.nodes.get('Principled BSDF')
        a=nn('AddShader',{0:nn('BsdfTransparent').outputs[0],1:nn('Emission',{0:(.059,.462,.906,1.),1:0.}).outputs[0]})
        field.node_tree.nodes.remove(p)
        li(a.outputs[0],mat.nodes.get('Material Output').inputs[0])
        intensity=next(x for x in mat.nodes if x.bl_idname=='ShaderNodeEmission').inputs[1]
        u0=4.91+.201*j
        for tm,level in ((0,0),(u0,0),(u0+.31,.49),(u0+1,.067),(9.1,.033),(11.67,0)):
            kv(intensity,'default_value',level,1+tm*fps)
        xx=102.-j*14
        coords=[(xx-15*cos(a*.72),-34.97*cos(a),28.8+36.7*sin(a)) for a in np.linspace(-1.16,1.08,59)]
        edge=polyline('Travelling charge',coords,.023,field)
        edge.visible_shadow=False
        lamp=light('Field reflection',(xx,-36.,21.),(xx,-8.,10.),(.14,.561,1.),0,17.,'POINT')
        for tm,gain in ((0,0),(u0,0),(u0+.31,13142),(u0+1,1140),(11.99,280)):
            kv(lamp.data,'energy',gain,1+tm*fps)
    fragment=stone('Deflected stone',regolith(),746,4)
    fragment.scale=(1.46,1.83,1.04)
    for t in (0,4.9,5.8,6.14,6.46,7.2,9.37,12):
        dt=t-6.14
        pos(fragment,(57.81-18.1*dt,-36.8-6.1*abs(dt),29.8+2.04*dt+6.45*max(dt,0)),1+t*fps)
        kv(fragment,'rotation_euler',(.67*t,.22*t,.127*t+max(dt,0)*2.2),1+t*fps)
    # Impact propagates across the curved standoff field, then decays into a caustic.
    film=material('Port field • pressure wave',(.032,.36,.84))
    nn,li=graph(film)
    film.node_tree.nodes.remove(film.node_tree.nodes.get('Principled BSDF'))
    uv=nn('TexCoord').outputs['Generated']
    d=nn('VectorMath',{0:uv,1:(.5,0.,.5)},operation='DISTANCE').outputs['Value']
    def op(code,a,b):
        return nn('Math',{0:a,1:b},operation=code).outputs[0]
    wrinkle=nn('TexNoise',{'Vector':uv,'Scale':9.7,'Roughness':.47,'Detail':4.2}).outputs[0]
    phase=nn('Value')
    gain=nn('Value')
    for t,f in ((0,0),(5.93,0),(6.03,.51),(6.145,3.45),(6.244,1.27),(6.58,.67),(7.14,.21),(7.61,0)):
        kv(gain.outputs[0],'default_value',f,1+t*fps)
        kv(phase.outputs[0],'default_value',max(0,t-5.96)*.482,1+t*fps)
    r=op('ADD',d,op('MULTIPLY',.046,wrinkle))
    delta=op('ABSOLUTE',op('SUBTRACT',r,phase.outputs[0]),0)
    contour=op('POWER',op('MAXIMUM',0,op('SUBTRACT',1.,op('MULTIPLY',9.,delta))),3.)
    density=op('MULTIPLY',op('MULTIPLY',gain.outputs[0],contour),wrinkle)
    add=nn('AddShader',{0:nn('BsdfTransparent').outputs[0],1:nn('Emission',{0:(.127,.668,.98,1.),1:density}).outputs[0]})
    li(add.outputs[0],film.node_tree.nodes.get('Material Output').inputs[0])
    charge=sphere('Forward point defence',(57.81,7.,29.8),(48.,43.,47.),film,None,96)
    charge.visible_shadow=False;charge.visible_diffuse=False;charge.visible_glossy=False
    reflection=light('Scatter from ionised rock',(57.81,-35.38,29.8),(55,0,21),(.32,.71,.964),0,4.7,'POINT')
    for t,f in ((0,.01),(5.91,.01),(6.153,84823),(6.545,1911),(7.35,0)):kv(reflection.data,'energy',f,1+t*fps)
