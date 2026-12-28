"""Asteria surface treatments. The rolled and sprayed layers ride with the hull.
Night-side contrast comes from the shape and lighting, including after ablation.
"""
# SPDX-License-Identifier: MIT

def enamel8():
    f=[alloy('Graphite nickel',(.116,.147,.171),.768,.354,16.61,.009,.71,.087),
       alloy('Ceramic panels',(.482,.497,.478),.109,.339,18.34,.007,.517,.267),
       alloy('Slated carbon',(.027,.066,.086),.417,.371,13.284,.01,.652,.236),
       alloy('Weathered primer',(.482,.158,.048),.472,.33,15.366,.008,.558,.157),
       material('Port',(.91,.052,.009),0,.21,3.9),
       material('Sensor glass',(.007,.031,.051),.61,.136,.021,.94),
       alloy('Manganese',(.019,.025,.032),.69,.399,11.201,.01,.734,.068),
       material('Portholes',(.339,.724,.934),0,.214,1.81),
       alloy('Machined',(.193,.243,.272),.771,.304,9.751,.011,.748,.154),
       alloy('Red oxide',(.16,.038,.018),.45,.52,8,.02),
       material('Marker',(1.,.532,.247),0,.152,4.81),
       alloy('Heat fins',(.036,.071,.098),.704,.291,7.621,.005,.892,.48)]
    if globals().get('KEPLER_GEOMETRY_ONLY',False):return f
    for slot in (0,1,2,3,5,6,8,11):
        m=f[slot]
        bs=next(x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED')
        n,wire=graph(m)
        v=n('TexCoord').outputs['Object']
        milled=slot in (0,3,6,8,11)
        coord=n('VectorMath',{0:v,1:(.134,1.13,1.57) if milled else (.246,.59,.471)},operation='MULTIPLY').outputs[0]
        field=n('TexNoise',{'Vector':coord,'Scale':1.263 if milled else .918,'Detail':3.13,'Roughness':.611}).outputs[0]
        def source(k):return k.links[0].from_socket if k.is_linked else k.default_value
        rough=bs.inputs['Roughness']
        old=source(rough)
        d=.222 if milled else .078 if slot==5 else .154
        mask=n('Math',{0:field,1:d,2:-.5*d},operation='MULTIPLY_ADD').outputs[0]
        wire(n('Math',{0:old,1:mask},operation='ADD').outputs[0],rough)
        if milled:
            bs.inputs['Anisotropic'].default_value=.32 if slot==8 else .197
        col=bs.inputs['Base Color']
        base=source(col)
        # Dilute surface contamination in the gloss layer. It is subtle in
        # wide shots and becomes legible at the lower crossing of the boom.
        factor=n('Math',{0:field,1:.264 if milled else .188,2:.859 if milled else .892},operation='MULTIPLY_ADD').outputs[0]
        wire(n('VectorMath',{0:base if col.is_linked else tuple(base[:3]),'Scale':factor},operation='SCALE').outputs[0],col)
        if slot in (0,1,2,3,8):
            # The roll map runs lengthwise with the actual panels. Pack the
            # three physical channels once. The low-frequency coat beneath
            # it keeps its own scale and finish in indirect light.
            period=(25.6,27.4,21.8,22.5,0.,0.,0.,0.,18.9)[slot]
            moved=n('VectorMath',{0:v,1:(1.26*slot,0.,.71*slot)},operation='ADD')
            xyz=n('VectorMath',{0:moved.outputs[0],'Scale':1./period},operation='SCALE')
            raw=n('TexImage',{0:xyz.outputs[0]},image=loadtex(cache/'KeplerMill.png',True),projection='BOX',projection_blend=.132)
            coat=n('SeparateColor',{0:raw.outputs[0]})
            lift=n('Math',{0:coat.outputs[0],1:1.12,2:.173},operation='MULTIPLY_ADD').outputs[0]
            wire(n('VectorMath',{0:source(col),'Scale':lift},operation='SCALE').outputs[0],col)
            polish=n('Math',{0:coat.outputs[1],1:.236,2:-.104},operation='MULTIPLY_ADD').outputs[0]
            wire(n('Math',{0:source(rough),1:polish},operation='ADD').outputs[0],rough)
            normal=bs.inputs['Normal']
            spec={'Height':coat.outputs[2],'Distance':.076,'Strength':.624}
            if normal.is_linked:spec['Normal']=source(normal)
            wire(n('Bump',spec).outputs[0],normal)
        if slot in (1,5):
            bs.inputs['Coat Roughness'].default_value=.176 if slot==1 else .094
        if slot==11:
            bs.inputs['Thin Film Thickness'].default_value=362.
            bs.inputs['Thin Film IOR'].default_value=1.446
    return f


def pumps8(parent,F):
    # Port and starboard share a machined master. The return loop is internal
    # to the pressurised nacelle, seen through an inspection well.
    master=[]
    for side in (-1,1):
        normal=V((.296,side,0.)).normalized()
        pivot=V((-179.44,side*59.9,8.61))+2.53*normal
        pump=axis('K12 • %s'%('port' if side<0 else 'starboard'),pivot,parent)
        pump.scale=(5.82,)*3
        pump.rotation_euler=normal.to_track_quat('Z','Y').to_euler()
        if not master:
            load('Impeller')
            master=shroud8(F,pump,False)
        else:
            for obj in master:clone(obj,(0,0,0),pump)
        # Continuous variable pitch tongue and two return lines pass behind
        # the hub. The plug is seated on the large bonded pressure ring.
        c=Parts()
        for i in (-1.,1.):
            c.cable([(-.739,i*.716,-.193),(-.916,i*.693,-.221),
                     (-1.03,i*.528,-.286),(-1.3,i*.463,-.437)],.048,F[3 if i<0 else 8],9)
            c.ring((-.739,i*.716,-.193),X,.088,.063,.123,F[8],18)
        c.put('K12 • pressure lines',pump)
