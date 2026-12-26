"""Docking transponders, roll controls and engine service ways. Reused in UE and on film."""
def roll_control(g,F):
    plate,clad,navy,oxide,red,glass,black,lumen,metal,spall,caution,foil=F
    for side in [-1,1]:
        p=V((-201.8,64.3*side,15.90))
        d=V((-41.8,43.3*side,12.8)).normalized()
        x=d.orthogonal().normalized();y=d.cross(x)
        q=M((x,y,d)).transposed()
        def vec(a,b,r):return p+a*x+b*y+r*d
        g.lathe(p,d,[(-1.,7.46),(.64,7.46),(1.,7.07),(1.3,7.16),(2.18,6.79)],navy,48)
        for i in range(6):
            g.ring(vec(0,0,.037+.33*i),d,7.645-.109*i,.631,.158,metal if i%3 else oxide,48)
        g.ring(vec(0,0,2.19),d,6.82,1.49,.54,clad,64)
        g.ring(vec(0,0,2.466),d,6.192,.118,.087,caution,64)
        g.ring(vec(0,0,2.65),d,3.437,.491,.71,metal,48)
        g.ring(vec(0,0,2.86),d,2.73,.087,.096,lumen,48)
        g.lathe(vec(0,0,2.56),d,[(-.481,2.81),(.041,2.81),(.451,2.46),(.691,2.1)],black,64)
        for j in range(3):
            a=tau*j/3.
            hit=vec(1.194*cos(a),1.194*sin(a),3.33)
            g.ring(hit,d,.83,.164,.43,metal,18);g.ring(hit,d,.71,.07,.48,oxide,18)
            g.ring(hit,d,.54,.11,.17,black,18)
        for i in range(36):
            a=tau*i/36
            h=q@M.Rotation(a,3,'Z')
            g.box(vec(4.6*cos(a),4.6*sin(a),2.218),(1.79,.65,.633),metal if i%3 else oxide,h)
            g.rod(vec(5.72*cos(a),5.72*sin(a),2.44),vec(5.72*cos(a),5.72*sin(a),2.65),.148,black,6)
            if not i%3:
                g.box(vec(6.93*cos(a),6.93*sin(a),1.611),(1.819,.691,2.992),navy,h)
                g.box(vec(6.93*cos(a),6.93*sin(a),3.131),(1.148,.36,.13),red if i%4==0 else lumen,h)
            if i%3==1:
                for j in [-.065,.065]:
                    b=a+j
                    g.rod(vec(7.01*cos(b),7.01*sin(b),-18.31),vec(7.01*cos(b),7.01*sin(b),.36),.236,black,7)
                for j in range(13):
                    g.box(vec(7.396*cos(a),7.396*sin(a),-1.3-j*1.23),(.7,1.81,.356),plate if j%4 else metal,h)
    # A continuous set of access blinds and pipe chases on the dorsal pressure barrels.
    for i in range(11):
        x=-70.7+15.4*i
        for k in (-1,1):
            for j in range(5):
                y=(14.311+.329*j)*k
                g.rod((x-7.3,y,26.45),(x+7.3,y,26.45),.155,metal if j%2 else navy,8)
            for j in range(9):
                u=x-6.124+j*1.53
                g.box((u,16.3*k,26.52),(.156,4.31,.282),plate)
                g.box((u,17.71*k,26.82),(.648,.362,.46),navy)
                if j%4==0:g.box((u,17.71*k,27.1),(.419,.24,.114),lumen)
    return g
G7=roll_control(Parts(),F)
G7.put('Yawing manoeuvre group',ship,.032,1)
