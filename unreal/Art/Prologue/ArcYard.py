"""Induction slipway workshop. Original survey heads, seam crawlers and
palm-size alignment claws. The spark bath is a local, ballistic fountain:
no stock footage, billboard flame or unmotivated smoke in hard vacuum."""
# SPDX-License-Identifier: MIT
import random
def workarc11(tool,origin,normal,a,b,flux=1.,width=1.,count=28):
    head=axis('Arc / electrode',origin,tool)
    norm=V(normal).normalized()
    u=norm.orthogonal().normalized();v=norm.cross(u)
    L=light('Arc / envelope',(0,0,0),(0,0,0),(.51,.767,1.),0,.679*width,'POINT',parent=head)
    L.location=norm*.288*width
    lightshape=Parts()
    lightshape.rod((0,0,0),norm*.227*width,.137*width,actinic,12)
    lightshape.ring(norm*.147*width,norm,.21*width,.099*width,.067*width,reveal,14)
    tool11(lightshape,'Arc / pool',head,a,b)
    for t in [0,a-.08]:kv(L.data,'energy',0.,1+60*t)
    for i in range(1+int((b-a)*10)):
        energy=flux*(2927.+345.*sin(i*1.723)+262.*cos(i*.611))
        kv(L.data,'energy',energy,1+60*(a+i*.1))
    kv(L.data,'energy',0.,1+60*b)
    # Unbiased ejecta in the outward hemisphere, a short hot core and
    # a longer dim tail. Animated once per grain and repeated at its lifetime.
    gen=random.Random(115+int(17*a)+count)
    for j in range(count):
        t=tau*gen.random()
        eject=norm*gen.uniform(.18,.95)+(u*cos(t)+v*sin(t))
        speed=eject.normalized()*gen.uniform(2.,16.)*width
        life=gen.uniform(.22,.94)
        hot=gen.uniform(.019,.057)*width
        trace=Parts()
        trace.rod(-speed*.017,speed*.008,hot*.73,spark,5)
        trace.rod(speed*.005,speed*.009,hot,actinic if j%4==1 else reveal,5)
        ember=tool11(trace,'Arc / droplet',head,a,b)
        start=a-life*gen.random()
        for k,mul in [(0,.001),(.05,1.),(.43,.884),(.84,.288),(.97,.001),(1,.001)]:
            time=start+life*k
            pos(ember,speed*(life*k),1+60*time)
            kv(ember,'scale',(mul,mul,mul),1+60*time)
        for fc in ember.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
            if fc.data_path not in ('location','scale'):continue
            fc.modifiers.new('CYCLES')
            if fc.data_path=='location':
                for key in fc.keyframe_points:key.interpolation='LINEAR'

