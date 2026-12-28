"""Crew accommodation shared across the aisle cut and the last check."""
load('Crew')
if shot=='stasis':s.view_settings.exposure=-.523
for m in [lamp,cold,mint,keylit,warm]:
    m.cycles.emission_sampling='NONE'

def below(o,pattern):return next(c for c in o.children if c.name.startswith(pattern))
def install(rack7,who,insleep):
    wide=shot=='vault'
    if wide:insleep+=14
    cradle=below(rack7,'Isolation tub')
    dome=below(cradle,'Sun screen')
    # Reuse the original convex dielectric shell including its brushed surface.
    # No second rim or independent box is added around a person's face.
    surface=visor.copy();surface.name='Electrochrome / '+names[who]
    dome.material_slots[0].link='OBJECT';dome.material_slots[0].material=surface
    N7,wire7=graph(surface)
    clear=N7('BsdfTransparent',{0:(.927,.965,.995,1)})
    blend=N7('MixShader',{0:.141,1:clear.outputs[0],2:surface.node_tree.nodes['Principled BSDF'].outputs[0]})
    wire7(blend.outputs[0],surface.node_tree.nodes['Material Output'].inputs[0])
    for time,d in [(0,1.),(11.54,.998),(13.8,.103)] if wide else [(0,.103),(insleep-.5,.092),(insleep,.13),(insleep+.51,.483),(insleep+1.31,1),(11.,1)]:
        kv(blend.inputs[0],'default_value',d,1+time*fps)
    # A reclining patient strapped to a shaped internal support.
    person,head=crew7(who,cradle,True,True)
    person.location=(-.114,0,-1.118)
    person.rotation_euler.z=-pi/2
    kcurve(head,'rotation_euler',lambda t:(.061+.145*smooth((t*sec-insleep+.63)/.86),
          [.101,-.087,.043][who],[-.098,.13,-.16][who]),55)
    kcurve(person,'location',lambda t:(-.114-.0028*sin((t*sec+who)*1.67)*(1.-smooth((t*sec-insleep+.4)/.74)),0,-1.118),50)
    # Soft return liner, stitched baffles and a filtered intake hood.
    # The C-shaped head pad stops at the sternum and sits behind the ears.
    sphere('Neck support',(.071,0,.544),(.096,.307,.336),wick,cradle,48)
    pad=Parts()
    for k in range(11):
        z=.66+.025*k
        w=.629-.006*k-.0018*k*k
        pill8(pad,(.162-.011*k,0,z),(.133,w,.022),.011,canvas if k%3 else bone,0,5)
    for i in range(3):
        pts=[(-.009+i*.026,.286*cos(a),.528+.287*sin(a)) for a in np.linspace(-.36,pi+.36,39)]
        polyline('Isolation cushion',pts,.033 if i!=1 else .029,duck if i!=1 else opal,cradle)
    for k in [-1.,1.]:
        sphere('Foam insert',(-.028,.124*k,.528),(.124,.039,.138),canvas,cradle,36)
        pts=[(-.106,.13*k,.713),(-.17,.147*k,.691),(-.136,.185*k,.61),(-.121,.186*k,.483),(-.171,.149*k,.385)]
        polyline('Return hood / seam',radiused8(pts),.0063,spruce,cradle)
        # Retention webbing runs from the shoulder to two separate quick releases.
        for i in range(2):
            ports=[(-.196,.232*k,.323),(-.269,.212*k,.307),(-.309,.177*k,.25),(-.332,.148*k,.134),(-.346,.134*k,.088)]
            strap=radiused8(ports,2)
            for aa,bb in zip(strap,strap[1:]):
                pad.rod(aa,bb,.043 if i==0 else .012,duck if i==0 else bronze,thick=.014 if i==0 else .018)
        for i in range(3):
            pad.box((-.296,.186*k,.258+i*.014),(.019,.041,.006),bronze,(0,-.356,0))
        pill8(pad,(-.345,.139*k,.165),(.023,.055,.052),.009,spruce,0)
    pad.put('Medical • retention and padding',cradle,.0011,1)
    a=Parts()
    level=material('Status   /   '+names[who],(.06,.12,.17),.22,.23,1.5)
    for side in [-1,1]:
        y=side*.239
        sphere('Sealed pad',(-.143,y,.494),(.131,.071,.168),wick,cradle,32)
        pill8(a,(-.167,side*.275,.493),(.213,.116,.389),.056,duck,0)
        pill8(a,(-.277,side*.278,.521),(.048,.088,.284),.039,opal,0)
        pill8(a,(-.305,side*.278,.453),(.007,.079,.13),.033,seal,0)
        pill8(a,(-.306,side*.278,.589),(.012,.036,.099),.018,cove,0)
        for k in range(9):a.box((-.316,side*.278,.55+k*.0097),(.009,.019,.004),level if k<5+who else dim)
        for k in (-1,1):
            a.rod((-.304,side*.278,.521+k*.115),(-.309,side*.278,.521+k*.115),.006,bronze,10)
        for k in range(5):
            a.box((-.31,side*.276,.42+.019*k),(.009,.056,.008),steel)

        a.box((-.093,y,.538),(.149,.09,.227),chassis)
        a.cable([(-.09,y,.534),(-.011,y*1.24,.536),(.021,y*1.29,.31),(-.077,y*1.275,.13)],.014,black,9)
        for j in range(8):
            a.box((-.351,.506*side,.35+.048*j),(.029,.051,.022),graphite)
            a.box((-.369,.506*side,.35+.048*j),(.012,.032,.013),level if j<6 else dim)
        for k in range(3):
            a.cable([(-.041,y,.641+k*.026),(-.04,y*1.38,.7+k*.022),(-.04,y*1.57,.516),(.064,y*1.51,.26)],.007,black if k else copper,9)
        # The back of the visor is unlit. Soft internal, shielded key and fill.
        light('Mask key',(-.396,.227*side,.684),(-.115,0,.532),
              (.903,.947,1.) if side>0 else (1.,.759,.516),2.181 if side>0 else 1.446,.161,'AREA',.058,cradle)
    pill8(a,(-.598,0,.131),(.041,.433,.053),.023,cove,0)
    a.box((-.621,.169,.136),(.011,.044,.021),level)
    a.put('Cassette electronics',cradle,.0016,1)
    label((-.624,-.025,.134),badges[who],.026,print8,cradle)
    label((-.626,.114,.134),'%03d'%rack7['berth_id'],.024,level,cradle)
    tint=level.node_tree.nodes['Principled BSDF'].inputs['Emission Color']
    for tm,rgb in [(0,(1,.36,.049)),(insleep+.828,(1,.36,.049)),(insleep+.97,(.151,.856,.76))]:
        kv(tint,'default_value',(*rgb,1),1+tm*fps)

# Right-hand inner line, numbered 065, 069, 073. The other three berths in each
# group of four are on the back bank and across the aisle.
for who,num in enumerate((65,69,73)):
    install(next(q for q in all_racks if q['berth_id']==num),who,1.78+3.81*who)
