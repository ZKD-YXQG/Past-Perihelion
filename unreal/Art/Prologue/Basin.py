"""Mesh of the rescue site. Centre and axis match the playable wreck."""
load('SiteDatum')
def surface():
    m=material('Ground moraine',(.53,.589,.627),.02,.685)
    bs=m.node_tree.nodes.get('Principled BSDF')
    n,wire=graph(m)
    coord=n('NewGeometry');w=coord.outputs['Position']
    up=n('SeparateXYZ',{0:coord.outputs['Normal']}).outputs['Z']
    def band(scale,warp=0):
        return n('TexNoise',{'Vector':w,'Scale':scale,'Roughness':.69,'Detail':5.6,'Distortion':warp}).outputs[0]
    def scaled(value,coef,b=0):return n('Math',{0:value,1:coef,2:b},operation='MULTIPLY_ADD').outputs[0]
    def plus(a,b):return n('Math',{0:a,1:b},operation='ADD').outputs[0]
    def colorfac(col,f):return n('VectorMath',{0:col,'Scale':f},operation='SCALE').outputs[0]
    sandstone=band(.121,.71);frost=band(.012,.41);crystal=band(.79)
    shear=n('VectorMath',{0:w,1:(.14,.64,.47)},operation='MULTIPLY')
    sastrugi=n('TexNoise',{'Vector':shear.outputs[0],'Scale':.662,'Roughness':.64,'Detail':6.,'Distortion':.628}).outputs[0]
    q=plus(plus(scaled(frost,.211,-.11),scaled(sandstone,.36,-.174)),up)
    ice=n('MapRange',{'Value':q,'From Min':.576,'From Max':.875,'To Min':.035,'To Max':1.},interpolation_type='SMOOTHSTEP').outputs[0]
    albedo=n('MixRGB',{0:ice,1:(.034,.039,.044,1.),2:(.724,.796,.839,1.)})
    fine=plus(plus(scaled(sastrugi,.45,.44),scaled(sandstone,.39)),scaled(crystal,.171))
    wire(colorfac(albedo.outputs[0],fine),bs.inputs['Base Color'])
    wire(scaled(sastrugi,.39,.368),bs.inputs['Roughness'])
    rough=n('Bump',{'Height':sandstone,'Strength':.49,'Distance':1.57})
    drift=n('Bump',{'Normal':rough.outputs[0],'Height':sastrugi,'Strength':.53,'Distance':.62})
    wire(n('Bump',{'Normal':drift.outputs[0],'Height':crystal,'Strength':.566,'Distance':.12}).outputs[0],bs.inputs['Normal'])
    count=935 if shot not in ('fall','bowshock') else 1181
    if selection.startswith('draft='):
        count=535 if shot not in ('fall','bowshock') else 673
    t=np.linspace(-1,1,count,dtype=np.float32)
    u=t*(158+843*t**2+1500*t**6) if shot not in ('fall','bowshock') else t*(1134+1367*t**4)
    x,y=np.meshgrid(u,u)
    z=ground(x,y)
    if shot in ('fall','bowshock'):
        # Fold the playable survey into the much larger circumpolar terrain.
        margin=np.clip((np.maximum(abs(x),abs(y))-1840.)/659.,0.,1.)
        if shot=='bowshock':
            alpha=(abs(x)**6+abs(y)**6)**(1./6.)+131*np.sin(.00361*y+1.329*np.sin(.0039*x))+37*np.cos(.0127*x-.0082*y)
            margin=np.clip((alpha-1541.)/774.,0.,1.)
        z-=margin*margin*(3.-2.*margin)*(z+109.)

    m0=bpy.data.meshes.new('The ice divide')
    verts=np.stack([x,y,z],axis=2).astype('f')
    m0.vertices.add(count*count);m0.vertices.foreach_set('co',verts.reshape(-1))
    start=np.arange(count*count,dtype='i').reshape(count,count)[:-1,:-1].reshape(-1)
    faces=(start[:,None]+np.array([0,1,count+1,count],dtype='i')[None,:]).reshape(-1)
    m0.loops.add(len(faces));m0.loops.foreach_set('vertex_index',faces)
    m0.polygons.add(len(start));m0.polygons.foreach_set('loop_start',np.arange(0,len(faces),4,dtype='i'))
    m0.polygons.foreach_set('use_smooth',np.ones(len(start),dtype='?'))
    m0.update(calc_edges=True)
    m0.materials.append(m)
    ob('Basin • 07',m0)
