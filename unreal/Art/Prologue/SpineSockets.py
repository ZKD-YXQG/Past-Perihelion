"""Physical boundaries between unequal pressure sections.
The halves travel with their own pressure unit. Split at x=station. The
two brass faces meet on that datum, not on a floating trim panel.
"""
# SPDX-License-Identifier: MIT
def saddles10(shop):
    w=shop.tint
    # Clear width at the pressure shoulder (metres), before the exterior rim.
    beam=[17.47,18.51,16.99,18.74,17.45,18.17,16.8,17.03,16.71]
    for seam in range(1,len(BLOCKS)):
        a=BLOCKS[seam][0];x=STATIONS[a]
        lhs=BLOCKS[seam-1][2];rhs=BLOCKS[seam][2]
        splice=lhs+' → '+rhs
        width=max(beam[seam-1:seam+1])+.667
        for half in [-1,1]:
            ix=seam if half>0 else seam-1
            carrier=BLOCKS[ix][2]
            g=Parts();t=Parts();d=Parts()
            for side in (-1,1):
                def p(dx,y,h):return V((x+half*dx,y*side,h))
                # Unequal flank widths are faired into one common compression
                # face. Service risers remain within the arms of the joint.
                lower=-10.38
                cutout=side<0 and 'DOCK' in (lhs,rhs)
                cross=[(0,-13.8),(14.91,-13.41),(width-.666,lower),
                       (width,-6.63),(width+.38,1.42),(width-.011,8.41),(width-.624,12.55),
                       (14.11,14.227),(7.411,14.62),(0,14.81)]
                for m,((ya,za),(yb,zb)) in enumerate(zip(cross,cross[1:])):
                    if cutout and m in (2,3):continue
                    for dx,r,c in [(.108,.207,F[6]),(.309,.224,F[8]),(.573,.338,w['Cobalt'])]:
                        edge=V((0.,side*(zb-za),ya-yb)).normalized()
                        t.rod(p(dx,ya,za),p(dx,yb,zb),r,c,thick=.207 if dx<.2 else .319)
                        if dx==.309:t.rod(p(dx,ya,za)+.162*edge,p(dx,yb,zb)+.162*edge,.091,w['Brass'],6)
                # Double-shear bolts tie the sloped walls to their ring frames.
                for z0 in (-9.624,-4.77,1.37,6.831,11.48):
                    if cutout and z0<0.:continue
                    yy=width+.431 if z0<10. else width-.273
                    y=beam[ix]+.481
                    g.box(p(.683,yy-.36,z0),(1.257,1.567,1.241),F[0])
                    g.box(p(.981,yy+.308,z0),(.841,.348,.955),w['Ceramic'])
                    g.rod(p(.662,yy,z0),p(2.576,y-.042,z0+.482),.486,F[2],thick=.754)
                    g.rod(p(.788,yy,z0),p(2.79,y-.183,z0-.561),.322,F[8],thick=.397)
                    for zz in (-.278,.278):
                        d.rod(p(.826,yy+.241,z0+zz),p(.826,yy+.623,z0+zz),.157,w['Saffron'],8)
                    # Round split flange on the joining plane: one half per carrier.
                    g.rod(p(0.,yy+.386,z0),p(.779,yy+.386,z0),.29,F[8],12)
                    g.ring(p(.068,yy+.386,z0),X,.432,.192,.136,w['Brass'],14)
                # Crown spine access ways branch across the collars without
                # masking their pressure faces or obstructing the lifting hooks.
                dz=15.33;ay=13.717
                t.box(p(1.672,ay,dz),(3.279,1.513,.131),F[0])
                for k in range(9):
                    d.box(p(.233+.349*k,ay,dz+.082),(.211,1.51,.091),F[8])
                for yy in [ay-.74,ay+.74]:
                    g.rod(p(.031,yy,dz+.974),p(3.29,yy,dz+.974),.092,F[3],8)
                    g.rod(p(.031,yy,dz+.471),p(3.29,yy,dz+.471),.053,w['Nickel'],7)
                    for dx in (.359,1.758,3.248):
                        g.rod(p(dx,yy,dz+.978),p(dx,yy,13.933),.086,F[0],8)
                for dx in (.329,3.127):
                    g.rod(p(dx,ay+.658,dz-.04),p(dx,ay+2.471,13.416),.164,F[8],thick=.183)
                    d.box(p(dx,ay+.79,dz+.964),(.204,.168,.176),w['Arc'])
                # A physical docking sleeve at every through corridor.
                for deck in range(5,11):
                    z=origin(deck)
                    for centre,hw in [(0,1.51)]+([(-8.414,.689)] if side<0 and deck==7 and a==7 else []):
                        if centre==0:
                            y=1.607
                            g.box(p(.116,y,z+1.515),(.222,.158,3.03),F[2])
                            g.box(p(.118,.776,z+.008),(.23,1.562,.018),F[8])
                            g.box(p(.113,.792,z+3.2),(.219,1.584,.112),F[0])
                        else:
                            for j in (-1.,1.):
                                g.box(p(.119,abs(centre)+j*hw,z+1.591),(.229,.077,3.141),F[2])
                            g.box(p(.114,abs(centre),z+.008),(.228,2.*hw,.018),F[8])
            for kit,title,sysname in [(g,'Forks and pressure sleeves','FRAME'),(t,'Compression web','JACKET'),
                                      (d,'Toe boards and lock pins','HAB')]:
                part=shop.attach(kit,splice+' / '+title,carrier,sysname,.018)
                part['Join']=splice
                part['Datum']=x
                part['Face']=half
saddles10(shop)
