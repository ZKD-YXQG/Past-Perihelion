"""Distant ice shelf and cloud banks below and across the entry track.
World-space relief and three layers of wind-sheared cloud give the descent parallax.
"""
def ceiling(z,scale,upper,weight):
    m=material('Eos • ice cap' if not upper else 'Stratus • '+str(z),(.46,.611,.696),.0,.76)
    bs=m.node_tree.nodes.get('Principled BSDF')
    n,L=graph(m)
    xyz=n('NewGeometry').outputs['Position']
    t=n('VectorMath',{0:xyz,1:(scale*.53,scale,scale*3.11)},operation='MULTIPLY').outputs[0]
    cloud=n('TexNoise',{'Vector':t,'Scale':1.,'Detail':6.7,'Roughness':.594,'Distortion':.48}).outputs[0]
    iso=n('MapRange',{'Value':cloud,'From Min':.372,'From Max':.658,'To Min':0.,'To Max':1.},interpolation_type='SMOOTHSTEP').outputs[0]
    a=(.26,.385,.476,1.) if upper else (.081,.131,.209,1.)
    b=(.789,.867,.913,1.) if upper else (.539,.682,.736,1.)
    tint=n('MixRGB',{0:iso,1:a,2:b})
    L(tint.outputs[0],bs.inputs['Base Color'])
    bump=n('Bump',{'Height':cloud,'Strength':.74,'Distance':.07/scale})
    L(bump.outputs[0],bs.inputs['Normal'])
    if upper:
        distance=n('LightPath').outputs['Ray Length']
        near=n('MapRange',{'Value':distance,'From Min':591. if shot in ('coast','bowshock') else 5.,'From Max':1360. if shot in ('coast','bowshock') else 300.},interpolation_type='SMOOTHSTEP').outputs[0]
        density=n('Math',{0:iso,1:weight},operation='MULTIPLY').outputs[0]
        v=n('Math',{0:near,1:density},operation='MULTIPLY').outputs[0]
        blend=n('MixShader',{0:v,1:n('BsdfTransparent').outputs[0],2:bs.outputs[0]})
        L(blend.outputs[0],m.node_tree.nodes.get('Material Output').inputs[0])
    count=183 if shot in ('coast','bowshock') else 52;extent=690500. if shot in ('coast','bowshock') else 70614.
    grid=[];faces=[]
    for a in range(count+1):
        for b in range(count+1):
            x,y=(a/count-.5)*2*extent,(b/count-.5)*2*extent
            if shot in ('coast','bowshock'):
                # Refine the mesh near the observer, then run well past
                # the tangent of the visible limb.
                x*=.084+.916*abs(x/extent)**1.23
                y*=.084+.916*abs(y/extent)**1.23
            grid.append((x,y,z-(x*x+y*y)/11800000))
            i=a*(count+1)+b
            if a and b:faces.append((i-count-2,i-1,i,i-count-1))
    sheet=mesh(m.name,grid,faces,[m])
    if shot in ('coast','bowshock'):
        # Under an oblique camera, even the far border of the sheet can
        # enter the field of view. Fade to the same Rayleigh sky, never black.
        output=m.node_tree.nodes.get('Material Output').inputs[0]
        distant=n('MapRange',{'Value':n('LightPath').outputs['Ray Length'],
                              'From Min':168000.,'From Max':570000.},interpolation_type='SMOOTHSTEP').outputs[0]
        L(n('MixShader',{0:distant,1:output.links[0].from_socket,
                         2:n('BsdfTransparent').outputs[0]}).outputs[0],output)
    sheet.visible_shadow=False;sheet.visible_diffuse=False;sheet.visible_glossy=False
ceiling(-84,.00052,False,1.)
ceiling(1040,.00092,True,.67)
ceiling(1527,.00063,True,.64)
ceiling(2970,.00048,True,.43)
if shot in ('coast','bowshock'):
    ceiling(5710,.000234,True,.31)
