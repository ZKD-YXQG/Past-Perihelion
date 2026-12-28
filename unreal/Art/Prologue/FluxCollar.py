"""Film insert: twisted field vanes and carbon shoes. +X into the engine."""
# SPDX-License-Identifier: MIT


def impingement8(group, metal, glow, F, base):
    x,y,z,r=base
    def at(u,a,t):
        return V((x+t,y+u*r*cos(a),z+u*r*sin(a)))
    def outward(obj,pts,faces,slot):
        total=0.
        for face in faces:
            o=pts[face[0]]-pts[0]
            for i in range(1,len(face)-1):
                total+=o.dot((pts[face[i]]-pts[0]).cross(pts[face[i+1]]-pts[0]))
        obj.geo(pts,faces if total>=0 else [f[::-1] for f in faces],slot)
    def inset(element,angles,rho,colour):
        pts=[]
        for a in angles:
            pts.extend(at(f,a,d) for f,d in rho)
        n=len(rho)
        faces=[]
        for i in range(len(angles)-1):
            for j in range(n):
                l=i*n+j
                k=i*n+(j+1)%n
                faces.append((l,l+n,k+n,k))
        top=n*(len(angles)-1)
        faces.extend((tuple(reversed(range(n))),tuple(range(top,top+n))))
        outward(element,pts,faces,colour)
    for j in range(31):
        a=tau*j/31.
        # A twisted stack of graphite field guides breaking up the plasma
        # collar. Each blade is grounded in the inner ceramic ferrule.
        pts=[]
        for i in range(7):
            u=i/6.
            rho=.215+.614*u
            angle=a+.371*u**1.42
            width=.077+.023*sin(pi*u)
            distance=9.26-3.79*u+.41*sin(pi*u)
            pts.extend(at(rho,angle+alpha,distance+d) for alpha,d in
                       [(-width*.56,-.12),(.088*width,-.34),(.473*width,-.31),(.68*width,.31),(-.31*width,.419)])
        faces=[]
        for i in range(6):
            for k in range(5):
                p=i*5+k;v=i*5+(k+1)%5
                faces.append((p,p+5,v+5,v))
        faces.extend((tuple(range(5)),tuple(reversed(range(30,35)))))
        outward(metal,pts,faces,F[8] if j%4 else F[2])
        group.rod(pts[0],pts[5],.06,glow,6)
        if j%3:
            group.rod(pts[20],pts[25],.036,F[1],5)
    for j in range(24):
        a=tau*j/24.
        def span(width):return [a+k*.5*width for k in range(-2,3)]
        inset(metal,span(.099),[(.949,2.83),(.968,2.65),(.929,4.91),(.896,4.91)],F[0])
        inset(metal,span(.111),[(.971,-.29),(.984,-.75),(1.023,-.749),(1.054,-.629),
                                (1.067,.514),(1.068,1.29),(.991,1.41)],F[8] if j%4 else F[2])
        inset(metal,span(.091),[(.989,-.731),(.996,-.81),(1.024,-.806),(1.033,-.745)],F[6])
        if j%3==0:
            inset(group,span(.069),[(.992,-.811),(.997,-.826),(1.009,-.828),(1.009,-.805)],glow)
        for v in (-.073,.073):
            metal.rod(at(1.012,a+v,-.53),at(1.012,a+v,-.867),.073 if r<13 else .122,F[0],6)
    # Axial field cage foreground. The three chamfered iris rings are
    # staggered to leave a sight line to the hot throat in the first place.
    for k in range(12):
        a=tau*k/12
        for j in (0,1):
            theta=a+.094*j
            metal.rod(at(.944,theta,.41),at(.817,theta+.046,5.27),.144,F[8],8)
            metal.rod(at(.903,theta+.021,2.21),at(.843,theta+.178,5.39),.057,F[6],7)
        group.rod(at(.917,a+.046,1.5),at(.862,a+.082,4.39),.071,glow if k%3==2 else F[6],7)
        metal.rod(at(1.068,a,2.9),at(1.113,a+.1,6.21),.154,F[0],8)
        metal.rod(at(1.113,a+.1,6.2),at(1.088,a+.18,11.4),.112,F[3 if k%2==1 else 8],8)
    # A dim cold annulus interrupts the repetitive luminous coils. The last
    # thing the bridge extinguishes is the central emitter.
    group.ring((x+9.3,y,z),X,.205*r,.041*r,.74,F[6],60)
    group.ring((x+9.02,y,z),X,.174*r,.011*r,.13,F[8],64)
