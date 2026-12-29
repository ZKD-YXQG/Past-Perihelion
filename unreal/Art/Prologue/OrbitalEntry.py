"""Unpowered 14 s transfer. The camera stays on the inertial platform.
The wide satellite, optical depth, sun, upper cloud sheets, angular state
and plate lighting meet the following entry exposure at the same boundary.
"""
# SPDX-License-Identifier: MIT
import json
load('Basin')
hull=vessel
chute12=json.loads((cache/'KeplerContact.json').read_text('utf8'))
def seconds12(v):return clock8(v,sec,fps)
def out12(v):
    # The original orbital dolly travelled ten camera seconds. The new
    # take is exposed at 14 s directly, with matching end velocity.
    t=seconds12(v)
    return drift_seconds(t)
def fall12(a,b,t):return smooth((t-a)/(b-a))

def transit12():
    # Expand the angular size on a continuous flight through a curved
    # atmosphere. Hold the original star lighting as the leading edge
    # crosses into the lower light of the limb.
    cold=[o for o in s.objects if o.type=='LIGHT' and o.data.type=='SUN']
    env=s.world.node_tree.nodes['Background']
    stars=env.inputs[0].links[0].from_socket
    weather(167.,6210.)
    n,L=graph(s.world)
    sky=env.inputs[0].links[0].from_socket
    syn=n('MixRGB',{0:0.,1:stars,2:sky})
    L(syn.outputs[0],env.inputs[0])
    kcurve(syn.inputs[0],'default_value',lambda v:fall12(6.93,12.3,seconds12(v)),61)
    kcurve(env.inputs[1],'default_value',lambda v:.023+1.537*(1.-fall12(.1,8.51,seconds12(v))),72)
    for o in s.objects:
        if o.type!='LIGHT' or o.data.type!='SUN':continue
        key=o.data.energy
        if o in cold:fade(o.data,lambda v:key*(1.-fall12(1.71,10.73,seconds12(v))),n=64)
        else:fade(o.data,lambda v:key*.316*fall12(3.29,13.9,seconds12(v)),n=64)
    # The sun catches the back of the ship for the duration of the crossing.
    dawn=sun((.031,.966,-.253),(.171,.521,1.),0.,3.7)
    fade(dawn.data,lambda v:2.36*exp(-((seconds12(v)-6.642)/2.547)**2),n=70)
    sunrise=sun((.689,-.369,-.66),(.976,.483,.19),0.,4.1)
    fade(sunrise.data,lambda v:.644*exp(-((seconds12(v)-7.204)/1.74)**2),n=70)
    kcurve(s.view_settings,'exposure',lambda v:.07-.495*fall12(1.83,10.63,seconds12(v)),53)
    radius=73540.
    horizon=axis('Eos / orbital frame')
    bearing=V((.372,.523,-.767)).normalized()
    # Constant radius, tangential motion and decreasing radial separation.
    kcurve(horizon,'location',lambda v:bearing*(radius*(1.012+.599*max(0.,1.-v)**1.517))+V((.053,-.023,0))*radius*(1-v),140)
    planetBody=destination((0,0,0),radius,.583)
    planetBody.parent=horizon
    kcurve(planetBody,'rotation_euler',lambda v:(.583-.21*v,.231+.159*v,.89-.422*v),48)
    planetBody.visible_shadow=False
    planetBody.visible_diffuse=False
    painted=planetBody.data.materials[0]
    n,L=graph(painted)
    output=painted.node_tree.nodes.get('Material Output').inputs[0]
    mix=n('MixShader',{1:output.links[0].from_socket,2:n('BsdfTransparent').outputs[0]})
    L(mix.outputs[0],output)
    kcurve(mix.inputs[0],'default_value',lambda v:fall12(7.01,11.84,seconds12(v)),72)
    # One continuous horizon. In world coordinates the perpendicular distance
    # from the planet centre to the sightline is |(x-centre) cross ray|.
    # Unlike a stack of shells the result does not step at layer boundaries.
    # The high branch is an exponential column at tangent altitude. Below
    # the limb, a finite slant approximation terminates on the cloud deck.
    m=transparent7('Eos / optical column')
    n,L=graph(m)
    g=n('NewGeometry').outputs
    def scalar(op,x,y=0.):
        return n('Math',{0:x,1:y},operation=op).outputs[0]
    def mul(x,y):return scalar('MULTIPLY',x,y)
    def add(x,y):return scalar('ADD',x,y)
    def vec(op,x,y):return n('VectorMath',{0:x,1:y},operation=op).outputs[0]
    ray=g['Incoming']
    centre=n('ObjectInfo').outputs['Location']
    vector=vec('SUBTRACT',g['Position'],centre)
    tangent=vec('CROSS_PRODUCT',vector,ray)
    impact=mul(n('VectorMath',{0:tangent},operation='LENGTH').outputs['Value'],1./radius)
    altitude=add(impact,-1.)
    outer=scalar('MAXIMUM',altitude)
    inner=scalar('MAXIMUM',mul(-1.,altitude))
    # Smoothly extinguish below the forward limb and before the finite
    # outer boundary. The surface is never illuminated a second time.
    f=n('Value').outputs[0]
    kcurve(f,'default_value',lambda v:1.-fall12(6.47,9.31,seconds12(v)),76)
    def zone(a,b):
        return n('MapRange',{'Value':altitude,'From Min':a,'From Max':b},
                 interpolation_type='SMOOTHSTEP').outputs[0]
    one=mul(add(1.,mul(-1.,g['Backfacing'])),f)
    gate=mul(one,mul(zone(-.35,-.024),add(1.,mul(-1.,zone(.046,.064)))))
    def column(scale,depth):
        outside=scalar('EXPONENT',mul(-1./scale,outer))
        inside=scalar('POWER',add(1.,mul(1./depth,inner)),-.82)
        return mul(gate,mul(outside,inside))
    dust=column(.00249,.0053)
    blue=column(.00624,.0181)
    high=column(.01282,.0312)
    sunward=n('VectorMath',{0:vector,1:(.58/radius,-.44/radius,.34/radius)},operation='DOT_PRODUCT').outputs['Value']
    day=scalar('MAXIMUM',.451,add(.962,mul(.643,sunward)))
    def tint(c,energy):
        return n('VectorMath',{0:c,'Scale':energy},operation='SCALE').outputs[0]
    scatter=vec('ADD',tint((.0041,.032,.156),high),
               vec('ADD',tint((.021,.217,1.08),blue),tint((.711,1.56,2.17),dust)))
    emit=n('Emission',{0:scatter,1:day})
    transparency=add(1.,mul(-1.,add(mul(.541,dust),mul(.452,blue))))
    through=n('BsdfTransparent',{0:transparency})
    L(n('AddShader',{0:through.outputs[0],1:emit.outputs[0]}).outputs[0],
      m.node_tree.nodes.get('Material Output').inputs[0])
    layer=sphere('Atmospheric tangent',(0,0,0),radius*1.067,m,horizon,192)
    layer.visible_shadow=False;layer.visible_diffuse=False
    s.cycles.transparent_max_bounces=64
    mist=next(node for node in s.compositing_node_group.nodes if node.bl_idname=='ShaderNodeMix')
    for t,color in ((0,(.017,.069,.141,1.)),(3.21,(.034,.137,.317,1.)),(6.54,(.049,.171,.367,1.)),(9.1,(.029,.092,.213,1.)),(13.93,(.022,.051,.101,1.))):
        kv(mist.inputs[7],'default_value',color,1+fps*t)
    for node in s.compositing_node_group.nodes:
        if node.bl_idname=='ShaderNodeMath':
            kcurve(node.inputs[1],'default_value',lambda v:.056*fall12(0.,4.8,seconds12(v))+.587*fall12(4.33,12.3,seconds12(v)),72)
        if node.bl_idname=='CompositorNodeGlare' and node.inputs['Type'].default_value=='Fog Glow':
            node.inputs['Strength'].default_value=.347;node.inputs['Threshold'].default_value=.731
    # Real decelerating survey coordinates meet the curved cloud deck of
    # bowshock. The shelf is hidden by the distant hemisphere before ingress.
    canopy=axis('Cloud deck / survey coordinates')
    names=set(s.objects)
    load('CloudDeck')
    for o in list(s.objects):
        if o not in names:
            o.parent=canopy
            if o.type=='MESH':
                for m in o.data.materials:
                    n,L=graph(m)
                    c=n('TexCoord',object=canopy).outputs['Object']
                    geom=next((node for node in m.node_tree.nodes if node.bl_idname=='ShaderNodeNewGeometry'),None)
                    if geom:
                        for conn in list(geom.outputs[0].links):L(c,conn.to_socket)
    def place(v):
        secTo=seconds12(v)-14.
        u=-ENTRY+secTo
        loc=V(origin8(u,chute12['height']))
        # The long-range layer shares only the last few seconds of the local
        # chart. Keep it below the planet, then bring it through the limb.
        return -loc+V((0,0,-393000.*(1.-fall12(4.,12.44,seconds12(v)))))
    kcurve(canopy,'location',place,N-1)
    light12=light('Coolant seam',(-107.,-53.,4.12),None,(1.,.157,.033),0.,5.74,'POINT',parent=hull)
    fade(light12.data,lambda v:.32*(79241.+12932.*sin(8.12*(seconds12(v)-14.))+6511.*sin((seconds12(v)-14.)*11.47)),n=113)
    print('TRANSFER_PASS',s.render.fps,N,'entry pose',tuple(round(i,3) for i in attitude(-ENTRY)),flush=True)
transit12()
load('ThermalWear')
originTime=-14.
airborne=True
load('UpperAir')
# Exact constant-scale tangents at the optical join. Spacecraft attitude
# already meets the inertial/entry derivative at zero atmospheric time.
def match12(t):return transfer_eye(seconds12(t))
kcurve(vessel,'rotation_euler',lambda t:coast_bank(out12(t)),N-1)
exodus7(None,F,10.)
camera(match12)
