"""Asteria wing. One independently isolatable heat exchanger in centimetres.
The negative-Y port leaf is also exported in hinge-local coordinates for Chaos.
"""
def exchanger(origin,side=-1,pitch=.232,twist=0.,damaged=False):
    # All three carriers sweep aft. A rigid cold spine distributes coolant to
    # replaceable graphite vanes. Recessed collectors sit under the root fairing.
    # Make one jig-local part first. Otherwise the helper's shortest-axis
    # convention rotates a cross section differently in each inclined bank.
    root=V(origin)
    mat=Euler((side*pitch,twist,0)).to_matrix()
    points,polys,_=groups[stage,name]
    first,head=len(points),len(polys)
    def p(x,y,z):
        return V((x-.4978*y,-y,z))
    def prism(shape,z,d,slot):
        join([p(x,y,z-d/2) for x,y in shape],[p(x,y,z+d/2) for x,y in shape],slot)
    def strip(a,b,w,h,slot):
        beam(p(*a),p(*b),w,h,slot)
    def line(a,b,r,slot):
        pipe(p(*a),p(*b),r,slot,8)
    prism([(-132,-668),(92,-668),(164,-467),(122,641),(-82,657),(-157,305)],0,146,2)
    for k in (-1,1):
        strip((k*96,-694,-30),(k*96,694,-30),38,86,8)
        line((k*65,-697,65),(k*65,694,65),23,3 if k>0 else 8)
        line((k*120,-602,48),(k*116,602,48),9,0)
        # Dihedral pair with unequal chords, exposed return manifold and blade gaps.
        for row in range(6):
            y=-619+209*row
            length=806-(row%3)*26
            if damaged and k<0 and row in (1,4):length=338
            def blade(u,v,z):
                return p(k*u,y+v+(u-108)*.117,z+(u-108)*.136)
            outline=[(98,0),(length-115,0),(length,78),(length-65,165),(176,165),(98,143)]
            join([blade(x,b,-24) for x,b in outline],[blade(x,b,24) for x,b in outline],6 if damaged else 11)
            for u in (-1,1):
                beam(blade(109,3,u*22),blade(length-111,3,u*22),18,19,8)
                beam(blade(154,115,u*25),blade(length-110,115,u*25),5,6,2)
            beam(blade(length-118,5,2),blade(length,80,2),28,47,3 if row==0 else 1)
            beam(blade(144,16,-28),blade(length-157,136,-28),19,22,0)
        strip((k*791,-586,93),(k*771,612,93),43,61,2)
        line((k*781,-611,124),(k*781,608,124),10,8)
        strip((k*797,-488,116),(k*797,-255,116),37,25,1)
        strip((k*797,-252,116),(k*797,-197,116),33,24,3)
        strip((k*124,-594,-62),(k*774,-25,53),37,38,8)
        strip((k*774,-25,53),(k*127,572,-46),32,32,8)
        line((k*112,584,-11),(k*112,704,-11),42,2)
        line((k*112,605,-11),(k*112,636,-11),51,1)
    for y in [-501,-164,166,490]:
        strip((-154,y,75),(154,y,75),43,19,8)
    prism([(-58,-380),(58,-340),(58,314),(0,411),(-58,336)],88,10,5)
    strip((0,-421,94),(0,-293,94),12,8,7 if not damaged else 4)
    for i in range(first,len(points)):
        x,y,z=points[i]
        points[i]=root+mat@V((x,-side*y,z))
    if side>0:
        for i in range(head,len(polys)):polys[i]=polys[i][::-1]
