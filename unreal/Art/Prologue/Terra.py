"""Earth at geostationary altitude. Solar System Scope maps, CC BY 4.0.
A separate radiance for direct sunlight, the night side and the limb. World in m,
planet rendered at 1:100 scale (physical angle, remote enough for the shot length).
"""
plates=Path(os.getenv('PP_PLATES',str(cache/'Maps')))
def earth(ray,sundir,yaw=-.45,tilt=-.30,range_m=421640):
    m=material('Sol III  |  scattering',(.018,.042,.09))
    n,wire=graph(m)
    def v(op,a,b):return n('VectorMath',{0:a,1:b},operation=op).outputs[0]
    def gain(a,b):return n('VectorMath',{0:a,'Scale':b},operation='SCALE').outputs[0]
    def mathnode(op,a,b):return n('Math',{0:a,1:b},operation=op).outputs[0]
    def ramp(t,a,b):
        return n('MapRange',{'Value':t,'From Min':a,'From Max':b},interpolation_type='SMOOTHERSTEP',clamp=True).outputs[0]
    def mul(a,b):return mathnode('MULTIPLY',a,b)
    def add(a,b):return mathnode('ADD',a,b)
    inp=n('TexCoord');uv=inp.outputs['UV']
    day,night,cloud=[n('TexImage',{0:uv},image=loadtex(plates/('8k_earth_'+name+'.jpg')),interpolation='Linear').outputs[0] for name in ('daymap','nightmap','clouds')]
    norm=n('NewGeometry').outputs['Normal']
    dot=n('VectorMath',{0:norm,1:tuple(V(sundir).normalized())},operation='DOT_PRODUCT').outputs[1]
    limb=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    rayleigh=mathnode('POWER',limb,3.7)
    sunlit=ramp(dot,-.14,.51)
    daylight=mul(ramp(dot,-.118,.107),add(.08,mul(1.16,mathnode('POWER',mathnode('MAXIMUM',dot,.0),.69))))
    direct=v('ADD',v('MULTIPLY',day,(.67,.65,.56)),(.004,.022,.059))
    c=n('RGBToBW',{0:cloud}).outputs[0]
    reflection=n('MixRGB',{0:mul(c,1.14),1:direct,2:(.599,.696,.756,1)},use_clamp=True).outputs[0]
    surface=gain(reflection,daylight)
    cities=gain(v('MULTIPLY',night,(1.,.77,.54)),mul(mul(.93,ramp(dot,.063,-.17)),mathnode('SUBTRACT',1.,mul(.78,c))))
    horizon=gain((.114,.47,1.),mul(add(.012,mul(1.87,rayleigh)),add(.021,mul(.91,ramp(dot,-.27,.38)))))
    line=gain((1.,.247,.061),mul(mul(.021,ramp(dot,-.22,-.02)),ramp(dot,.12,-.05)))
    radiance=v('ADD',v('ADD',surface,cities),v('ADD',horizon,line))
    radiance=v('ADD',radiance,gain((.67,.868,1.0),mul(mul(3.4,mathnode('POWER',limb,19.)),ramp(dot,-.21,.30))))
    wire(n('Emission',{0:radiance}).outputs[0],m.node_tree.nodes['Material Output'].inputs[0])
    m.cycles.emission_sampling='NONE'
    centre=V(ray).normalized()*range_m
    o=sphere('Earth   /   35 786 km',centre,range_m*(6378/42164),m,None,512)
    o.rotation_euler=(tilt,.02,yaw)
    o.visible_shadow=False;o.visible_diffuse=False
    return o
