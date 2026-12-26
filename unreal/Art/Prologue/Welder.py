"""Vacuum electron-beam welding of the vector 03 jacket, gimbal and feed reel."""
s.view_settings.exposure=.28
motor=pods[2]
bench=axis('Arclight • six axis tracking collar',(-212.91,-39.3,9.7),motor)
Q=Parts()
ink=material('Drive bay ink',(.72,.73,.69),0,.44,.036)
foil=alloy('Copper liner',(.623,.227,.062),.83,.197,1.94,.002)
for x,r,z in [(-5.1,18.04,.36),(-4.11,18.095,.29),(-2.18,18.13,.53),(-.18,18.019,.32),(.18,18.019,.32),(3.016,18.13,.47),(4.14,18.49,.98)]:
    Q.ring((x,0,0),X,r,.92,z,foil if abs(x)<1 else steel,152)
for i in range(94):
    a=tau*i/94.
    def radial(x,r,theta=a):return (x,-r*cos(theta),-r*sin(theta))
    if i%2==1:
        for i0 in [-3.5,1.58]:
            Q.box(radial(i0,17.72),(1.7,.42,1.),D,(a,0,0))
            Q.box(radial(i0,17.99),(1.4,.15,.776),steel if i%5 else ochre,(a,0,0))
            for j in range(4):
                Q.box(radial(i0-.57+j*.37,18.086),(.126,.06,.648),D,(a,0,0))
    for k in [-4.14,-1.03,1.03,4.12]:
        Q.rod(radial(k,17.18),radial(k,18.16),.102,ebony,6)
        Q.rod(radial(k,18.147),radial(k,18.26),.074,steel,10)
    if i%3==0:
        Q.box(radial(-1.6,17.81),(.29,.41,.727),steel,(a,0,0))
        Q.box(radial(-1.6,18.036),(.13,.091,.416),bay if i%6 else led,(a,0,0))
    for x in [-7.,5.,8.8]:
        r=18.16 if x<0 else 19.86
        Q.box(radial(x,r),(2.06,.43,1.081),D,(a,0,0))
        Q.box(radial(x,r+.24),(1.89,.16,.94),H if i%12 else ochre,(a,0,0))
        if i%3==0:
            Q.rod(radial(x-.5,r+.44),radial(x+.52,r+.44),.229,steel,12)
            Q.box(radial(x,r+.67),(.73,.082,.078),bay if i%9 else reveal,(a,0,0))
Q.put('Socket • insulator • EBM feed',bench,.023,1)

frame=axis('Synchronous drive',parent=bench)
def angle(t):return .357-.712*smooth((t-.034)/.886)
kcurve(frame,'rotation_euler',lambda t:(angle(t),0,0),90)
for engraved,a in enumerate([-.235,.0,.235]):
    font('Laser mark',(-3.45,-18.25*cos(a),-18.25*sin(a)),['EB   /   03','A   172','+  0.04'][engraved],.227,ink,(pi*.5+a,0,0),bench)
rig=axis('Welding head • trolley',(0,-18.14,0),frame)
A=Parts();L=Parts()
A.box((4.29,-.89,0),(2.56,1.36,3.36),D)
A.box((4.3,-1.62,0),(2.43,.39,3.11),ochre)
A.box((4.28,-1.845,0),(1.72,.12,1.63),ebony)
A.box((4.28,-1.95,0),(1.52,.14,1.42),chalk)
font('Kepler tools',(4.28,-2.042,0),'34',1.11,ebony,parent=rig)
for t in [-1,1]:
    A.lathe((4.29,-.78,1.51*t),X,[(-1.37,.421),(1.37,.421)],ebony,32)
    A.ring((2.85,-.78,1.51*t),X,.361,.214,.12,steel,30)
    A.box((4.32,-1.88,1.29*t),(1.41,.099,.07),reveal)
    for k in range(5):
        A.rod((3.65+k*.31,-2.04,1.013*t),(3.65+k*.31,-1.71,1.013*t),.058,steel,6)
A.put('Drive • EB-34',rig,.044,2)
shoulder=axis('Torch pitch',(4.32,-2.26,-.04),rig)
elbow=axis('Torch extension',(-2.017,-2.127,0),shoulder)
wrist=axis('Torch release',(-2.28,2.06,0),elbow)
def rot(t):return smooth((.153-t)/.153)+smooth((t-.827)/.167)
for node,a in [(shoulder,.241),(elbow,.44),(wrist,-.681)]:
    kcurve(node,'rotation_euler',lambda t:(0.,0.,rot(t)*a),42)
