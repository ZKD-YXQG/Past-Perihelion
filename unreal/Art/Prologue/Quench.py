"""Pressure relief manifold around the pulse-drive burst disk. Local metres.
Five staggered feeds survive on each side. Clamps remain on the pressure
frame, while bridges over the explosive disk follow a released quadrant.
"""
# SPDX-License-Identifier: MIT


def quench8(parent,F,p,hot,black,copper,broken=False):
    frame=Parts()
    def at(x,y,z):return p+V((x,y,z))
    def ring(r,d,y,h,mat,n=88):
        frame.ring(at(0,y,0),Y,r,d,h,mat,n)
    def arc(r1,r2,a,b,front,back,m):
        # On the vessel's port cheek the outward face points along -Y.
        pts=[]
        for t in np.linspace(a,b,5):
            for r,y in ((r1,front),(r2,front),(r2,back),(r1,back)):
                pts.append(at(r*cos(t),y,r*sin(t)))
        faces=[]
        for i in range(4):
            for j in range(4):
                k=4*i+j;l=4*i+(j+1)%4
                faces.append((k,l,l+4,k+4))
        faces.extend(((3,2,1,0),(16,17,18,19)))
        frame.geo(pts,faces,m)
    # The load path is entirely outside the exploding disk. The upper and
    # lower lands and two wide outlet shoes meet the back of this retaining rim.
    ring(9.934,1.815,-2.23,.884,F[6])
    for r,g,y,w,m in ((9.96,.23,-2.67,.471,F[8]),(9.62,.142,-2.73,.24,copper),
                      (9.34,.103,-2.61,.367,F[2]),(8.36,.207,-2.638,.61,F[8])):
        ring(r,g,y,w,m)
    for k in range(24):
        a=tau*k/24
        arc(8.41,9.47,a-.117,a+.117,-2.92,-2.357,F[8] if k%4 else F[1])
        arc(8.58,9.37,a-.092,a+.092,-3.01,-2.89,F[0])
        arc(8.76,8.951,a-.069,a+.069,-3.066,-2.97,copper if k%4 else hot)
        for sign in (-1,1):
            t=a+sign*.083
            center=at(9.08*cos(t),-3.06,9.08*sin(t))
            frame.rod(center+V((0,.106,0)),center-V((0,.033,0)),.118,F[6],6)
    for d in (-1,1):
        for u in (-1,1):
            # Chamfered cast bracket bridging a rectangular bay and the
            # inspection port, with stepped channels milled into the face.
            origin=at(0,-2.27,0)
            trace=[(16.96,9.82),(8.26,9.82),(5.33,8.1),(8.01,5.83),
                   (10.06,3.5),(16.91,4.69)]
            def profile(z):return [origin+V((d*x,z,u*h)) for x,h in trace]
            faces=[tuple(reversed(range(6))),tuple(range(6,12))]+[(i,(i+1)%6,(i+1)%6+6,i+6) for i in range(6)]
            v=profile(.251)+profile(-.773)
            frame.geo(v,[q if d*u>0 else q[::-1] for q in faces],F[8])
            frame.rod(at(d*17.3,-3.1,u*9.27),at(d*8.003,-3.1,u*9.27),.284,F[1],9)
            frame.rod(at(d*16.91,-3.12,u*4.88),at(d*10.27,-3.12,u*4.17),.236,black,9)
            for j in range(7):
                x=d*(10.56+.861*j)
                z=u*(6.782+.05*j)
                frame.box(at(x,-3.076,z),(.72,.22,3.23-.104*j),F[6],(0,-d*u*.186,0))
                frame.box(at(x,-3.21,z),(.324,.107,2.97-.113*j),F[2 if j!=5 else 3],(0,-d*u*.186,0))
            for j in range(3):
                x=d*(8.14+.653*j)
                frame.rod(at(x,-3.03,u*8.43),at(x,-3.209,u*8.43),.221,black,9)
                frame.rod(at(x,-3.126,u*8.43),at(x,-3.294,u*8.43),.144,F[1],6)
        # Five pressure feed lines with ferrules and a compact valve rack.
        for row in range(5):
            offset=(row-2)*1.13
            path=[at(d*x,-h,z) for x,h,z in [
                  (18.,2.41,1.49*offset),(16.88,3.41,1.48*offset),
                  (15.94,3.59,1.45*offset),(14.51,3.59,offset),
                  (11.41,3.59,offset),(10.07,3.14,.862*offset),(9.58,2.51,.816*offset)]]
            frame.cable(path,.207 if row%2 else .381,copper if row%2 else F[8],10)
            for x in (11.63,13.81,14.2):
                frame.ring(at(d*x,-3.59,offset),X,.483,.326,.228,F[0] if x<14 else F[1],12)
        frame.box(at(d*15.74,-3.631,0),(2.17,1.043,7.64),F[6])
        frame.box(at(d*15.74,-4.08,0),(2.011,.764,7.22),F[8])
        for j in range(5):
            center=at(d*15.74,-4.41,(j-2)*1.347)
            frame.ring(center,Y,.54,.273,.304,black,16)
            frame.rod(center,center-V((0,.248,0)),.338,copper,10)
            frame.rod(center-V((0,.245,0)),center-V((0,.282,0)),.191,F[2] if j%2 else hot,10)
        for j in range(4):
            h=d*(10.76+.386*j)
            frame.cable([at(-18.4,-.32,h),at(-13.,-2.,h),at(11.1,-2.03,h),at(18.4,-.13,h)],.146,F[8] if j%3 else copper,8)
    frame.put('Closed helium loop',parent,.018,1)
    if not broken and shot in ('corehit','graze','coast'):
        for side in (-1,1):
            font('Valve / pressure limits',at(13.23*side,-3.43,9.23),'K 12    /    QUENCH      07',.353,F[6],parent=parent)


def bridge8(q,pol,center,j,a,F,hot,copper):
    # These bits are bolted to an individual lock, not the static frame.
    for d in (-1,1):
        h=d*.117
        q.rod(pol(4.541,-3.182,h)-center,pol(7.871,-3.182,h)-center,.081,F[6],7)
        q.rod(pol(6.728,-3.21,h)-center,pol(7.52,-3.21,h)-center,.071,copper,7)
    for i in range(5):
        v=pol(4.728+.347*i,-3.279,.077)-center
        q.box(v,(.227,.124,.174),F[0 if i%3 else 8],(0,-a,0))
    q.box(pol(6.94,-3.194)-center,(.72,.174,.65),F[6],(0,-a,0))
    q.box(pol(6.94,-3.32)-center,(.541,.091,.32),F[8] if j%2 else copper,(0,-a,0))
    if not j%3:q.box(pol(6.94,-3.389)-center,(.158,.062,.281),hot,(0,-a,0))
