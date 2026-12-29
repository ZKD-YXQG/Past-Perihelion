"""Conformal access covers, optical pickups, radiator vanes and battens.
Survey the actual flight plates. Do not bridge a structural joint or put a
flat service lid across a hatch, service trench, lamp or discontinuity.
"""
# SPDX-License-Identifier: MIT
def outfit12():
    w=shop.tint
    number=0;units=[]
    for (side,plate),q in shell9.items():
        if plate==0:continue
        shell=next(o for o in q.children if o.get('System')=='SKIN')
        a=min(p[0] for p in shell.bound_box)
        b=max(p[0] for p in shell.bound_box)
        g=Parts();index=0
        def seat(src,axis,xr,yr):
            ok,v,N,face=shell.ray_cast(src,-axis,distance=100.)
            if not ok or v.dot(axis)<21.1 or N.dot(axis)<.679:return
            if shell.data.polygons[face].material_index in (4,5,7,10):return
            # A short ray at each corner prevents lids resting on features that
            # protrude from the flying skin. Tolerance is below the gasket.
            U=V(X)-N*N.x
            if U.length<.4:return
            U.normalize();B=N.cross(U)
            for x,y in ((1,1),(1,-1),(-1,1),(-1,-1),(.0,1),(.0,-1),(1,0),(-1,0)):
                p=v+U*(xr*x)+B*(yr*y)
                found,k,n,_=shell.ray_cast(p+N*.87,-N,distance=1.087)
                if not found or (k-p).length>.136 or n.dot(N)<.85:return
            return v,U,B,N
        def install12(found,size,kind,hand):
            p,u,v,z=found
            D=M((u,v,z)).transposed()
            def pt(x,y,h):return p+size*(u*x+v*y+z*h)
            def box(x,y,h,X,Y,H,m):g.box(pt(x,y,h),V((X,Y,H))*size,m,D)
            def turn(x,y,h,a,b,c,r,mat,t=None):g.rod(pt(x,y,h),pt(a,b,c),r*size,mat,8,thick=t*size if t else None)
            gray=F[0];brass=w['Brass'];cyan=w['Flow'];snow=w['Ceramic']
            # Most of the plate remains clean. Three distinct recognizable families.
            box(0,0,.074,4.09,1.82,.19,F[6])
            box(0,0,.181,3.993,1.748,.114,gray if kind!=1 else F[2])
            if kind==0:
                # Two adjacent heat sink cassettes with frames and separate louvres.
                for j in (-1,1):
                    box(j*.943,0,.265,1.67,1.38,.111,F[6])
                    for k in range(7):
                        g.box(pt(j*.943+(k-3)*.216,0,.352),V((.13,1.29,.117))*size,F[8] if k%3 else F[2],D@M.Rotation(-.33,3,'Y'))
                    box(j*1.878,.0,.304,.082,1.516,.156,w['Saffron'])
            elif kind==1:
                # A recessed, accessible lens with parallel guide rails and an
                # asymmetric electronics can. The rail never obstructs its pupil.
                for r,h,t,m in ((.697,.269,.194,F[8]),(.601,.391,.164,brass),(.509,.47,.231,F[6])):
                    g.ring(pt(.934,0,h),z,r*size,.142*size,t*size,m,18)
                turn(.934,0,.23,.934,0,.513,.406,F[11])
                turn(.934,0,.511,.934,0,.529,.161,cyan)
                box(-.971,.0,.377,1.614,1.012,.294,snow)
                box(-.971,-.171,.532,1.267,.296,.049,F[2])
                for k in range(3):box(-1.412+.216*k,-.173,.56,.127,.211,.027,w['Arc'] if k==2 else cyan)
                for j in (-1,1):
                    turn(-1.776,.686*j,.413,-.14,.686*j,.413,.069,F[8])
                    for e in (-1.712,-.19):box(e,.682*j,.32,.157,.107,.264,F[8])
            else:
                box(0,.0,.276,3.851,1.536,.098,snow if kind==2 else F[0])
                turn(-.194,0,.316,-.194,0,.439,.594,F[8])
                turn(-.194,0,.43,-.194,0,.463,.441,F[2])
                for h in (-1.,1.):
                    box(h*1.471,.0,.396,.49,1.358,.191,F[2])
                    for i in range(3):box(h*1.472,(i-1)*.35,.503,.338,.142,.048,w['Saffron'] if kind==2 else F[8])
                turn(-.519,-.178,.51,.163,.194,.51,.092,brass,.111)
            for j in (-1.,1.):
                for k in (-1.,1.):turn(1.917*j,k*.781,.21,1.917*j,k*.781,.304,.066,F[8])
            if hand:
                for y in (-1,1):
                    for v1 in (-1.601,1.601):turn(v1,y*.819,.19,v1,y*.819,.74,.052,F[8])
                    turn(-1.64,y*.819,.705,1.64,y*.819,.705,.06,F[8])
        for rank,x in enumerate(np.arange(max(a+4.37,-172),min(b-4.03,231.),8.378)):
            for mode in (0,1,2):
                if mode==0:
                    if -158.<x<-97. or 152.<x<180. or -92.<x<-83.:continue
                    src,axis=V((x,side*86.,(8.627 if rank%3 else -5.381))),V((0,side,0))
                else:
                    y=(6.28 if mode==1 else 16.53)+.32*(plate%3)
                    if mode==1 and abs(x)<12:continue
                    src,axis=V((x,y*side,86.)),V(Z)
                size=(1.02,.891,.713,1.26)[(mode+plate*3+rank)%4]
                found=seat(src,axis,size*2.22,size*1.03)
                if found is None:continue
                kind=((rank+2*mode+plate)%7)
                kind=(0,2,1,0,3,0,2)[kind]
                install12(found,size,kind,index%4==2)
                index+=1
        if g.faces:
            o=g.put('Flush deck / '+q.name,q,.024,2)
            o['System']='SKIN';o['Relay exterior']=index
            timed11(o,27.6)
            units.append(o)
            number+=index
    print('DECK EQUIPMENT',number,'units on',len(units),'plates',flush=True)
outfit12()
