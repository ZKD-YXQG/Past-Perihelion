"""Pressure-fed exhaust from the broken port coolant header. No thrust.
One advected flame front and a separate, cooler roll of entrained debris.
"""
def jet8(start):
    import json
    rr=random.Random(18187)
    p0=V(start)
    anchor=axis('Cooling manifold',p0,hull)
    folder=Path(os.environ.get('PP_VOLUME_ROOT',frames.parent.parent/'Volumes'))/'weather'
    settings=json.loads((folder/'weather.json').read_text('utf8'))
    for bank in ([False,True] if entry8 else [False]):
        name='Ice stratus' if bank else 'Port vent'
        v=bpy.data.volumes.new(name)
        v.filepath=str(folder/('bank.vdb' if bank else 'flume.0001.vdb'))
        if not bank:
            v.is_sequence=True;v.frame_duration=N;v.frame_start=1
            v.frame_offset=0 if entry8 else 720
            v.sequence_mode='CLIP'
            if selection.startswith('native='):
                lo,hi=map(int,selection.split('=')[1].split(':'))
                for i in range(lo,hi+1):
                    path=folder/('flume.%04d.vdb'%(i+v.frame_offset))
                    if not path.is_file():raise FileNotFoundError(path)
        v.render.clipping=.0013
        v.render.step_size=18.1 if bank else 2.42
        obj=ob(name,v,None if bank else anchor)
        obj.location=settings['cloud' if bank else 'jet']
        obj.visible_shadow=False;obj.visible_glossy=False;obj.visible_diffuse=False
        mat=transparent7(name)
        v.materials.append(mat)
        n,L=graph(mat)
        def mul(a,b):return n('Math',{0:a,1:b},operation='MULTIPLY').outputs[0]
        rho=n('VolumeInfo').outputs['Density']
        if bank:
            fv=n('VolumePrincipled',{'Color':(.574,.643,.712,1.),'Density Attribute':'',
               'Density':mul(rho,.001267),'Anisotropy':.12})
        else:
            a=n('Attribute',attribute_name='glow').outputs['Fac']
            fire=n('ValToRGB',{0:a})
            fire.color_ramp.elements[0].color=(.379,.041,.007,1.)
            fire.color_ramp.elements[1].color=(1.,.647,.102,1.)
            fire.color_ramp.elements.new(.673).color=(1.,.174,.026,1.)
            fv=n('VolumePrincipled',{'Color':(.046,.045,.041,1.),'Density Attribute':'',
               'Density':mul(rho,.116),'Anisotropy':.132,
               'Emission Color':fire.outputs[0],'Emission Strength':mul(a,.492)})
        L(fv.outputs[0],mat.node_tree.nodes['Material Output'].inputs['Volume'])
    flow=anchor
    # As the aircraft stops the plume folds and rises above the spine, not
    # a frozen exhaust tail hundreds of metres over the final wreck.
    for i in range(33):
        at=phase8+i*(sec-1./fps)/32.
        die=smooth((at-13.91)/5.91)
        kv(flow,'scale',(1.-.788*die,1.,1.023+.426*die),1+(N-1)*i/32.)
        kv(flow,'rotation_euler',(0., .131+die*.967,
                                  .238-.145*die),1+(N-1)*i/32.)
    # Sparks inherit the gas direction, with a much shorter luminous life.
    m0=material('Boiling ejecta',(1.,.364,.058),0.,.29,6.81)
    m0.cycles.emission_sampling='NONE'
    for j in range(98):
        t=rr.uniform(5.25,17.15);span=rr.uniform(.234,1.14)
        if t<phase8-span or t>=phase8+sec:continue
        q=Parts();speed=rr.uniform(87.,269.)*(1.-.76*smooth((t-13.92)/3.61))
        for k in range(19):
            p=V((rr.gauss(0,3.56),rr.gauss(0,1.68),rr.gauss(0,2.39)))
            q.rod(p,p+V((-1.,-.247,.173))*rr.uniform(.41,3.67),rr.uniform(.049,.178),m0,4)
        f=visible7(q.put('Jet sparks',hull))
        for u in (0.,.051,.16,.32,.51,.681,.81,1.):
            d=speed*u*span
            frame=1+(t+u*span-phase8)*fps
            pos(f,p0+V((-d,-.267*d,.149*d+1.14*sin(7*u))),frame)
            kv(f,'scale',(max(.0001,sin(pi*u)**.681),)*3,frame)
jet8((-111.,-45.66,4.22))
