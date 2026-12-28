"""Kepler installation tooling. A tool may pull away. It may not pass through
the payload to do it. Each lifting shoe is picked off the deck actually below
it at its own X,Y, so the slings do not finish at an arbitrary deck height."""
# SPDX-License-Identifier: MIT
def tool11(g,name,parent,a,b,r=0):
    o=g.put(name,parent,r);timed11(o,a,b);return o

def install_beds11():
    for y in (-35.,-10.,10.,35.):
        truss((-227.,y,103.),(259.,y,103.),3.78,58,steel).put('Crown / beam',dock)
    g=Parts()
    for j,x in enumerate((-227.,-105.,14.,143.,254.)):
        truss((x,-42.,103.),(x,43.,103.),4.36,12,D).put('Crown / bearer',dock)
        for y in (-35.,10.,35.):
            g.rod((x,y,103.),(x,max(12.,y),CROWN8+7*(j%3)),.98,steel)
            g.rod((x-4.,y,103.),(x,11.+max(10.,y),CROWN8+7*(j%3)),.544,H)
    g.put('Crown / clevises',dock)

def rack11():
    # Six separately timed axial pushers seat on the *aft* lips. The tie bars
    # are behind the motor throughout the move, then free the nozzles.
    w=shop.tint
    bars=Parts()
    for i,u in enumerate(drive10.MAIN):
        key=u['id']
        carriage=mounts10[key]
        x,y,z=u['at'];r=u['radius'];a=carriage['Move in'];b=carriage['Seated']
        p=Parts();jig=axis(key+' / axial mandrel',parent=dock);rings=Parts()
        def here(X,R,T):return (x+X,y+R*cos(T),z+R*sin(T))
        # Offset the two return pistons on each second spider, retain the
        # visible chevron stamping, split the hub for access to the throat.
        for k in range(6):
            t=tau*k/6.+i*.38
            for dx,off,h,m in [(-6.74,.39,.721,F[8]),(-6.321,.647,.379,ochre),(-5.94,.38,.363,reveal)]:
                p.rod(here(dx,3.04,t),here(dx+off,r*.982,t),h,m,thick=h*1.543)
            p.rod(here(-6.77,r*.53,t),here(-1.04,r*.985,t),.512,F[2],thick=.60)
            p.rod(here(-6.86,r*.985,t),here(-1.63,r*.985,t),.797,F[8],14)
            p.rod(here(-1.67,r*.985,t),here(-.877,r*.985,t),.494,w['Brass'],14)
            rings.box(here(-13.,r*.804,t),(2.1,1.3,1.3),F[0])
            rings.rod(here(-13.,r*.804,t),here(-6.21,r*.897,t),.573,F[2],12)
            rings.rod(here(-13.,r*.804,t),here(-18.71,3.4,t),.89,F[0],thick=.612)
        for dx,rad,thick,length,m in [(-16.,4.31,2.04,6.43,F[2]),(-13.,4.57,.98,.88,F[0]),
                (-12.38,4.39,.43,.16,bay),(-6.157,r*.99,.398,.433,steel),
                (-12.8,r*.841,.653,.591,ochre),(-1.196,r*1.025,.97,.633,F[8])]:
            p.ring(here(dx,0,0),X,rad,thick,length,m,48)
        for i2 in range(23):
            t2=tau*i2/23.
            p.rod(here(-18.81,4.17,t2),here(-13.4,4.17,t2),.165,steel,9)
            p.rod(here(-1.78,r*.997,t2),here(-.891,r*.997,t2),.126,w['Brass'],8)
        for j in range(5):
            p.ring(here(-19.19-.497*j,0,0),X,3.339,.663,.381,steel if j%3 else w['Saffron'],36)
        tool11(p,key+' / six-lobe tool',jig,3.6,9.6,.033)
        tool11(rings,key+' / return web',jig,3.6,9.6,.028)
        base=-334.
        bars.rod((base-9.,y,z),(base,y,z),4.71,H,28)
        bars.ring((base,y,z),X,5.03,1.61,1.71,ochre,32)
        bars.rod((base-6.,y,z),(base-6.,y,-62.),1.71,steel,thick=2.61)
        bars.rod((base-6.,y,-62.),(base-6.,math.copysign(10.,y),-62.),1.727,H,thick=1.176)
        piston=Parts()
        piston.rod((0.,0.,0.),(1.,0.,0.),2.68,steel,24)
        piston.rod((0.,2.81,0.),(1.,2.81,0.),.09,reveal,8)
        ram=tool11(piston,key+' / captive ram',dock,3.6,9.6)
        ram.location=(base,y,z)
        dx=carriage['Travel (m)'][0]
        frames=[(a+(b-a)*j/48,dx*(1.-slide11(j/48))) for j in range(49)]
        frames+=[(b+.223,0.),(b+.34,-.41),(b+.56,-1.23),(b+1.63,-18.),(b+2.,-20.)]
        fits11(jig,[(t,(d,0.,0.)) for t,d in frames])
        for t,d in frames:
            assert x-16.+d>base
            kv(ram,'scale',(x-16.+d-base,1.,1.),1+60*t)
    tool11(bars,'Stern / axial press',dock,3.6,9.6,.047)