def rig11(j,y,start,end,a,b,arc=1.,forward=-1.):
    w=shop.tint
    base=axis('KSW / seam tractor %02d'%j,parent=dock)
    pos(base,(start,y,-16.658),1+a*60)
    pos(base,(end,y,-16.658),1+b*60)
    for f in base.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
        for p in f.keyframe_points:p.interpolation='LINEAR'
    if forward>0:base.rotation_euler.z=pi
    chassis=Parts()
    for side in (-1.,1.):
        def c(x,y,z):return (x,side*y,z)
        chassis.box(c(.2,.66,.51),(5.72,.49,.81),F[0])
        chassis.box(c(.1,.74,1.01),(6.29,.891,.298),w['Saffron'])
        for axle in np.arange(-2.36,3.,.71):
            chassis.rod(c(axle,.411,.339),c(axle,.942,.339),.327,F[8],14)
            chassis.ring(c(axle,.88,.339),Y,.233,.095,.22,F[0],12)
            chassis.rod(c(axle,.92,.339),c(axle,.989,.339),.091,w['Brass'],8)
        for i in range(8):
            chassis.box(c(.064+i*.304,1.231,1.63),(.133,.113,.433),F[6],(0.,.39,0.))
        chassis.box(c(1.748,1.009,1.61),(3.147,.431,.898),F[2])
        chassis.box(c(1.54,1.234,1.198),(2.945,.12,.086),reveal)
        for z in [1.14,2.26]:
            chassis.rod(c(-2.53,1.09,z),c(3.219,1.09,z),.067,w['Brass'],7)
        chassis.rod(c(1.803,.59,2.37),c(1.803,.71,3.73),1.07,F[0],22)
        chassis.rod(c(1.81,.711,3.723),c(1.81,.757,4.094),.714,ochre,22)
        chassis.ring(c(1.81,.711,3.812),Z,.781,.201,.067,reveal)
    for x in [-2.29,-.293]:
        chassis.box((x,0.,1.76),(1.648,2.05,1.578),w['Ceramic'])
        chassis.box((x,0.,2.559),(1.38,1.83,.17),steel)
        chassis.box((x,0.,2.664),(.79,.977,.089),F[6])
    chassis.box((.18,0.,1.444),(5.98,2.18,.731),F[0])
    # Gimbal, twin boom spars, load-sensing strut, wrist and the torch.
    points=[V((-1.38,0.,2.43)),V((-3.917,0.,5.526)),V((-8.821,.092,3.246)),V((-9.486,.084,.975))]
    for i,p in enumerate(points):
        r=(.831,.693,.513,.377)[i]
        chassis.rod(p-V((0,r,0)),p+V((0,r,0)),r,F[0],18)
        for side in (-1,1):
            for rad0,d,m in [(.957,.94,w['Saffron']),(.717,1.048,steel),(.414,1.155,F[6]),(.174,1.193,reveal)]:
                chassis.rod(p+V((0,r*side*.9,0)),p+V((0,r*side*(d+.133),0)),r*rad0,m,16)
        if i==0:continue
        A=points[i-1];direction=(p-A).normalized();normal=direction.cross(V(Y)).normalized()
        for side in (-1,1):
            off=V((0,.487*side,0))
            chassis.rod(A+off,p+off,.382,w['Ceramic'] if i<3 else ochre,thick=.611)
            chassis.rod(A+off+normal*.397,p+off+normal*.316,.093,F[8],8)
        for sg in [-1.,1.]:
            for aa,bb,radius,col in [(0.,.64,.126,F[0]),(.64,1.,.077,w['Nickel'])]:
                chassis.rod(A.lerp(p,aa)+normal*sg*.557,A.lerp(p,bb)+normal*sg*.557,radius,col)
    chassis.rod(points[-1],(-9.812,0,.194),.213,steel)
    chassis.rod((-9.812,0,.194),(-9.846,0,.0),.123,w['Brass'])
    tool11(chassis,'KSW / ceramic carriage, arm and service lines',base,a,b,.024)
    workarc11(base,(-9.846,0.,.015),(-.6,-.6,1.),a,b,arc*1.5,1.13,53 if j==1 else 19)
    if j==1:
        # Charged welding lead leaves the rear spool in a hanging arc.
        lead=Parts()
        for sign in (-1,1):
            locus=[V((1.91+.8*cos(t),.88*sign,2.83+.8*sin(t))) for t in np.linspace(0,tau*2,49)]
            lead.cable(locus,.103,ochre)
            lead.cable([(1.641,.878*sign,3.446),(-1.803,.91*sign,3.734),(-3.447,.832*sign,5.23),
                         (-5.37,.897*sign,4.042),(-7.71,.887*sign,3.276),(-8.98,.577*sign,2.10)],.082,F[6])
        # Layered radiator fins, oil sight glass, cable retainers and rivets.
        for side in (-1.,1.):
            for z0 in (1.19,2.25):
                for cx in (-2.48,-1.71,-.93,-.17,.69,1.54,2.43,3.03):
                    lead.rod((cx,side*1.04,z0),(cx,side*1.18,z0),.058,F[8],7)
            for u in range(13):
                lead.box((-2.977+u*.113,side*1.054,1.78),(.052,.157,.694),F[8],(0.,-.144,0.))
            lead.box((-.302,side*1.061,1.87),(1.531,.074,.607),F[0])
            for u in range(7):
                lead.box((-.896+u*.109,side*1.112,1.788),(.07,.09,.214),w['Arc'] if u<4 else F[8])
            for a0 in (.33,1.91,3.52,5.11):
                for q0 in (0,.36):
                    lead.rod((-3.917+.51*cos(a0+q0),side*.85,5.526+.51*sin(a0+q0)),
                         (-3.917+.51*cos(a0+q0),side*.924,5.526+.51*sin(a0+q0)),.066,F[8],8)
            lead.rod((2.71,side,2.42),(2.71,side,3.966),.066,F[8],7)
            lead.rod((2.71,side,3.966),(2.71,side,4.192),.101,bay,9)
        for u in range(8):
            lead.box((-2.82+.177*u,0.,2.68),(.081,1.44,.115),F[8])
        tool11(lead,'KSW / welding lead',base,a,b)
rig11(1,-16.11,-75.3,-109.27,0.,3.6,2.43)
rig11(2,16.11,-161.81,-126.36,0.,3.6,2.06,1.)
rig11(3,-16.11,-166.74,-153.07,0.,3.6,1.61,1.)

