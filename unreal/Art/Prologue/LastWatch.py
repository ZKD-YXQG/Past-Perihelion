"""The final three crew are already in the *same* 07 gallery as the tracking shot.
The fairing stays fixed. Electrochromic laminate clears for the eye check and
returns to its black, reflective state as each unit enters long-duration storage.
"""
load('Deck')
load('Crew')
s.render.use_motion_blur=False
s.view_settings.exposure=-.46
for m in [lamp,cold,mint,keylit,warm]:
    m.cycles.emission_sampling='NONE'

def below(o,pattern):return next(c for c in o.children if c.name.startswith(pattern))
def install(rack7,who,insleep):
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
    for time,d in [(0,.204),(insleep-.5,.17),(insleep,.217),(insleep+.5,.53),(insleep+.94,1),(11.,1)]:
        kv(blend.inputs[0],'default_value',d,1+time*fps)
    # A reclining patient strapped to a shaped internal support.
    person,head=crew7(who,cradle,True,True)
    person.location=(-.114,0,-1.118)
    person.rotation_euler.z=-pi/2
    kcurve(head,'rotation_euler',lambda t:(.061+.145*smooth((t*sec-insleep+.63)/.86),
          [.101,-.087,.043][who],[-.098,.13,-.16][who]),55)
    kcurve(person,'location',lambda t:(-.114-.0028*sin((t*sec+who)*1.67)*(1.-smooth((t*sec-insleep+.4)/.74)),0,-1.118),50)
    sphere('Neck support',(.057,0,.524),(.087,.301,.318),wick,cradle,40)
    a=Parts()
    level=material('Status   /   '+names[who],(.06,.12,.17),.22,.23,1.5)
    for side in [-1,1]:
        y=side*.239
        sphere('Sealed pad',(-.143,y,.494),(.131,.071,.168),wick,cradle,32)
        a.box((-.167,side*.275,.493),(.213,.1,.368),graphite)
        a.box((-.277,side*.278,.521),(.048,.088,.284),chassis)
        for k in range(5):
            a.box((-.305,side*.276,.42+.021*k),(.009,.056,.008),black)
        a.box((-.309,side*.279,.599),(.013,.011,.049),level)
        a.box((-.093,y,.538),(.149,.09,.227),chassis)
        a.cable([(-.09,y,.534),(-.011,y*1.24,.536),(.021,y*1.29,.31),(-.077,y*1.275,.13)],.014,black,9)
        for j in range(8):
            a.box((-.351,.506*side,.35+.048*j),(.029,.051,.022),graphite)
            a.box((-.369,.506*side,.35+.048*j),(.012,.032,.013),level if j<6 else dim)
        for k in range(3):
            a.cable([(-.041,y,.641+k*.026),(-.04,y*1.38,.7+k*.022),(-.04,y*1.57,.516),(.064,y*1.51,.26)],.007,black if k else copper,9)
        # The back of the visor is unlit. Soft internal, shielded key and fill.
        light('Mask key',(-.396,.227*side,.684),(-.115,0,.532),
              (.819,.915,1.) if side>0 else (1.,.712,.518),1.95 if side>0 else 1.16,.134,'AREA',.058,cradle)
    a.box((-.592,0,.135),(.052,.444,.059),graphite)
    a.box((-.621,.169,.136),(.011,.044,.021),level)
    a.put('Cassette electronics',cradle,.0016,1)
    label((-.624,-.047,.135),badges[who],.026,dim,cradle)
    tint=level.node_tree.nodes['Principled BSDF'].inputs['Emission Color']
    for tm,rgb in [(0,(1,.36,.049)),(insleep+.828,(1,.36,.049)),(insleep+.97,(.151,.856,.76))]:
        kv(tint,'default_value',(*rgb,1),1+tm*fps)

# Right-hand inner line, numbered 065, 069, 073. The other three berths in each
# group of four are on the back bank and across the aisle.
for who,idx in enumerate((9,13,17)):install(all_racks[idx],who,1.78+3.81*who)
def rail7(t):
    x=16.626+6.26*t
    return (x,-.408-.837*t,1.857-.072*t),(x+1.136,-2.799,1.782+.064*t),21.6+12.8*t,1.34-2.25*t
camera(rail7,aperture=5.6)