for node,end in [(shoulder,elbow),(elbow,wrist),(wrist,None)]:
    B=Parts()
    B.lathe((0,0,0),Z,[(-.634,.464),(-.52,.591),(.51,.591),(.623,.462)],Night,32)
    for sign in (-1.,1.):
        B.ring((0,0,.61*sign),Z,.454,.153,.207,steel,32)
        B.ring((0,0,.707*sign),Z,.321,.032,.014,bay,32)
        for u in range(12):
            a=tau*u/12
            B.rod((.384*cos(a),.384*sin(a),.55*sign),(.384*cos(a),.384*sin(a),.737*sign),.041,ebony,6)
        if end:
            L=end.location;U=V((-L.y,L.x,0)).normalized()
            B.rod((0,0,.345*sign),L+V((0,0,.345*sign)),.411,chalk,thick=.37)
            B.rod(U*.41+V((0,0,.45*sign)),L+U*.41+V((0,0,.45*sign)),.107,steel,16)
            B.rod(U*.41+V((0,0,.45*sign)),L*.62+U*.41+V((0,0,.45*sign)),.149,ochre,16)
            B.rod(L*.25-V((0,0,.52*sign)),L*.77-V((0,0,.52*sign)),.055,ebony,10)
            for j in range(5):
                B.box(L*(.344+.079*j)+V((0,0,.533*sign)),(.079,.08,.109),red if j==0 else D,(0,0,.44))
            B.cable([U*.67,U*.71+.5*L,U*.67+L],.071,ebony)
    if not end:
        B.lathe((0,0,0),Y,[(0.,.311),(.718,.311),(.891,.44),(1.41,.406),(1.56,.24),(1.93,.112)],foil,42)
        for i in range(7):B.ring((0,.672+i*.124,0),Y,.481,.241,.066,steel if i%3 else D,32)
        B.box((0,.61,-.46),(.42,.52,.376),ochre)
        B.rod((0,.7,-.46),(0,1.46,-.33),.106,steel)
    B.put('Servomotor • service and gas assist',node,.023)
tip=(0,-.187,0)
flash=light('Arc',tip,None,(.165,.48,1.),716.,.391,'POINT',parent=rig)
def on(t):return smooth((t-.132)/.025)*(1.-smooth((t-.811)/.018))
fade(flash.data,lambda t:on(t)*rng.uniform(633.,2817.),n=140)
ball=sphere('Melt pool',tip,.166,actinic,rig,24)
kcurve(ball,'scale',lambda t:V((1.,.83,1.35))*on(t)*rng.uniform(.18,.37),100)
# Zero-g droplets coast; each trajectory cools to black after a few tenths of a second.
ember=sphere('Tungsten droplet',tip,0,spark,rig,8)
for i in range(986):
    t=rng.uniform(.138,.819)
    vec=V((rng.gauss(-1.05,1.74),-rng.uniform(.1,1.41),rng.gauss(-.1,1.74))).normalized()
    dist=rng.uniform(.81,4.76)*(2.44 if i%6==0 else 1.)
    duration=dist/rng.uniform(6.,25.)
    o=clone(ember,tip,rig);o.rotation_euler=vec.to_track_quat('Z','Y').to_euler()
    f=1+t*N;df=duration*fps
    pos(o,tip,f);pos(o,V(tip)+vec*dist,f+df)
    w=rng.uniform(.011,.032)
    for d,g in [(0,0),(.089,1.),(.39,.843),(1.,0.)]:
        kv(o,'scale',(w*g,w*g,w*10.67*g),f+df*d)
light('Inspector',(-220,-74,17),(-213,-55,11),(.904,.815,.721),1851.,6.,height=2.7)
light('Directional',(-206,-75,19),(-213,-54,12),(.363,.67,1.),3501.,4.,height=1.4)
camera(lambda t:((-233+12.4*t,-87+8.*t,-4.+22.3*t),(-211.1+.12*t,-58.1,2.9+13.76*t),52.+6*t,13-22*t),aperture=3.2)