def weather(mist,limit,blue=.39):
    s.world.use_nodes=True
    n,wire=graph(s.world)
    sky=n('TexSky')
    sky.sun_elevation=rad(12.8);sky.sun_rotation=rad(154.)
    sky.sun_intensity=.673;sky.sun_size=rad(1.64);sky.ozone_density=1.38;sky.aerosol_density=1.16;sky.air_density=1.38
    bg=s.world.node_tree.nodes.get('Background')
    daylight=sky.outputs[0]
    if shot in ('coast','bowshock'):
        # Sky Texture goes dark below the local horizontal. Up here the
        # apparent horizon lies several degrees below it. Join across the
        # tangent using a sunward-tinted scattering layer on the sky ray.
        view=n('TexCoord').outputs['Generated']
        ray=n('SeparateXYZ',{0:view})
        lat=n('Math',{0:ray.outputs[2]},operation='ABSOLUTE').outputs[0]
        haze=n('MapRange',{'Value':lat,'From Min':.031,'From Max':.307,'To Min':1.,'To Max':0.},
               interpolation_type='SMOOTHSTEP').outputs[0]
        grain=n('TexNoise',{'Vector':view,'Scale':18.,'Detail':5.3,'Roughness':.625,'Distortion':.62})
        fac=n('Math',{0:grain.outputs[0],1:1.32},operation='MULTIPLY').outputs[0]
        glow=n('MixRGB',{0:fac,1:(4.26,6.32,11.75,1.),2:(8.91,10.28,13.01,1.)}).outputs[0]
        amount=n('Math',{0:haze,1:n('LightPath').outputs['Is Camera Ray']},operation='MULTIPLY')
        daylight=n('MixRGB',{0:amount.outputs[0],1:daylight,2:glow}).outputs[0]
    wire(daylight,bg.inputs[0]);bg.inputs[1].default_value=.085
    s.view_layers[0].use_pass_mist=True
    cfg=s.world.mist_settings
    cfg.falloff='LINEAR';cfg.start=mist;cfg.depth=limit
    optics(1.23,.218,.058)
    tree=s.compositing_node_group
    A=next(g for g in tree.nodes if g.bl_idname=='CompositorNodeRLayers')
    haze=tree.nodes.new('ShaderNodeMix');haze.data_type='RGBA'
    target=A.outputs[0].links[0].to_socket
    haze.inputs[7].default_value=(.233,.319,blue,1.)
    falloff=tree.nodes.new('ShaderNodeMath');falloff.operation='MULTIPLY';falloff.inputs[1].default_value=.617
    tree.links.new(A.outputs['Mist'],falloff.inputs[0]);tree.links.new(falloff.outputs[0],haze.inputs[0])
    tree.links.new(A.outputs[0],haze.inputs[6])
    if shot in ('coast','bowshock','strikeice','hush'):
        # Cycles already denoised the linear plate. A second pass erased
        # subpixel ejecta and soft-edged structure in the volume.
        tree.links.new(haze.outputs[2],target)
    else:
        clean=tree.nodes.new('CompositorNodeDenoise')
        tree.links.new(haze.outputs[2],clean.inputs[0]);tree.links.new(clean.outputs[0],target)
    sun((.793,.115,.244),(1.,.773,.559),4.67,2.31)
    sun((-.421,-.833,.597),(.37,.62,.89),.87,9.88)
    s.view_settings.exposure=-.425
def fieldstones():
    m=regolith()
    seed=[stone('Shale chips',m,i*23,4 if i<4 else 3) for i in range(14)]
    points=[]
    for i in range(290):
        a=rng.uniform(-371,290)
        b=rng.uniform(-277,265)
        stretch=rng.uniform(.16,2.97)
        for j in range(6):
            x=a+rng.gauss(0,6.1)
            y=b+rng.gauss(0,4.7)
            if abs(x-12.)<11 and abs(y)<31:continue
            if -301<x<225 and -10<y<75:continue
            points.append((x,y,stretch*(1.-.14*j)))
    h=ground(np.array([x for x,y,r in points]),np.array([y for x,y,r in points]))
    for i,(x,y,r) in enumerate(points):
        v=(x,y,h[i]-r*.412)
        q=seed[i] if i<len(seed) else clone(seed[i%len(seed)],v)
        q.location=v;q.scale=(1.271*r,.931*r,.823*r);q.rotation_euler=(.27,rng.uniform(-.51,.51),rng.gauss(.19,.71))
