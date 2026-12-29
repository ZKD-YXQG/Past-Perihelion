"""Kepler / local OpenVDB passes. The film is still lit in one 3-D scene.
VDB metres are neither stretched to the picture nor positioned by the lens.
"""
import json
def stream_volume8(kind,base8):
    folder=Path(os.environ.get('PP_VOLUME_ROOT',frames.parent.parent/'Volumes'))/kind
    source=folder/'flow.0001.vdb'
    meta=json.loads((folder/'volume.json').read_text('utf8'))
    assert meta['count']==sec*60 and fps==60
    # A missing volume in a production block must not turn into a clear frame.
    if selection.startswith('native='):
        first8,last8=map(int,selection.split('=')[1].split(':'))
        need=range(first8,last8+1)
    elif selection[:1].isdigit():need=list(map(int,selection.split(',')))
    else:need=range(1,N+1)
    for i in need:
        q=folder/('flow.%04d.vdb'%i)
        if not q.is_file():raise FileNotFoundError('Bake geometry first: '+str(q))
    v=bpy.data.volumes.new('Kepler • '+kind)
    v.filepath=str(source)
    v.is_sequence=True
    v.frame_duration=N;v.frame_start=1;v.frame_offset=0;v.sequence_mode='CLIP'
    v.render.clipping=.0012
    v.render.step_size=1.137 if kind=='snow' else 1.015
    obj=ob('Pressure volume • '+kind,v,base8)
    obj.location=meta['origin']
    obj.visible_glossy=False
    obj.visible_diffuse=False
    obj.visible_transmission=False
    m=transparent7('Reconstruction / '+kind)
    v.materials.append(m)
    m.cycles.volume_step_rate=.679 if kind=='snow' else .601
    m.cycles.volume_interpolation='LINEAR'
    n,L=graph(m)
    def mul(a,b):return n('Math',{0:a,1:b},operation='MULTIPLY').outputs[0]
    def curve(a,low,high):
        return n('MapRange',{'Value':a,'From Min':low,'From Max':high},interpolation_type='SMOOTHSTEP').outputs[0]
    def ramp(x,stops):
        node=n('ValToRGB',{0:x});r=node.color_ramp
        r.elements.remove(r.elements[1])
        for i,(value,col) in enumerate(stops):
            step=r.elements.new(value) if i else r.elements[0]
            step.position=value;step.color=(*col,1)
        return node.outputs[0]
    info=n('VolumeInfo')
    rho=info.outputs['Density']
    if kind=='air':
        onset=n('Value').outputs[0]
        map7(onset,lambda t:smooth(t/.661))
        rho=mul(rho,onset)
        # Grazing filaments are copper/red. Only the stagnation front
        # saturates towards cream. An absorbing component keeps a dark wake.
        heat=curve(rho,.019,1.168)
        flux=n('Math',{0:rho,1:1.809},operation='POWER').outputs[0]
        glow=ramp(heat,[(0.,(.176,.018,.006)),(.07,(.764,.087,.009)),(.269,(1.,.281,.041)),
                        (.486,(1.,.424,.071)),(.706,(1.,.643,.236)),(.931,(.968,.91,.827)),(1.,(.768,.916,1.))])
        fire=n('VolumePrincipled',{'Color':(.91,.518,.181,1.),'Density':mul(rho,.0051),
               'Density Attribute':'','Emission Strength':mul(flux,.122),'Emission Color':glow,'Anisotropy':.21})
        obj.visible_shadow=False
    else:
        # 'temperature' carries the local proportion of dark soil. Snow and
        # till travel in the same pressure wave, with different drag/settling.
        grit=curve(info.outputs['Temperature'],.07,.69)
        # A linear two-stop ramp avoids the Cycles 5.1 MixNode volume
        # optimiser fault on empty frames preceding the first contact.
        color=ramp(grit,[(0.,(.937,.978,.991)),(1.,(.224,.177,.129))])
        # Keep a translucency gradient at the plume edge. The uncompressed
        # density is strongly saturated along the centre of the trench.
        power=n('Math',{0:rho,1:1.36},operation='POWER').outputs[0]
        fire=n('VolumePrincipled',{'Color':color,'Density':mul(power,.057),'Density Attribute':'',
                'Anisotropy':.129,'Emission Strength':mul(power,.0038),'Emission Color':color})
    L(fire.outputs[0],m.node_tree.nodes.get('Material Output').inputs['Volume'])
    print('VDB /',kind,meta['dimensions'],meta['voxel'],meta['key'][:12],flush=True)
    return obj
stream_volume8('air' if shot=='bowshock' else 'snow',hull if shot=='bowshock' else None)