def shoulder11():
    """Split socket on the outboard face of each wing engine. The inner
    quadrant remains clear for M1 and M5. Dogs stop against the load ring."""
    w=shop.tint
    for i,side in [(2,-1),(3,1)]:
        motor=drive10.MAIN[i]
        key=motor['id']
        x,y,z=motor['at']
        ring=Parts()
        def pt(dx,r,t):return V((x+dx,y+side*cos(t)*r,z+sin(t)*r))
        for j in range(25):
            t0=-.91+j*.083; t1=t0+.081
            for dx,rad0,thick,m in [(17.622,19.48,1.025,F[0]),(19.153,20.52,.516,steel),
                         (17.028,19.42,.269,ochre),(18.93,21.07,.198,w['Arc'] if j%6 else bay)]:
                ring.rod(pt(dx,rad0,t0),pt(dx,rad0,t1),thick,m,thick=thick)
            if j%3:continue
            ring.rod(pt(18.,19.85,t0),pt(29.5,22.8,t0),1.05,F[0],thick=1.42)
            ring.rod(pt(18.61,20.07,t0),pt(27.,24.3,t0),.449,F[8])
            ring.rod(pt(15.,19.6,t0),pt(19.24,19.6,t0),.411,w['Brass'],10)
            ring.rod(pt(14.92,19.6,t0),pt(15.2,19.6,t0),.283,steel,8)
            if j in (0,24):continue
            shoe=Parts()
            for d,r,m,h in [(15.6,19.1,w['Saffron'],1.17),(15.9,20.1,F[0],1.46),(16.22,21.4,steel,.631)]:
                shoe.rod(pt(d,r,t0-.057),pt(d,r,t0+.057),h,m,thick=h*.91)
            shoe.rod(pt(15.89,19.1,t0),pt(15.89,22.4,t0),.463,steel,10)
            shoe.rod(pt(14.91,19.44,t0),pt(14.91,20.38,t0),.186,reveal)
            claw=shoe.put(key+' / latch %02d'%j,mounts10['frame'],.033)
            claw['System']='FRAME'
            d=V((0.,side*cos(t0),sin(t0)))
            stroke11(claw,d*2.18,6.142+j*.004,6.533+j*.002)
        ring.put(key+' / fluted inlet',mounts10['frame'],.031)['System']='FRAME'
        # Orange alignment pins withdraw only after the dogs have turned.
        if side<0:
            job=axis('M3 / orbital brazing traveller',parent=dock)
            for i in range(37):
                t=5.975+.018*i; a=-.44+.0195*i
                pos(job,pt(17.,20.443,a),1+60*t)
                kv(job,'rotation_euler',(-a,0.,0.),1+60*t)
            tool=Parts()
            tool.box((.141,-1.77,.0),(1.933,1.383,2.114),w['Saffron'])
            tool.box((.282,-2.06,.0),(1.698,1.327,1.733),D)
            for h in (-1,1):
                tool.rod((.3,-1.538,h*.78),(.27,-.572,h*1.474),.276,F[8])
                tool.rod((.23,-.444,h*1.375),(.21,-.444,h*1.911),.262,steel)
                tool.box((.29,-2.759,h*.624),(1.167,.12,.184),reveal)
            tool.rod((0,-2.,0),(0,.22,0),.161,w['Brass'])
            tool11(tool,'M3 / orbital head',job,3.6,6.6,.048)
            workarc11(job,(0,.31,0.),(-.42,-1.,.09),6.07,6.6,3.19,1.25,43)