def lift11():
    s.frame_set(N)
    from mathutils.bvhtree import BVHTree
    lookup={}
    for obj in tuple(s.objects):
        if obj.type!='MESH':continue
        c=route11(obj)
        if not c or c.get('Stage') not in ('Plant','Cell','Ecology','Storage'):continue
        # Prefer pressure-shell steel and load-bearing frames to an antenna.
        lookup.setdefault(c,[]).append(obj)
    def survey(nodes,sites):
        hits=[-90. for _ in sites]
        for r in sum((lookup.get(n,[]) for n in nodes),[]):
            box=[r.matrix_world@V(b) for b in r.bound_box]
            xx=[v.x for v in box];yy=[v.y for v in box]
            valid=[i for i,(x,y) in enumerate(sites) if min(xx)<=x<=max(xx) and min(yy)<=y<=max(yy)]
            if not valid:continue
            data=r.data
            v=np.empty(len(data.vertices)*3,np.float32)
            data.vertices.foreach_get('co',v)
            m=np.array(r.matrix_world)
            verts=v.reshape(-1,3)@m[:3,:3].T+m[:3,3]
            data.calc_loop_triangles()
            fs=np.empty(len(data.loop_triangles)*3,np.int32)
            data.loop_triangles.foreach_get('vertices',fs)
            if not len(fs):continue
            tree=BVHTree.FromPolygons(verts,fs.reshape(-1,3),all_triangles=True)
            for i in valid:
                h=tree.ray_cast(V((*sites[i],80.)),V((0,0,-1)))[0]
                if h:hits[i]=max(h.z,hits[i])
        return hits

    def hooks(nodes,x,y,sx,sy,a,b,rail):
        node=nodes[0]
        sites=[(x+j*sx,y+k*sy) for j in (-1,1) for k in (-1,1)]
        h=survey(nodes,sites)
        assert min(h)>-30.,(node.name,sites,h)
        collar=max(h)+5.41
        if not y:collar=max(collar,29.51)
        if len(nodes)>1:collar=max(collar,24.122)
        frame=Parts();slings=Parts();top=Parts()
        for i,(cx,cy) in enumerate(sites):
            H=h[i]
            # Small pads take load on an undercut lug welded to the roof.
            frame.rod((cx,cy,H+.284),(cx,cy,collar),.228,steel,10)
            frame.rod((cx,cy,H+.006),(cx,cy,H+.561),.53,ochre,14)
            frame.ring((cx,cy,H+.626),Z,.343,.127,.167,bay,12)
            frame.box((cx,cy,collar),(2.56,1.741,1.66),F[0])
            frame.box((cx,cy,collar+.471),(2.73,1.82,.32),ochre)
            frame.box((cx,cy,collar+.19),(2.77,1.921,.099),reveal)
            for k in (-1,1):
                slings.rod((cx+.51*k,cy,0.),(cx+.51*k,cy,1.),.068,F[8],7)
                top.rod((cx+.51*k,cy-1.,99.),(cx+.51*k,cy+1.,99.),.68,ochre)
            top.rod((cx,rail if y else math.copysign(10.,cy),102.),(cx,cy,99.),.829,F[8],thick=1.92)
            top.box((cx,cy,99.),(3.,2.42,1.57),F[0])
            for other in ((i^1),(i^2)):
                if i<other:frame.rod((cx,cy,collar),(*sites[other],collar),.664,steel,thick=.693)
            frame.rod((cx,cy,collar),(x,cy,collar+1.63),.29,F[0],thick=.336)
        cradle=tool11(frame,node.name+' / grip',dock,a,b,.046)
        chains=tool11(slings,node.name+' / slings',dock,a,b)
        trol=tool11(top,node.name+' / winders',dock,a,b,.063)
        curves=node.animation_data.action.layers[0].strips[0].channelbags[0].fcurves
        path=next(fc for fc in curves if fc.array_index==2)
        for pt in path.keyframe_points:
            f=pt.co.x
            v=V(tuple(fc.evaluate(f) for fc in sorted(curves,key=lambda x:x.array_index)))
            pos(cradle,v,f);pos(chains,v+V((0,0,collar+.821)),f)
            pos(trol,(v.x,v.y,0.),f)
            kv(chains,'scale',(1.,1.,98.821-collar-v.z),f)
    for i,j,k,_ in BLOCKS:
        x=(STATIONS[i]+STATIONS[j])*.5
        hooks([mounts10[k]],x,0.,.217*(STATIONS[j]-STATIONS[i]),7.173,9.6,15.6,10.)
    for side,label in [(-1,'P'),(1,'S')]:
        for keys,x,y,dx,dy in [(('RX','HX','aux'),-146.4,32.,10.6,3.17),(('T1',),-83.,28.,10.,3.72),
                (('T2',),-36.7,28.,10.,3.72),(('GROW',),99.71,27.5,11.,1.44)]:
            hooks([mounts10[k+'-'+label] for k in keys],x,side*y,dx,dy,15.6,18.6,35.*side)
    s.frame_set(1)
install_beds11()
rack11()
lift11()
