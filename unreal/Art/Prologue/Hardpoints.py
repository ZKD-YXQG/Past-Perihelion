"""Attitude nozzles bear on paired load spreaders, not on propellant lines."""
# SPDX-License-Identifier: MIT
def hardpoints10(shop):
    w=shop.tint
    for record in drive10.PORTS:
        label=record['id'];face=V(record['axis']);port=V(drive10.inlet(record))
        a=V((1.,0.,0.));b=face.cross(a)
        aft=port.x<0
        # The rails terminate on a pressure shoulder, the lower keel, or a
        # frame web. The fine feed and cable through the centre remain clear.
        if face.z>0:seat=17.01 if aft else 16.06
        elif face.z<0:seat=19.73
        else:seat=17.07 if aft else 16.41
        length=abs(port.dot(face))-seat
        assert length>1.7,label
        g=Parts();ties=Parts()
        def at(d,x,z):return port-face*d+a*x+b*z
        def cap(d,half,height,thick,mat):
            for sg in (-1,1):
                g.rod(at(d,-half,sg*height),at(d,half,sg*height),thick,mat,thick=thick*1.613)
                g.rod(at(d,sg*half,-height),at(d,sg*half,height),thick,mat,thick=thick*1.613)
        cap(.067,6.34,4.13,1.32,F[2])
        cap(length,6.49,4.43,1.22,F[0])
        cap(length*.63,6.41,4.29,.511,F[8])
        g.ring(port,face,2.041,.487,.843,w['Brass'],24)
        for j in (-1,1):
            for k in (-1,1):
                bearing=at(.41,j*6.34,k*4.16)
                foot=at(length,j*6.49,k*4.43)
                ties.rod(at(.189,1.41*j,1.41*k),bearing,.52,F[8],thick=.67)
                g.rod(bearing,foot,.832,F[0],thick=1.102)
                g.rod(foot,at(length+.237,j*6.49,k*4.43),.991,w['Saffron'],10)
                g.rod(at(-.215,6.34*j,4.13*k),at(.766,6.34*j,4.13*k),.854,F[8],12)
                for dx in (-1.31,1.31):
                    ties.rod(foot+a*dx,foot+a*dx+face*.371,.161,w['Brass'],8)
                    ties.rod(foot,foot+a*dx,.525,F[8],thick=.726)
                count=max(1,int(length/6.97))
                for step in range(count):
                    lo=length*step/count;hi=length*(step+1)/count
                    m0=j*(1 if step%2 else -1)
                    if j<0:
                        ties.rod(at(lo,m0*6.33,k*4.21),at(hi,-m0*6.33,k*4.21),.461,F[8],thick=.665)
                    else:
                        ties.rod(at(lo,k*6.33,m0*4.22),at(hi,k*6.33,-m0*4.22),.427,F[2],thick=.56)
                    if step and j==k==1:cap(lo,6.44,4.26,.449,F[8])
        # Fork into the two stringers adjacent to the relevant station.
        for sg in (-1,1):
            if face.y:
                dest=V((port.x+5.47*sg,face.y*16.337,-14.278))
                g.rod(at(length,sg*6.49,-abs(b.z)*4.43*b.z),dest,.94,F[2],thick=1.337)
                g.rod(at(length*.629,sg*6.41,-abs(b.z)*4.29*b.z),dest,.761,F[8],thick=.931)
            elif face.z>0:
                dest=V((port.x+6.49*sg,port.y,13.41))
                for k in (-1.,1.):g.rod(at(length,sg*6.49,k*4.43),dest,.727,F[2],thick=.983)
            else:
                for k,y in [(-1,7.44),(1,14.61)]:
                    dest=V((port.x+sg*6.49,math.copysign(y,port.y),-24.58 if y<8. else -20.17))
                    g.rod(at(length,sg*6.49,k*4.43*b.y*math.copysign(1.,port.y)),dest,.781,F[2],thick=.912)
        for kit,purpose in [(g,'load spreader'),(ties,'raking truss')]:
            ob=shop.attach(kit,label+' / '+purpose,'line-'+label,'POD',.032)
            ob['Hardpoint']=label
            kv(ob,'hide_render',True,1)
            kv(ob,'hide_render',False,1+round(21.6*60))
hardpoints10(shop)
