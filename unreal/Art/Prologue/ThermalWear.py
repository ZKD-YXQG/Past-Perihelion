"""Accumulated thermal damage. Coordinates are tied to the longitudinal
pressure spine, so soot does not disappear on the cut to the resting wreck.
"""
def ablate8(m,slot):
    p=m.node_tree.nodes['Principled BSDF']
    n,L=graph(m)
    def ma(op,a,b):return n('Math',{0:a,1:b},operation=op).outputs[0]
    def add(a,b):return ma('ADD',a,b)
    def mul(a,b):return ma('MULTIPLY',a,b)
    def clamp8(a,lo,hi):return n('MapRange',{'Value':a,'From Min':lo,'From Max':hi},interpolation_type='SMOOTHSTEP').outputs[0]
    def scale(a,b):return n('VectorMath',{0:a,'Scale':b},operation='SCALE').outputs[0]
    def stretch(a,b):return n('VectorMath',{0:a,1:b},operation='MULTIPLY').outputs[0]
    def blend(a,b,t):return n('MixRGB',{0:t,1:a,2:b}).outputs[0]
    co=n('TexCoord',object=hull).outputs['Object']
    xyz=n('SeparateXYZ',{0:co})
    x,y,z=xyz.outputs
    forward=clamp8(x,82.,248.)
    windward=clamp8(z,13.,-36.)
    port=clamp8(y,-6.,-40.)
    stain=mul(clamp8(x,-226.,-101.),clamp8(x,-29.,-113.))
    deposit=mul(stain,mul(port,clamp8(ma('ABSOLUTE',z,0),37.,6.)))
    def patch(f,d,dist):
        return n('TexNoise',{'Vector':stretch(co,f),'Scale':1.,'Detail':d,'Roughness':.658,'Distortion':dist}).outputs[0]
    # Hotward armour and leeward seams weather at different rates. The
    # punctured drive is already stained, before peak atmospheric heating.
    streak=patch((.018,.131,.166),5.7,.54)
    pit=patch((.247,.535,.532),3.7,.244)
    climate=add(mul(.733,windward),add(mul(.718,forward),mul(.281,deposit)))
    coverage=clamp8(add(climate,add(mul(streak,1.63),mul(pit,.893))),1.421,2.421)
    cooling=n('Value').outputs[0]
    heating=n('Value').outputs[0]
    for i in range(53):
        age=clock8(i/52.,sec,fps)+(-14. if shot=='coast' else 0. if shot=='bowshock' else 12. if shot=='strikeice' else 47.)
        growth=smooth((age-.738)/6.771)
        after=exp(-max(0.,age-6.88)*.278)
        q=(.0001+.9999*smooth((age-.41)/3.16))*after
        frame=1+(N-1)*i/52.
        kv(cooling,'default_value',growth,frame)
        kv(heating,'default_value',q if age<28. else 0.,frame)
    mark=mul(coverage,add(mul(.826,cooling),mul(.263,deposit)))
    # Cut the sky reflection, desaturate and expose the rough sub-layer.
    if p.inputs['Base Color'].is_linked:original=p.inputs['Base Color'].links[0].from_socket
    else:original=tuple(p.inputs['Base Color'].default_value)
    char=scale((.081,.048,.034),add(.164,mul(.923,pit)))
    L(blend(original,char,mark),p.inputs['Base Color'])
    if p.inputs['Roughness'].is_linked:
        old=p.inputs['Roughness'].links[0].from_socket
        L(ma('MINIMUM',.926,add(old,mul(.384,mark))),p.inputs['Roughness'])
    if shot=='hush':return
    fractured=clamp8(add(mul(.793,pit),mul(.207,streak)),.556,.769)
    if slot in (1,8,6):
        cracks=n('TexVoronoi',{'Vector':stretch(co,(.456,.566,.648)),'Scale':1.},feature='DISTANCE_TO_EDGE')
        fissure=clamp8(cracks.outputs['Distance'],.035,.006)
        fractured=add(fractured,mul(1.31,fissure))
    hot=mul(heating,mul(coverage,add(mul(.321,climate),mul(2.82,fractured))))
    L(mul(hot,mul(climate,climate)),p.inputs['Emission Strength'])
    L(blend((.871,.046,.003,1.),(1.,.491,.063,1.),mul(.532,fractured)),p.inputs['Emission Color'])
    m.cycles.emission_sampling='NONE'
for slot8 in (0,1,2,3,6,8,9,11):ablate8(F[slot8],slot8)
for slot8 in (4,7,10):
    emiss(F[slot8]).default_value=.017 if slot8==4 else .087
    F[slot8].cycles.emission_sampling='NONE'

# Trailing coolant from the real puncture, growing optically thick in the
# lower atmosphere. Flames stay at the broken supply, not in empty vacuum.
if shot not in ('hush','coast'):
    entry8=shot=='bowshock'
    phase8=0 if entry8 else 12.
    load('Outflow')
    glow=light('Pressure loss',(-107.,-53.,4.12),None,(1.,.157,.033),0.,5.74,'POINT',parent=hull)
    for i in range(65):
        t=phase8+i*(sec-1./fps)/64.
        power=.32+smooth((t-3.54)/4.)*(1.-smooth((t-14.6)/3.))
        kv(glow.data,'energy',power*(79241.+12932.*sin(8.12*t)+6511.*sin(t*11.47)),1+i*(N-1)/64.)
