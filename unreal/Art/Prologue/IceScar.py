"""Split the berm along the advancing stress front. Time is independent
of the observer. The first fracture starts at the measured support vertex.
"""
def fault8():
    cold=shot=='hush'
    rr=random.Random(24481)
    ink=material('Blue fracture • shadow',(.019,.047,.066),.08,.431)
    wall=material('Conchoidal ice',(.127,.243,.292),.088,.287,coat=.224)
    glaze=material('Rime cap',(.618,.742,.796),.012,.53)
    origin=V(survey['surface'][0][1:4])
    def crack(p,theta,length,width,start,depth=0):
        a=p.x;b=p.y
        count=int(length/1.94)
        line=[]
        steer=0.
        for j in range(count+1):
            steer=.63*steer+.329*rr.uniform(-1.,1.)
            angle=theta+steer+rr.uniform(-.352,.352)
            a+=1.94*cos(angle);b+=1.94*sin(angle)
            w=width*rr.uniform(.71,1.28)*(1.-.861*j/count)
            line.append((a,b,w,theta+steer))
        x,y,w,angles=np.array(line).T
        cols=[]
        for lateral,lift in [(-1.29,-.17),(-.761,.397),(-.463,.077),(.493,.091),(.79,.529),(1.319,-.28)]:
            vx=x-lateral*w*np.sin(angles)
            vy=y+lateral*w*np.cos(angles)
            z=ground(vx,vy)+.136+w*lift
            cols.append([V(t) for t in zip(vx,vy,z)])
        for j in range(0,count,7):
            q=Parts()
            for k in range(j,min(count,j+7)):
                for row,color in enumerate((glaze,wall,ink,wall,glaze)):
                    c,d=cols[row:row+2]
                    q.geo([c[k],c[k+1],d[k+1],d[k]],[(0,1,2),(0,2,3)],color)
            ob8=q.put('Glacial stress / shear')
            if not cold:
                when=start+1.94*j/286.
                pos(ob8,(0,0,-width*.99-2.61),event7(when))
                pos(ob8,(0,0,.03),event7(when+.047))
                pos(ob8,(0,0,0),event7(when+.161))
        if depth==0 and count>15:
            for i in range(2):
                k=int(count*(.29+.314*i))
                point=cols[2][k]
                crack(point,theta+rr.choice([-1,1])*rr.uniform(.39,.96),length*rr.uniform(.21,.48),width*.446,
                      start+1.94*k/286.,1)
    for angle,reach,width in [(-1.94,137,2.27),(-1.53,163,1.171),(-.75,98,2.255),(-.37,109.,1.4),(-2.53,129,1.48)]:
        crack(origin,angle,reach,width,GROUND_CUT)
    for j in range(8):
        p=V((81.+rr.uniform(-139.,71.),rr.uniform(-3.,5.),0))
        t0=GROUND_CUT+rr.uniform(.43,2.83)
        crack(p,-pi*.5+rr.uniform(-.94,.96),rr.uniform(47.,119.),rr.uniform(.4,1.26),t0)
    # The nearer lip lifts under compression, independently of the distant
    # volume. Give each displaced plate a bright granular cap and dark wall.
    for j in range(98):
        x=rr.uniform(-97.,197.)
        y=rr.uniform(-14.2,1.4)
        z=float(ground(x,y))
        h=rr.uniform(1.1,4.8)
        w=rr.uniform(1.43,6.42)
        az=rr.uniform(-.94,.81)
        h*=.531+.491*exp(-((x-57.)/83.)**2)
        q=Parts()
        corners=rr.randint(4,7)
        base=[]
        for k in range(corners):
            angle=tau*(k+rr.uniform(-.226,.214))/corners
            base.append(V((w*cos(angle),.69*w*sin(angle),-.911*h)))
        shoulder=[V((v.x*.86,v.y*.91,h*(.7+.31*v.y/w)+rr.uniform(-.214,.214))) for v in base]
        cap=[v+V((.128,.076,.057*h)) for v in shoulder]
        for k in range(corners):
            q.geo([base[k-1],base[k],shoulder[k],shoulder[k-1]],[(0,1,2),(0,2,3)],wall if k%3 else ink)
            q.geo([shoulder[k-1],shoulder[k],cap[k],cap[k-1]],[(0,1,2),(0,2,3)],glaze)
        q.geo([V((0.,0.,h))]+cap,[(0,k+1,(k+1)%corners+1) for k in range(corners)],glaze)
        block=q.put('Overthrust / tilted slab')
        rot=(rr.uniform(.126,.549),rr.uniform(-.441,.524),az)
        block.location=(x,y,z-.27*h);block.rotation_euler=rot
        if not cold:
            start=GROUND_CUT+.144+abs(x-65.)*.0093+rr.uniform(.0,.716)
            for a,dz,scale in [(0,-h*1.9-3.,0.),(.076,-h*.283,.579),(.231,.472*h,1.186),(.558,-.27*h,1.)]:
                f=event7(start+a);pos(block,(x,y,z+dz),f)
                kv(block,'rotation_euler',V(rot)*scale,f)
    # Blast grains and a few hot fragments at the first rupture of the crust.
    if not cold:
        hot=material('Rail sparks',(1.,.392,.044),.04,.37,8.72)
        hot.cycles.emission_sampling='NONE'
        for k in range(63):
            delay=.082+rr.random()**1.61*1.162
            t=GROUND_CUT+delay
            x=68.+min(delay,1.)*38.7+rr.gauss(0.,8.27)
            y=3.91+rr.gauss(0.,3.19)
            z=float(ground(x,y))
            pos0=V((x,y,z))
            speed=V((rr.uniform(-42.,75.),-rr.uniform(39.,88.),rr.uniform(12.,55.)))
            duration=rr.uniform(.416,1.741)
            q=Parts()
            for j in range(41):
                u=V((rr.gauss(0,2.51),rr.gauss(0,1.19),rr.gauss(0,1.67)))
                span=rr.uniform(.112,1.193)
                q.rod(u,u+speed.normalized()*span,rr.uniform(.037,.178),glaze if k%14 else hot,4)
            obj=q.put('Rime lift')
            obj.visible_shadow=False
            for a in (0.,.063,.171,.293,.484,.68,.851,1.):
                age=duration*a;f=event7(t+age)
                pos(obj,pos0+speed*(1.-exp(-age*.89))/.89+V((0.,0.,-5.97*age*age)),f)
                kv(obj,'scale',(max(.00012,sin(pi*a)**.441),)*3,f)
fault8()
