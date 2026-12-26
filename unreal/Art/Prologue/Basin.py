"""Mesh of the rescue site. Centre and axis match the playable wreck."""
def ground(x,y):
    data=np.memmap(root/'Content/Geometry/Vigil.topo',mode='r',dtype='<u2',shape=(2049,2049))
    a=1024.+x/2.5;b=1024.+y/2.5
    i=a.astype('i');j=b.astype('i');u=a-i;v=b-j
    band=((data[j,i]*(1-u)+data[j,i+1]*u)*(1-v)+(data[j+1,i]*(1-u)+data[j+1,i+1]*u)*v)*.025-160.
    def g(w):return np.exp(-w*w)
    def st(a,b,d):
        s=np.clip((d-a)/(b-a),0.,1.);return s*s*(3-2*s)
    path=y-43.7-1.98*np.sin(.08*x)
    profile=1.-st(-128.,57.,x)
    scar=(3.59*g((abs(path)-42.)/8.8)-2.88*g(path/33.))*st(-386,-238,x)*profile
    drift=28.4*g((x-140)/81.8)*g((path+3.72)/43.)
    bulge=7.21*g((x+57.4)/43.4)*g((y+.80)/11.6)+4.05*g((x-40)/16.2)*g((y-.67)/8.76)
    area=np.hypot(x,y)
    grain=.46*np.sin(.21*x+.54*y+.56*np.sin(.36*y))+.32*np.cos(.47*y+.111*x)+.157*np.sin(.421*x-.772*y)
    ridge=2.64*(np.sin(.031*y+.16*np.sin(.174*x))+.71*np.sin(.07*x+.086*y))
    land=band+scar+drift+bulge+(ridge+grain)*st(26,162,area)
    # Grooved ice is polished at the actual points of contact.
    if shot not in ('fall','bowshock'):
        fract=abs(y+41.3+.23*x+1.23*np.sin(.47*x)+.39*np.sin(1.9*x))
        land+=.52*g((fract-2.)/1.03)-1.63*g(fract/.92)
    return land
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
    wire(sky.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=.085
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
