"""A single request enters an existing, full-size but dormant core.
The ignition front runs from the core to six independent sectors. The
converging injection fibres of FirstLight are specific to commissioning.
"""
# SPDX-License-Identifier: MIT
from WakeClock import INCOMING,STRIKE,ACQUIRE,CONTACT,BUS,SUNRISE,gate_time
def wake12():
    def rise(t,a,b):return smooth((t-a)/(b-a))
    def peak(t,a,w):return exp(-((t-a)/w)**2)
    def keying(obj,path,curve,n=128):
        kcurve(obj,path,lambda t:curve(t*(sec-1./fps)),n)
    def family(o):
        yield o
        for child in o.children:yield from family(child)
    # The glass and the etched sphere never change size here. Direct power
    # to the physical lamps, then to the latent prisms in spatial order.
    kernel=set(family(who))|set(family(halo))
    destinations={}
    for i in range(6):
        for obj in (ways[i],gates[i],buses[i]):
            for p in family(obj):destinations[p]=i
    iris={}
    for obj in tuple(s.objects):
        if obj.type not in ('MESH','FONT','CURVE'):continue
        if obj in kernel:
            # Shell before nucleus. Fine rim lines remain visible under the blue key.
            ring=obj.name.startswith(('Analytical','Field scrim'))
            clock=STRIKE if ring else ACQUIRE
            black=.203 if ring else .006
        elif obj in destinations:
            clock=gate_time(destinations[obj]);black=.014
            if obj.data.users>1:obj.data=obj.data.copy()
        else:
            clock=CONTACT+.163 if obj!=base else ACQUIRE+.161
            black=.013
        for ix,mat in enumerate(list(obj.data.materials)):
            if not mat or not mat.use_nodes:continue
            if mat not in PAL:continue
            strength=emiss(mat)
            if strength is None or strength.default_value<.0001:continue
            key=(mat,clock,black)
            if key not in iris:
                m=mat.copy();m.name='Power-up / '+mat.name
                m.cycles.emission_sampling='NONE'
                mult=strength.default_value
                keying(emiss(m),'default_value',lambda t:mult*(black+(1.-black)*rise(t,clock,clock+.49)+1.64*peak(t,clock+.22,.152)),88)
                iris[key]=m
            obj.data.materials[ix]=iris[key]
    keying(environment.inputs[1],'default_value',lambda t:.027+.094*rise(t,ACQUIRE,CONTACT+.33)+1.379*rise(t,CONTACT+.61,SUNRISE))
    for obj in tuple(s.objects):
        if obj.type!='LIGHT':continue
        if obj==radiance:
            obj.data.animation_data_clear()
            keying(obj.data,'energy',lambda t:.002+56.*peak(t,ACQUIRE+.064,.225)+(18.6+3.74*sin(1.17*t))*rise(t,ACQUIRE,CONTACT))
        else:
            warm=obj.data.energy
            keying(obj.data,'energy',lambda t:warm*(.009+.128*rise(t,STRIKE,CONTACT+.26)+.863*rise(t,CONTACT+.44,SUNRISE-.29)))
    for item,p0,col,bright in [('north rim',(2.17,1.73,3.71),(.116,.441,1.),23.6),
                               ('cold reflection',(-1.69,-1.21,1.85),(.054,.58,.92),7.34)]:
        keylight=light(item,p0,(0.,0.,1.882),col,0.,1.074,'AREA',.166)
        keying(keylight.data,'energy',lambda t:bright*(1.-rise(t,CONTACT,SUNRISE)))
    # Cubic rail. The head has a tapered plasma wake, no sprite or screen-space flare.
    def locus(v):
        u=1.-v
        return V((-5.64,-.33,3.381))*u**3+V((-3.915,-.94,3.219))*(3*u*u*v)+V((-2.578,-.19,1.722))*(3*u*v*v)+V((0.,0.,1.932))*v**3
    def progress(t):return clamp((t-INCOMING)/(ACQUIRE-INCOMING))
    pulse=material('Optical packet / white core',(1.,.754,.32),.08,.153,23.)
    pulse.cycles.emission_sampling='NONE'
    flare=material('Optical packet / coating',(1.,.212,.028),.136,.156,8.12)
    flare.cycles.emission_sampling='NONE'
    def dot(t):
        return rise(t,INCOMING-.1,INCOMING+.068)*(1-rise(t,ACQUIRE,ACQUIRE+.146))
    path=[locus(v) for v in np.linspace(0.,1.,183)]
    fibre=polyline('Wake / single incoming message',path,.0154,pulse)
    curve=fibre.data;curve.bevel_resolution=4;curve.use_fill_caps=True
    curve.bevel_factor_mapping_start=curve.bevel_factor_mapping_end='SEGMENTS'
    keying(curve,'bevel_factor_start',lambda t:progress(t-.47),230)
    keying(curve,'bevel_factor_end',progress,230)
    keying(curve,'bevel_depth',lambda t:.00001+.0197*dot(t),160)
    packet=sphere('One addressed impulse',locus(0),.064,pulse,steps=24)
    keying(packet,'location',lambda t:locus(progress(t)),235)
    keying(packet,'scale',lambda t:(.0001+.071*dot(t),)*3,191)
    moving=light('Wake / scattered gold',locus(0),None,(1.,.376,.066),0.,.243,'POINT')
    keying(moving,'location',lambda t:locus(progress(t)),222)
    keying(moving.data,'energy',lambda t:dot(t)*(17.4+26.3*rise(t,INCOMING,STRIKE)),169)
    # Optical shutter at the exact point where the head touches the sphere.
    entry=(locus(progress(STRIKE))-V((0,0,1.931))).normalized()
    interface=axis('Receiver / interferometer',V((0,0,1.931))+entry*.811)
    interface.rotation_euler=entry.to_track_quat('X','Z').to_euler()
    for k in range(4):
        ring=Parts();ring.ring((0,0,0),X,.97,.018 if k else .039,.017,flare if k%2 else pulse,96)
        ghost=ring.put('Aperture / impulse decay',interface)
        onset=STRIKE+.049*k
        keying(ghost,'scale',lambda t:(.00001+rise(t,onset,onset+.394)*(1-rise(t,onset+.353,onset+.57))*.51,)*3,198)
    # Six actual bridges carry data away. The activation wave reaches
    # each frame before its gateway responds.
    for i in range(6):
        a=(i+.5)*tau/6
        travel=V((-sin(a),cos(a),0))
        normal=V((cos(a),sin(a),0))
        when=gate_time(i)
        col=(.223,.619,1.) if i%2 else (.629,.945,1.)
        fibreMat=material('Address %02d'%(i+1),col,.03,.171,6.4)
        fibreMat.cycles.emission_sampling='NONE'
        for sign in (-1,1):
            steps=[]
            for u in np.linspace(0.,1.,99):
                r=.31+12.65*u
                steps.append(travel*r+normal*sign*(.029+.836*rise(u,.036,.332))+
                        V((0,0,1.766-1.533*rise(u,.0,.254)+.565*rise(u,.843,1.))))
            tr=polyline('Clock tree / %02d'%i,steps,.021,fibreMat).data
            keying(tr,'bevel_factor_end',lambda t:clamp((t-when+.784)/.784),149)
            keying(tr,'bevel_factor_start',lambda t:clamp((t-when+.407)/.784),149)
        wave=light('Bus / traveling caustic',(.0,.0,.0),None,col,0.,.491,'POINT')
        keying(wave,'location',lambda t:travel*(.39+12.63*clamp((t-when+.784)/.784))+V((0,0,.98+1.51*rise(t,when,when+.163))),116)
        keying(wave.data,'energy',lambda t:rise(t,when-.79,when-.58)*(71.+286.2*peak(t,when+.11,.246))*(1.-rise(t,when+.093,when+.69)),132)
    for k in range(3):
        ink=lumen7('Expanding phase / '+str(k),(.199,.734,1.) if k else (1.,.617,.183),4.1)
        g=Parts();g.ring((0,0,0),Z,1.,.006,.004,ink,256)
        obj=g.put('Origin / wavefront')
        obj.location.z=.183+.069*k
        when=ACQUIRE+.208*k
        keying(obj,'scale',lambda t:(.0001+14.21*clamp((t-when)/2.33),)*3,142)
        keying(emiss(ink),'default_value',lambda t:4.1*(1.-rise(t,when+1.16,when+2.05)),148)
        kv(obj,'hide_render',False,1);kv(obj,'hide_render',True,1+fps*(when+2.18))
    # Once request traffic is established, restore the original white gallery.
    keying(aether,'scale',lambda t:(.001+.999*rise(t,ACQUIRE+.63,SUNRISE-.57),)*3,96)
    print('PRISM RELAY / one incident, six links',STRIKE,ACQUIRE,SUNRISE,flush=True)
wake12()