def clamps11():
    """Retain both halves by the outer flange, then preload the seam in a
    separate stroke. The movable shoe never crosses the opposing flange."""
    w=shop.tint
    for k in range(1,9):
        l=mounts10[BLOCKS[k-1][2]];r=mounts10[BLOCKS[k][2]]
        x=STATIONS[BLOCKS[k][0]]
        for sign in (-1.,1.):
            z=6.61 if k%2==0 else 4.87
            for half,car in [(-1.,l),(1.,r)]:
                def point(dx,y,dz):return V((x+half*dx,sign*(y-.552 if k!=4 else y),z+dz))
                holder=Parts();jaw=Parts()
                holder.rod(point(1.66,16.289,0),point(1.66,19.44,0),.913,F[2],12)
                holder.box(point(1.631,19.04,0),(2.43,.822,2.38),F[0])
                for h in (-1.,1.):
                    holder.rod(point(.281,19.425,h*.686),point(3.55,19.425,h*.686),.167,F[8],12)
                    holder.rod(point(1.281,19.473,h*.686),point(3.36,19.473,h*.686),.271,F[0],12)
                    holder.ring(point(1.328,19.473,h*.686),X,.303,.094,.112,w['Brass'],12)
                    holder.box(point(2.59,19.51,h*.79),(1.23,.27,.11),bay)
                # The port lock sits under a water skid. Both halves retract
                # behind the coaming once the through-pin is in place.
                socket=axis('Joint / retractable socket',parent=car)
                if k==4:
                    for t,recess in [(15.283,0.),(15.519,.694)]:
                        pos(socket,(0.,-sign*recess,0.),1+60*t)
                motor=holder.put('Joint %02d / motor'%k,socket,.022)
                motor['System']='FRAME'
                timed11(motor,9.6)
                jaw.box(point(.332,19.42,0),(.641,.751,1.461),ochre)
                jaw.box(point(.278,19.83,0),(.437,.084,1.056),w['Ceramic'])
                jaw.box(point(.288,19.89,0),(.16,.044,.753),F[6])
                shoe=jaw.put('Joint %02d / take-up'%k,socket,.027)
                shoe['System']='FRAME'
                a=r['Seated']+.01
                stroke11(shoe,(half*.592,0,0),a,a+.35)
                timed11(shoe,9.6)
            # Before the next cut the exposed seam is secured. Work lights
            # travel with its surface, never with the camera.
            if k==4 and sign==-1:
                robot=axis('Closure D07 / seam follower',parent=r)
                for i in range(21):
                    t=14.957+i*.0325
                    pos(robot,(x+.023,-19.24,8.19+2.11*(i/20)),1+60*t)
                p=Parts()
                p.box((.289,-.61,.74),(.921,.781,1.147),F[8])
                p.box((.289,-.974,.75),(.797,.297,.95),ochre)
                p.rod((0.,-.62,.94),(0,.19,0.),.128,w['Brass'])
                tool11(p,'D07 / hot shoes',robot,12.6,15.6,.034)
                workarc11(robot,(0,.33,0.),(0.,-1.,.017),14.998,15.6,.93,.87,36)

def transit11():
    # Coat spines and the port airlock have positive contact on each side.
    # Each plate carries a temporary surface trolley. Motorised skates
    # leave on overhead rails as soon as the closing pins seat.
    w=shop.tint
    for side in (-1,1):
        for i in (1,2,3,5,7,8,9):
            car=shell9[side,i]
            skin=next(c for c in car.children if c.get('System')=='SKIN')
            box=[V(b) for b in skin.bound_box]
            x=sum(v.x for v in box)/len(box)
            limit=max(v.y*side for v in box)
            # Survey the real lateral working surface of the plate.
            hits=[]
            for z in (-5.,-1.,4.,7.,10.,12.):
                hit,p,n,f=skin.ray_cast(V((x,side*95,z)),V((0,-side,0)))
                if hit:hits.append((side*p.y,p))
            if not hits:continue
            v=max(hits,key=lambda h:h[0])[1];height=v.z
            q=axis('Closeout / brake',parent=car)
            g=Parts()
            def p(dx,dy,dz):return V((x+dx,v.y+side*dy,height+dz))
            for j in (-1.,1.):
                g.rod(p(.0,.023,0),p(j*3.71,4.168,0),.71,F[2],thick=.921)
                g.rod(p(0,3.,0),p(j*3.48,4.53,j*1.41),.47,F[8],10)
                g.box(p(j*3.669,4.44,0),(1.72,1.92,3.04),w['Saffron'])
                g.box(p(j*3.669,5.49,0),(1.313,.27,2.61),F[0])
                g.box(p(j*3.669,5.67,0),(.53,.08,1.84),reveal)
            g.box(p(0,3.9,0),(6.34,1.73,2.39),F[0])
            g.box(p(0,4.836,0),(5.151,.38,1.18),steel)
            for k in range(10):
                g.box(p(-2+k*.456,5.19,0),(.261,.324,1.044),ochre if k%2 else D,(0.,-.368,0.))
            tool11(g,'Closeout / vacuum-free grips',q,27.6,31.2,.047)
            pos(q,(0,0,0),1+60*car['Seated'])
            pos(q,(0,side*6.,0),1+60*(car['Seated']+.84))
    # Traversing hot work at the top of the jacket.
    for side in (-1.,1.):
        for i in (3,5,7):
            car=shell9[side,i]
            skin=next(c for c in car.children if c.get('System')=='SKIN')
            x=sum(v[0] for v in skin.bound_box)/8.
            hit,p,_,_=skin.ray_cast(V((x,side*1.2,88.)),V((0,0,-1)))
            if hit:workarc11(car,p,(0,side*.3,1.),car['Seated']+.019,31.2,6.8,1.85,19)
shoulder11()
clamps11()
transit11()
