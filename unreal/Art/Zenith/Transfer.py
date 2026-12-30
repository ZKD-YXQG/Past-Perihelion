"""Supplemental negatives from the user's completed Kepler vessel, not stills.
1..130  remove support and cycle the first petal bank
141..289  fly the louvre test
301..499  tug camera and yard separation
511..1050  leave the berth under six true volumes
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CameraLab import *
sys.path.insert(0,str(here.parent/'Prologue'))
from Propulsion import MAIN,PORTS
s=bpy.context.scene
dest=Path(sys.argv[-1]).resolve()
if not bpy.data.filepath or Path(bpy.data.filepath).resolve()==dest or '--factory-startup' not in sys.argv:
    raise RuntimeError('Open a reference master, supply a different output')
assert s.frame_end==2160 and s.render.fps==60 and 'Services.json' in B.texts
s.frame_set(2158)
ship=B.objects['ASTERIA   /   PP-07']
yard=B.objects['Kepler • induction slipway']
planet=B.objects['Earth   /   35 786 km']
# Retain every compartment and cable. Capture the locked transforms once,
# before any service cart or cable is allowed to move on the new time line.
for ob in list(s.objects):
    ob.animation_data_clear()
    if ob.type in ('LIGHT','CAMERA'):ob.data.animation_data_clear()
for m in B.materials:
    if m.node_tree:m.node_tree.animation_data_clear()
    m.animation_data_clear()
s.animation_data_clear()
s.timeline_markers.clear()
s.frame_start=1;s.frame_end=1050
s.name='02  /  Flight hardware'
s.view_settings.exposure=.258
s.render.use_motion_blur=True
s.render.motion_blur_shutter=.349
s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1;s.cycles.glossy_bounces=2
s.cycles.transmission_bounces=2;s.cycles.sample_clamp_indirect=1.97
s.cycles.volume_bounces=0
s.cycles.volume_step_rate=1.21
for j,label in [(1,'03  /  Jack clear'),(141,'10  /  Belleville shutter'),
                (301,'12  /  Yard clear'),(511,'01B  /  Commit to flight')]:
    s.timeline_markers.new(label,frame=j)
s.frame_set(1)
import Drive
swatch=Drive.radiance.make()
for ink in [Drive.radiance,Drive.hot]:
    ma=ink.make();bs=ma.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Emission Color'].default_value=(*ink.linear,1.)
    bs.inputs['Emission Strength'].default_value=0.
for m in [Drive.faceplate,Drive.lilac,Drive.cold,Drive.graphite,iron,pearl,
          zinc,slate,copper,greige,paint,ash,brass]:
    patina(m.make(),3.713,.157,.0151)
spine=rig('ZSpine',O,ship)
for slot in PORTS:
    axis=V(slot['axis']);tip=V(slot['at'])
    if not 'templateTrim' in globals():
        templateTrim=rig('ZValve',tip,ship)
        templateTrim.rotation_euler=(-X).rotation_difference(axis).to_euler()
        obj=templateTrim
    else:obj=instance(templateTrim,tip,ship,(-X).rotation_difference(axis).to_matrix())
    obj.scale=V((slot['radius'],)*3)
doors=[]
for k in range(17):
    pivot=parts['ZPivot%02d'%k].pivot
    leaf=rig('ZFin',pivot,ship) if not doors else instance(doors[0],pivot,ship,I)
    doors.append(leaf)
# Volume material is integrated through the emitting gas. An axial taper,
# narrow ion column and travelling shocks remain continuous from every view.
def jet_model():
    m=B.materials.new('Magnetic exhaust / emission only')
    m.use_nodes=True
    nt=m.node_tree;nt.nodes.clear()
    uv=node(nt,'TexCoord')
    spl=node(nt,'SeparateXYZ');plug(nt,uv.outputs['Object'],spl.inputs[0])
    def mul(a,b):return op(nt,'MULTIPLY',a,b)
    def plus(a,b):return op(nt,'ADD',a,b)
    def neg(a):return mul(a,-1.)
    def expq(a):return op(nt,'POWER',2.718282,neg(a))
    def sq(a):return mul(a,a)
    x=neg(spl.outputs[0]);y=spl.outputs[1];z=spl.outputs[2]
    wave=node(nt,'Value')
    for f,k in [(1,0.),(501,0.),(1050,98.16)]:
        wave.outputs[0].default_value=k;wave.outputs[0].keyframe_insert('default_value',frame=f)
    phase=plus(mul(x,3.781),mul(wave.outputs[0],-.019))
    compression=plus(.487,mul(.397,op(nt,'SINE',phase)))
    roll=plus(mul(y,3.741),mul(z,6.883))
    ripple=op(nt,'SINE',plus(plus(mul(x,5.17),roll),neg(wave.outputs[0])))
    width=plus(plus(.158,mul(compression,-.092)),mul(ripple,.0098))
    centre=op(nt,'DIVIDE',plus(sq(y),sq(z)),width)
    reach=op(nt,'MAXIMUM',.0,plus(1.,mul(x,-1./12.68)))
    fade=mul(reach,reach)
    core=mul(expq(mul(centre,1.673)),mul(fade,plus(1.127,compression)))
    veil=mul(expq(mul(centre,.341)),fade)
    inner=mul(expq(mul(centre,6.631)),compression)
    em=node(nt,'VolumePrincipled');em.inputs['Density'].default_value=0.
    em.inputs['Blackbody Intensity'].default_value=0.
    power=mul(plus(mul(core,.214),plus(mul(veil,.058),mul(inner,.527))),mul(reach,plus(.38,mul(.62,reach))))
    plug(nt,power,em.inputs['Emission Strength'])
    # Volume codegen in Cycles 5.1 cannot fold a legacy MixRGB with
    # a constant input here. Assemble the three emissive channels explicitly.
    hue=node(nt,'CombineXYZ')
    for i,(cold,bright,peak) in enumerate([(.046,.162,1.436),(.147,.739,1.481),(.819,1.279,1.632)]):
        plug(nt,plus(cold,plus(mul(core,bright-cold),mul(inner,peak-bright))),hue.inputs[i])
    plug(nt,hue.outputs[0],em.inputs['Emission Color'])
    out=node(nt,'OutputMaterial')
    plug(nt,em.outputs[0],out.inputs['Volume'])
    if hasattr(m.cycles,'volume_step_rate'):m.cycles.volume_step_rate=1.33
    if hasattr(m.cycles,'emission_sampling'):m.cycles.emission_sampling='NONE'
    return m
plasma=jet_model()
part('Exhaust envelope')
lathe(O,-X,[(.005,1.12),(2.361,1.28),(9.23,1.12),(12.709,.842)],iron,32,False,True)
shrouds=[];arcs=[];beams=[];vanes=[];stators=[];bells=[]
for i,port in enumerate(MAIN):
    scale=port['radius']*.1
    carrier=group('Nozzle / M%d'%(i+1),V(port['exit']),ship)
    carrier.scale=V((scale,)*3)
    def clone(name,bank):
        a=rig(name,O,carrier) if not bank else instance(bank[0],O,carrier,I)
        bank.append(a);return a
    clone('ZSocket',shrouds)
    clone('ZFocus',stators)
    carrier['diameter']=port['radius']*2.
    for j in range(16):
        a=rx(22.5*j);station=a@parts['ZVane'].pivot
        ob=rig('ZVane',station,carrier) if not vanes else instance(vanes[0],station,carrier,a)
        vanes.append(ob)
    c=clone('Exhaust envelope',beams)
    for child in c.children:
        child.data.materials[0]=plasma
        child.visible_shadow=False;child.visible_diffuse=False
    arc=lamp('Ignition / M%d'%(i+1),(-8.,0.,0.),O,0.,(.15,.594,1.),3.82,'POINT',carrier)
    arcs.append(arc)
    bells.append(carrier)
# Removable support. Three jaws retract radially before the cart moves back.
jack=group('Maintenance jack',V(MAIN[0]['exit']))
gold=Finish('Assembly amber','e58d27',.329,.476)
caution=vivid('Dock witness','ffc475',2.71)
part('Release fixture')
for x,r,m in [(0.,2.227,slate),(-1.58,1.899,iron),(-2.63,1.717,copper),
              (-3.45,1.686,slate),(-5.031,2.274,iron),(-6.81,2.203,gold)]:
    cyl((x,0,0),X,r,.967,m,57,.111)
cyl((-6.279,0,0),X,1.412,11.774,slate,64,.167)
for j in range(18):
    a=rx(j*20.)
    collar(a@V((-6.954,1.794,0)),a@V((-.752,1.794,0)),.134,greige if j%3 else copper)
    box(a@V((-5.344,2.247,0)),(1.322,.283,.319),zinc,.061,a)
    cyl(a@V((.573,1.865,0)),X,.079,.393,slate,10)
ring((.508,0,0),X,1.873,.046,.066,caution,64,.022)
cyl((.682,0,0),X,.688,.587,brass,46,.047)
rig('Release fixture',O,jack)
part('Jack jaws')
box((-1.181,2.931,0),(2.49,3.731,1.038),iron,.211,I,2)
box((1.14,4.389,0),(3.882,1.46,1.629),gold,.217,I,2)
box((3.23,4.112,0),(.892,1.732,1.297),greige,.176)
box((3.821,3.829,0),(.378,.912,1.177),rubber,.072)
for j in (-1,1):
    collar((-.951,3.421,.826*j),(2.837,4.139,.826*j),.189,zinc,brass)
    cyl((-.784,3.418,1.021*j),Z,.714,.462,slate,26,.081)
    bolts((-.784,3.418,1.261*j),Z,.53,.061,zinc,8)
    box((1.782,4.031,.798*j),(1.,.473,.141),soot,.047)
    box((1.783,4.043,.886*j),(.482,.214,.046),caution,.011)
jaws=[]
for j in range(3):
    a=rx(j*120.)
    ob=rig('Jack jaws',O,jack) if not jaws else instance(jaws[0],O,jack,a)
    jaws.append(ob)
tool=lamp('Inspection / narrow strip',(-273.,-18.22,37.),(-255.,0.,24.),3851.,(1.,.698,.341),11.17,height=1.37)
yardKey=lamp('Gantry / white strip',(-246.,6.,42.),(-256.,-11.,22.),3281.,(.417,.781,1.),14.85,height=2.06)
# Original tug chassis, taken from the editable local fleet.
import Rescue
skiffs=[]
for j in range(2):
    rotor=rig('Rescue',O) if not j else instance(skiffs[0],O,None,I)
    skiffs.append(rotor)
    rotor.scale=V((.468,)*3)
    lamp('Tug / spot',(.622,0.,-4.),(16.,11.,-28.),13342.,(.88,.752,.517),6.227,parent=rotor,height=2.86)
# The hull runs from the shadow of its gantry into reflected daylight.
refill=lamp('Terra / moving bounce',(-.37,.829,.456),O,0.,(.581,.774,1.),.093,'SUN')
cam=camera(s,41.,3.8,1.521)
cam.data.clip_end=860000.
s.camera=cam
frames=sorted(set(range(1,1051,3))|{1,130,141,289,301,499,511,1050})
for f in frames:
    # Keep the physical ship stationary in its own frame. Translate the dock,
    # and only the dock, when pointing a track camera on the outbound side.
    if f<140:
        u=(f-1)/129.
        eye=V((-281.177-3.766*u,-24.74+19.76*u,24.017+17.45*u))
        target=V((-254.9,-3.86+3.06*u,18.96+10.163*u))
        lens=42.+5.*u;bank=-11.7+17.14*u
    elif f<300:
        u=(f-141)/148.
        eye=V((-164.+103.776*u,-11.71+24.21*u,58.441-4.631*u))
        target=V((-112.+124.441*u,-2.21,51.04-12.191*u))
        lens=26.17;bank=6.11-11.31*u
    elif f<510:
        u=(f-301)/198.
        eye=V((-289.-359.*u,-293.-396.*u,161.+38.11*u))
        target=V((-89.+88.*u,-16.+7.*u,11.921+4.73*u))
        lens=36.91+4.3*u;bank=-3.141+6.47*u
    else:
        u=(f-511)/539.
        depart=smooth(0.,1.,u)
        eye=V((-389.-573.*u,182.+493.*u,38.+116.*u))
        target=V((-179.+133.*u,17.7,4.+7.51*u))
        lens=32.41+17.12*u;bank=8.07-13.14*u
    # Release piston and turn the three clamping fingers before translating.
    jackOff=smooth(35,116,f)
    kv(jack,'location',V(MAIN[0]['exit'])+V((-5.233-38.*jackOff,0.,0.)),f)
    for j,finger in enumerate(jaws):
        move=smooth(4+4*j,47+4*j,f)
        kv(finger,'location',rx(120.*j)@V((-.486*move,move*1.77,0)),f)
    kv(jack,'scale',V((1.,)*3)*(1.-.99999*smooth(130,140,f)),f)
    kv(planet,'location',V((50573.426,398215.938,-129021.961) if f<505 else (290000.,-302000.,-68951.)),f)
    kv(yard,'location',V((0.,0.,0.)) if f<505 else V((-2182.-(f-505)*7.45,0.,0.)),f)
    kv(refill.data,'energy',1.673*ease(501,515,f)+1.347*smooth(593,826,f),f)
    kv(tool.data,'energy',3841.*(1.-ease(108,141,f)),f)
    kv(yardKey.data,'energy',3243.*(1.-ease(114,144,f)),f)
    for k,ob in enumerate(skiffs):
        phi=smooth(303,493,f)
        pos=V((-152.+537.*phi,-142.-k*61.-26.*phi,46.-126.*phi+26.*k))
        if k:pos=V((-571.+277.*phi,-119.+263.*phi,217.-16.*phi))
        kv(ob,'location',pos,f)
        kv(ob,'rotation_euler',(0.,.23*phi,.13-.34*phi if k==0 else .451),f)
        kv(ob,'scale',V((1.,)*3)*(.481 if 300<f<505 else .00001),f)
    for i in range(6):
        fire=ease(522+i*12,576+i*12,f)
        stroke=max(fire,.781*ease(43+i*2,112+i*2,f)*(1.-ease(159,285,f)))
        kv(stators[i],'location',(.243-.911*stroke,0.,0.),f)
        kv(arcs[i].data,'energy',27162.*fire+.0,f)
        kv(beams[i],'scale',(.00001+fire*10.61,.00001+fire*10.,.00001+fire*10.),f)
        for j in range(16):
            base=rx(j*22.5)@rz(9.71-23.58*stroke+(.68 if j%2 else -.68))
            kv(vanes[i*16+j],'rotation_quaternion',base.to_quaternion(),f)
            vanes[i*16+j].rotation_mode='QUATERNION'
    for i,ob in enumerate(doors):
        response=max(ease(147+i*4,185+i*4,f)*(1.-ease(248+i*2,304+i*2,f)),ease(561+i*5,646+i*5,f))
        kv(ob,'rotation_euler',(0.,radians(35.4*response),0.),f)
    for ink,power in [(Drive.hot,1.32),(Drive.radiance,3.683)]:
        value=ink.make().node_tree.nodes.get('Principled BSDF').inputs['Emission Strength']
        v=max(ease(29,123,f)*(1.-ease(241,313,f)),ease(513,581,f))
        value.default_value=.046+v*power;value.keyframe_insert('default_value',frame=f)
    kv(cam,'location',eye,f);aim(cam,target,bank);kv(cam,'rotation_euler',cam.rotation_euler,f)
    kv(cam.data.dof,'focus_distance',(eye-target).length,f)
    kv(cam.data,'lens',lens,f)
    kv(cam.data.dof,'aperture_fstop',.419 if f<140 else .917 if f<300 else 4.71,f)
# Remove duplicated orphaned actions from the output only. Source remains intact.
for action in list(B.actions):
    if not action.users:B.actions.remove(action)
save(s,dest)
