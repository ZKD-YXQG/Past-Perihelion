"""The duty roster and the cryogenic test. Each berth has its own ID image."""
load('Deck');load('Crew')
s.view_settings.exposure=-.41
s.cycles.samples=samples;s.cycles.max_bounces=4;s.cycles.use_adaptive_sampling=True
s.render.use_motion_blur=False
s.render.resolution_y=width
s.render.image_settings.quality=99
off=axis('Roster')
for role in range(3):
    person,head=crew7(role,off,os.getenv('PP_ASLEEP')=='1',True)
    person.location=(role*3,0,0)
    person.rotation_euler.z=[-.339,.312,.161][role]
    head.rotation_euler=(.018,[.028,-.064,.008][role],[.158,-.16,.08][role])
    light('Glass',(-.586,-.58,2.088),(0.,0.,1.64),(.991,.847,.722),13.42,.351,'AREA',.64,person)
    light('Remote',(.49,.14,1.96),(0.,0.,1.6),(.371,.726,1.),32.,.044,'AREA',.88,person)
    light('Signal',(.51,-.46,1.56),(0.,0.,1.54),(.46,.772,1.),1.48,.27,'AREA',.098,person)
    light('Shoulder',(-.42,.171,1.416),(0.,0.,1.4),(.994,.377,.117),7.23,.32,'AREA',.241,person)
    panel=Parts()
    panel.box((0,.94,1.67),(1.85,.073,1.97),black)
    panel.put('Deep',person)
    eye=V((role*3+.011,-.89,1.59));focus=V((role*3,-.058,1.541))
    cam.data.lens=51;cam.data.dof.use_dof=True;cam.data.dof.focus_distance=(eye-focus).length-.034
    cam.data.dof.aperture_fstop=5.6
    for t in (1,60):
        f=t+role*60
        pos(cam,eye,f);kv(cam,'rotation_quaternion',orient(eye,focus),f)
