"""External skin, radiator detail, sensors and exposed loom in Asteria's frame."""
stage='common'
name='13 ranging array and ablator'
# Tapered rows of ceramic protection on the leading face follow the five
# pressure profiles. Each plate has a separate base and dark joint.
def skin(x,X,W,w,H,h,Z,z,count):
    def plate(s,t):
        return V((x+(X-x)*s,((1-s)*W+s*w)*(.51*t),Z+(z-Z)*s+((1-s)*H+s*h)*.5))
    for i in range(count):
        u=(i+.027)/count;v=(i+.973)/count
        for j in range(8):
            a=(j-4+.025)*.14;b=a+.132
            q=[plate(u,a),plate(u,b),plate(v,b),plate(v,a)]
            join([p+V((0,0,2)) for p in q],[p+V((0,0,41)) for p in q],1 if (j+i)%9 else 8)
            if j in (0,7):
                beam(plate(u,(a+b)/2)+V((0,0,54)),plate(v,(a+b)/2)+V((0,0,54)),94,51,0,16)
    for side in (-1,1):
        for i in range(count):
            def flank(s,zeta):
                return V((x+(X-x)*s,side*((1-s)*W+s*w)*.501,Z+(z-Z)*s+((1-s)*H+s*h)*zeta))
            for n in range(3):
                a=(n-1.5)*.159;b=a+.147
                u=(i+.03)/count;v=(i+.97)/count
                q=[flank(u,a),flank(u,b),flank(v,b),flank(v,a)]
                join(q,[p+V((0,side*44,0)) for p in q],8 if n==1 else 1 if i!=1 else 2)
            beam(flank(u,.26),flank(v,.26),102,59,3 if i%4==0 else 6,11)
skin(18850,22200,8130,6200,5580,3850,45,-370,7)
skin(22200,24500,6200,3950,3850,2340,-370,-605,6)
skin(24500,25200,3950,2400,2340,1350,-605,-704,3)
# Vertical bridge viewports, ILS instrument rack and redundant scanning heads.
for s in (-1,1):
    for i in range(7):
        y=(262+274*i)*s
        box((18246,y,3076),(63,221,338),0,16,(0,.103,0))
        box((18286,y,3108),(23,169,158),11,9,(0,.103,0))
        box((18305,y,3121),(12,134,43),7,3,(0,.103,0))
    for i in range(3):
        x=19370+i*720
        box((x,s*1880,2471-i*329),(475,612,185),2,52,(0,.34,0))
        pipe((x+90,s*1880,2508-i*329),(x+342,s*1880,2447-i*329),127,0,16)
        pipe((x+341,s*1880,2448-i*329),(x+352,s*1880,2447-i*329),83,4 if i==1 else 11,16)
    for i in range(10):
        y=(110+i*108)*s
        box((25226,y,-695),(51,84,549 if i<7 else 303),2,11)
        if i in (2,3):box((25255,y,-695),(17,55,123),10,6)
for i in range(6):
    x=17340+i*74
    beam((x,-2190,3570),(x,-2387,3915-i*37),63,35,2,6)
    pipe((x,-2387,3915-i*37),(x+41,-2387,3915-i*37),19,4 if i in (0,5) else 8)
# Damage-sheared cargo skins and compression bands on the port quarters.
stage='wreck'
name='14 peeled ceramic plates'
r=rng.getstate()
for center in (-7360,-5100,-2630,4380,6630):
    z0=rng.uniform(-613,255)
    for i in range(10):
        z=z0+rng.uniform(-124,124)
        p=V((center+rng.uniform(-631,734),-4257,z))
        q=p+V((-rng.uniform(118,534),-rng.uniform(63,290),rng.uniform(-197,190)))
        beam(p,q,rng.uniform(8,34),rng.uniform(19,78),rng.choice([6,0,9,8]),4)
        if i%2==0:
            hull([p,q,p+V((126,-33,-68)),p+V((-13,35,37))],[(0,1,2),(0,3,1),(0,2,3),(1,3,2)],rng.choice((8,1,6)))
    for j in range(4):
        a=V((center-592,-4340,z0+440+j*53))
        b=V((center+620,-4200,z0-130+29*j))
        path([a.lerp(b,t/14)+V((0,-247*sin(t*pi/14),-(974+67*j)*sin(t*pi/14))) for t in range(15)],14+j*2,6 if j!=1 else 9)
for j in range(65):
    x=-13730+j*61
    a=V((x,-3642,1892+sin(j*.48)*135))
    b=a+V((rng.uniform(-423,112),rng.uniform(-880,-111),rng.uniform(234,806)))
    beam(a,b,rng.uniform(44,108),rng.uniform(19,77),rng.choice((6,2,8,9)),7)
rng.setstate(r)
