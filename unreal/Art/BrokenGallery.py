"""The fore half of gallery 07. A real 20-metre outdoor interior.
Executed from ColdStart.py. +Y is the exposed end, Z is deck-normal.
All subassemblies share the wreck's tilted reference frame.
"""
import random
rng=random.Random(730126)
# A separate root avoids superposing the site with the smaller cabin fixtures.
origin=V((-12400,-12250,0))
def section(name,offset=(0,0,0)):return Piece('Site'+name,origin+V(offset))
r=section('Severed')
B=r.box
# The deck is torn beyond frame 05. Rib ends, conduit, floor and hatch pockets
# keep the same colour codes as the pressurised gallery in Transit.py.
B((0,-8,-16),(496,2059,29),metal)
B((0,-16,333),(490,2014,37),metal)
B((0,-994,163),(493,41,361),black)
B((0,-965,158),(389,23,293),metal)
B((0,-950,141),(306,12,201),paint)
r.text(0,-942,164,'07',78,metal)
r.text(0,-942,105,'C R Y O    /    B A Y',14,metal)
for i in range(11):
    y=-900+180*i
    B((0,y,-3),(138,178.7,9),metal)
    B((0,y,309),(116,172,14.6),black)
    B((0,y,302),(74,109,5),metal)
    for side in (-1,1):
        k=side*210
        B((k*1.091,y,159),(39,180,323),black)
        B((k,y,153),(16,171,229),paint if i not in (5,7) else metal)
        B((side*124,y,-5),(106,177.6,12),metal)
        B((side*193,y,28),(36,172,56),metal)
        B((side*171,y,23),(15,153,11),black)
        B((side*74,y,.51),(4.4,174,1.08),orange if side==1 else blue,small=True)
        B((side*195,y,282),(22,172,93),metal,(0,-side*.742,0))
        B((side*105,y,306),(39,155,19),metal)
        B((side*103,y,296),(8,132,4),led if (i+side)%4==0 or i==8 else black,small=True)
        # Rail and two support brackets are entirely outside the walkable lane.
        if not (i==7 and side<0):
            r.d.rod((side*166,y-89,98),(side*166,y+89,98),3.43,metal,10)
            r.d.rod((side*166,y-58,98),(side*202,y-58,84),2.6,metal,8)
        for u in (-58,58):
            r.d.rod((side*190,y+u,223),(side*199,y+u,223),1.54,black,6)
        if not i%2:
            B((side*188,y-77,127),(26,17,253),metal)
            B((side*165,y-77,268),(23,15,98),paint,(0,-side*.68,0))
            B((side*72,y-77,296),(146,22,16),metal)
            B((side*180,y-68,118),(9,4,76),black,small=True)
            for j in range(3):B((side*180,y-65,129-j*12),(5,3,6),heat if i==8 else orange,small=True)
        if i%3==2:
            # Cassette covers and horizontal louvres.
            B((side*201,y,165),(12,129,106),metal)
            B((side*192,y,179),(7,105,66),black)
            for j in range(6):B((side*186,y,159+j*7.4),(8,83,2.91),metal,(0,.391,0),True)
            B((side*190,y,127),(9,92,3.77),orange,small=True)
        else:
            B((side*198,y,202),(8.4,99,5.6),blue,small=True)
            B((side*198,y,191),(8.4,99,2.2),metal,small=True)
    if i in (2,7,9):
        for side in (-1,1):
            for j in range(5):
                B((side*88,y+12*j,1.19),(14,5,.49),orange,(0,0,side*.53),True)
for side in (-1,1):
    # A transport shell sheared off the flank of the ship, several derailed skin plates.
    for i in range(6):
        y=-827+328*i
        B((side*253,y,151),(22,314,308),metal if i%3 else paint,(0,side*.028,rng.uniform(-.048,.048)))
        B((side*266,y,113),(11,296,26),orange)
        for j in range(6):
            B((side*270,y-97+j*39,213),(11,17,70),black,(.261,0,0),True)
        B((side*268,y-149,161),(38,29,364),metal)
        B((side*175,y-149,356),(195,27,21),black,(0,side*.11,0))
        B((side*101,y,351),(202,321,29),paint)
    for j in range(5):
        h=j*8.23+214
        r.d.rod((side*281,-963,h),(side*281,942,h),3.61,black if j!=2 else orange,10)
    for j in range(3):
        a=side*(67+j*9.91)
        r.d.rod((a,-976,304),(a,889,304),4.5,metal if j else orange,10)
        r.d.cable([(a,889,304),(a+side*4,933,300),(a+side*15,984,274),
            (a+side*28,1020,259-j*8.4),(a+side*33,1054,226-j*13.7)],3.21,metal if j else orange,10)
    for i in range(10):
        B((side*(225+i*5),990+rng.uniform(-21,43),i*32.8),(57,114,21),metal if i%2 else paint,
          (rng.uniform(-.32,.36),rng.uniform(-.3,.27),rng.uniform(-.38,.31)))
    # Torn jambs still carry both work lights, one lamp has failed.
    B((side*189,988,137),(32,77,284),black,(0,side*.071,0))
    B((side*183,1021,139),(19,11,217),metal,(0,side*.071,0))
    B((side*185,1029,161),(5.89,6,147),led if side==1 else orange,(0,side*.071,0))
    B((side*183,1025,63),(14,12,25),orange)
    B((side*127,987,285),(28,75,154),metal,(0,-side*.961,0))
    for j in range(4):
        B((side*(141+j*27),1005+rng.uniform(-11,43),344+rng.uniform(-14,14)),(22,88,39),paint if j%2 else black,
            (.19*j,-side*.34,rng.uniform(-.54,.55)))
