"""Flight before the storm."""
load('Transfer')
s.cycles.max_bounces=4
s.view_settings.exposure=.25
optics(.82,.385,.074)
sky(1.46,212,-3.)
vessel=axis('Asteria • coast')
_,F=ark(vessel)
refit(vessel,F)
if shot=='limb':
    # The ship drifts over a long, blue crescent. The tiniest light on the
    # array leads the eye into the axial thrust chambers on the next cut.
    belt(planet((8710,17480,-4130),6214,.14,.69))
    destination((1720,11200,1680),885)
    sun((.76,.35,.24),(1.,.804,.615),4.75,.68)
    sun((-.41,-.71,.24),(.32,.55,1),.092,11)
    kcurve(vessel,'location',lambda t:(-456+822*t,-96*t,-78+145*t))
    vessel.rotation_euler=(.14,-.045,.49)
    # The precursor is still a point source here.
    lamp=material('Blue companion',(.47,.68,1.),0,.08,58)
    sphere('Progenitor',(-210,29111,2150),19.71,lamp,steps=32)
    sun((-.44,-.75,.17),(.33,.537,1.),.159,2.1)
    camera(lambda t:((-2440+1640*t,-6920+4450*t,-62+76*t),(45-229*t,267,-161+274*t),41+3*t,-12+6*t))
elif shot=='wake':
    belt(planet((18830,12510,-12570),10280,.31,.44))
    destination((11500,3200,2150),1740)
    sun((.77,-.73,.37),(1.,.79,.60),5.88,.77)
    sun((-.7,.34,.27),(.415,.654,1),.51,21.)
    sun((-.63,-.78,-.33),(.49,.69,1),.09,17.)
    camera(lambda t:((-965+695*t,-488+349*t,-69+104*t),(-57-116*t,4-10*t,2.47+10*t),46-17*t,8-17*t))
elif shot=='keel':
    sun((.72,-.234,.431),(1.,.855,.738),2.59,1.02)
    sun((-.49,-.49,-.68),(.256,.52,1),.86,14.8)
    sun((-.76,-.69,.52),(.32,.51,.87),.412,17)
    belt(planet((17971,11328,2280),6400,.03,.54))
    load('Vent')
    crossing_stones()
    camera(lambda t:((-90+209*t,-53+10*t,17.55+20*t),(-37+218*t,-30.9,7.5+27.3*t),31+7*t,8-11*t))
elif shot=='shield':
    sun((.684,-.317,.427),(1.,.855,.738),3.32,.86)
    sun((-.49,-.49,-.68),(.256,.52,1),.79,14.8)
    sun((-.76,-.69,.52),(.32,.51,.87),.39,17)
    belt(planet((17174,13734,4172),6434,.03,.49))
    load('Vent');load('Inertia');load('Deflection');ward7()
    inertial7()
    s.render.motion_blur_shutter=.324
    camera(lambda t:((-69+132*t,-118.-21*t,35.4+11.6*t),(30.+137*t,-54.,12.+6.7*t),28.7+4.3*t,5.8-7.45*t))