B((0,1001,314),(238,43,63),metal,(0,.043,0))
B((0,1027,316),(187,12,39),black)
r.text(0,1034,315,'0 7   /   C R Y O',18.6,paint)
B((0,1033,291),(125,6,3),heat,small=True)
# Damaged lift rails, ice anchors, hydraulic dogs. Lowest solid edge leaves 98 cm.
for k in (-1,1):
    B((k*165,90,145),(92,72,299),black)
    B((k*152,132,141),(49,24,276),metal)
    B((k*153,145,155),(26,5,162),orange)
    B((k*146,147,83),(43,13,73),black)
    r.ring(k*146,156,83,15.7,2.7,7,orange)
    r.rod(k*146,161,83,9.41,8,metal,10)
    for j in range(9):B((k*109,134,39+j*27),(11,5,7),metal,small=True)
    for j in range(2):r.d.rod((k*(119+j*9),110,13),(k*(119+j*9),110,271),3.2,metal,10)
B((0,86,284),(297,101,71),metal)
B((0,147,261),(203,37,19),black)
B((0,167,261),(154,6,7),heat,small=True)
# Local emergency winch, reachable only from the protected side of the shutter.
B((-146,-261,53),(82,127,101),black)
B((-146,-223,79),(76,64,37),orange)
r.rod(-134,-188,75,26.2,13.5,metal,24)
r.ring(-134,-179,75,19.2,5,8,blue,24)
r.rod(-134,-172,75,7,9,led,8)
B((-146,-257,91),(62,64,19),metal)
B((0,-832,36),(142,85,71),metal)
B((0,-832,75),(146,87,12),paint)
B((0,-783,42),(114,13,42),black)
r.text(0,-775,41,'T H E R M A L',9.63)
r.end(1.12)

# Torn hull and drifts use broad triangles, small scallops and different angles
# on the two sides. No snow in the centre of the maintained walking lane.
ice=section('SeveredBanks')
def bank(points,depth,m):
    c=sum((V(p) for p in points),V((0,0,0)))/len(points)
    n=len(points)
    pts=points+[tuple(c+V((0,0,depth)))]
    faces=[(j,(j+1)%n,n) for j in range(n)]
    ice.d.geo(pts,faces,m)
for side in (-1,1):
    for i in range(21):
        x,y=side*rng.uniform(287,417),rng.uniform(-1120,1015)
        a,b=rng.uniform(67,199),rng.uniform(183,426)
        points=[(x+a*cos(j*tau/9)*rng.uniform(.81,1.08),y+b*sin(j*tau/9),rng.uniform(-76,-16)) for j in range(9)]
        bank(points,rng.uniform(112,386),glass)
    for i in range(26):
        x,y=side*rng.uniform(314,711),rng.uniform(-1213,1245)
        ice.box((x,y,rng.uniform(-11,37)),(rng.uniform(61,201),rng.uniform(57,211),rng.uniform(11,59)),
            rng.choice((metal,black,paint,orange)),(rng.uniform(-.84,.84),rng.uniform(-1.13,1.13),rng.uniform(0,3)))
    for i in range(16):
        x,y=side*rng.uniform(139,181),rng.uniform(-802,979)
        ice.box((x,y,18),(rng.uniform(17,55),rng.uniform(34,91),rng.uniform(16,41)),rng.choice((black,glass,metal)),(.41,rng.uniform(-1,1),rng.uniform(-.9,.81)))
    for i in range(10):
        x,y=side*rng.uniform(137,213),rng.uniform(817,1348)
        bank([(x+53*cos(j*tau/8),y+151*sin(j*tau/8),-21) for j in range(8)],rng.uniform(31,82),glass)
    for i in range(14):
        x=side*rng.uniform(104,218)
        ice.d.lathe((x,rng.uniform(823,1053),272),Z,[(-rng.uniform(29,139),.61),(0,rng.uniform(2.6,9.21))],glass,7)
for i in range(8):
    x,y=rng.uniform(-118,118),rng.uniform(-985,832)
    bank([(x+169*cos(j*tau/8),y+268*sin(j*tau/8),325) for j in range(8)],rng.uniform(57,143),glass)
ice.end(1.71)
slide=section('ShearedLift',(0,97,173))
slide.box((0,0,0),(227,31,144),black,(0,-.023,0))
for k in range(-3,4):
    slide.box((k*31,16,1+k*1.3),(29.5,12,136),metal if k%2 else paint,(0,-.035,0))
    slide.box((k*31,21,38+k*1.3),(30.9,3.5,14),orange,(0,-.035,0))
    for sign in [-1,1]:
        slide.d.rod((k*31,sign*22,22),(k*31,sign*25,22),2.89,black,6)
slide.box((0,23,-34),(218,8,39),black)
slide.text(0,27.45,-34,'0 7     /     L I F T',16,paint)
for side in (-1,1):
    slide.box((side*51,31,0),(117,9,10),metal,(0,side*.384,0))
    slide.box((side*104,27,-12),(15,9,91),orange)
slide.end(.83)
sleeve=section('ColdCarrier',(0,-827,83))
sleeve.box((0,0,28),(108,64,55),black)
sleeve.box((0,4,29),(101,63,52),orange)
sleeve.box((0,5,51),(102,62,7),paint)
sleeve.box((0,38,29),(62,7,39),metal)
sleeve.text(0,42,31,'0 5',17,paint)
for k in (-1,1):
    sleeve.box((k*39,1,28),(9,81,59),metal)
    sleeve.box((k*39,43,27),(6,4,11),led)
    sleeve.box((k*22,2,63),(4,6,19),metal)
sleeve.d.rod((-24,2,71),(24,2,71),3.4,metal,16)
sleeve.end(.92)
