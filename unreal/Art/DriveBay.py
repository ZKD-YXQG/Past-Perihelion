"""Starboard coolant gallery. Assembly positions in the same pitched deck frame
as Asteria. UE owns the pressure doors, clearance hulls, lights and steam.
"""
kit('Works')
# Transfer link. Buckled ribs, insulated loops and a ceiling with braided hoses.
for i in range(7):
    y=460+i*125
    for s in (-1,1):
        x=798+s*117
        box((x,y,136),(15,21,282),0,5)
        box((x-s*8,y,103),(9,19,151),8,4)
        beam((x,y,216),(798+s*53,y,277),19,18,2,5)
        box((798+s*82,y,3),(5,101,5),10 if i in (0,2,5) else 3)
        box((x-s*8,y,185),(5,8,43),4 if i==4 else 7)
        if i==2 or i==5:box((798+s*95,y,229),(27,69,16),1,5,(0,-s*.56,0))
        box((798+s*44,y,259),(14,122,17),2,5)
    for x in (731,865):pipe((x,y-68,257),(x,y+62,257),6,3 if x==731 else 8)
    box((798,y,274),(221,11,19),0)
    if i%2==0:box((798,y,257),(74,12,5),10)
    for k in range(7):box((798,y-50+k*15,1.9),(128,7,2),0)
for j in range(5):
    cable((743+j*9,427,278),(766+j*9,1011,267),32+j*6,2.3,6 if j!=2 else 3)
for s in (-1,1):
    box((798+s*114,335,134),(18,29,262),2,6)
    box((798+s*107,317,131),(8,5,204),3)
    for i in range(5):box((798+s*112,314,44+i*47),(21,8,8),6)
box((798,339,264),(247,41,33),0,6)
digits((795,314,264),20,'05',10)
# Large structural ribs set every 3.3 m. Lights align with the alternating bays.
for j in range(13):
    x=-2720+j*325
    box((x,1897,494),(49,1317,42),8,16)
    for s in (-1,1):
        y=1900+s*623
        if not (s<0 and 604<x<986):
            box((x,y,250),(45,64,513),2,11)
            beam((x,y,323),(x,1900+s*438,490),38,52,1,9)
            box((x,y-s*34,303),(28,11,156),8,3)
            box((x,y-s*42,313),(11,7,97),10 if j in (1,3,9,10) else 7)
            box((x,y-s*27,73),(58,42,166),0,10)
        if j==12:continue
        box((x+162,1900+s*334,458),(309,56,61),2,9)
        box((x+162,1900+s*334,424),(292,39,11),0,4)
        for k in (-1,1):
            box((x+161+k*68,1900+s*334,416),(113,11,4),10 if s==1 else 7)
        for k in (-1,1):
            X=x+162+k*79
            box((X,1900+s*133,507),(151,211,18),6)
            for a in range(6):box((X,1900+s*133+(a-2.5)*31,498),(133,12,11),8)
    for y in (1580,2042):
        box((x,y,3),(302,7,4),3 if y<1680 else 2)
        for k in range(3):box((x-113+k*23,y+(20 if y<1680 else -20),3),(13,8,4),10 if y<1680 else 7)
for i in range(7):
    y=1340+i*42
    pipe((-2840,y,399-i*8),(-861,y,399-i*8),15,6 if i%2==1 else 3,10)
    pipe((-804,y,399-i*8),(1240,y,399-i*8),15,2 if i!=2 else 3,10)
    for x in (-2570,-1290,312,1083):
        pipe((x,y,399-i*8),(x+11,y,399-i*8),18,1,10)
# First pump and bypass valve bank. Copper-orange circuit to the rupture.
for x in (507,871,1162):
    tank(x,2391,-65,103,362,1 if x==871 else 2)
    for z in (38,212,241):
        pipe((x,2391,z),(x,2391,z+12),113,6)
    path([(x,2391,302),(x,2391,334),(x,2357,392),(x,2213,429)],18,3)
    for i in range(6):
        box((x-53+i*21,2288,73),(13,29,63),8,3)
    for s in (-1,1):beam((x+s*126,2391,72),(x+s*91,2391,241),22,15,0)
for i in range(4):
    z=125+i*30
    path([(-293,2396,z),(-266,2310,z),(33,2210,z),(492,2242,z),(662,2376,z)],10,3 if i!=1 else 8)
box((785,2204,72),(181,86,163),2,12)
box((785,2204,149),(196,104,38),1,9)
lcd(821,2149,149,79,38)
for i in range(5):box((767+i*17,2156,97),(11,13,32),3 if i else 4)
rim((733,2139,141),29,(0,1,0),7,6,3)
for i in range(5):
    pipe((733,2139,141),(733+28*cos(tau*i/5),2139,141+28*sin(tau*i/5)),2.3,3)
box((733,2139,142),(16,23,14),0,4)
# Robot bay: horizontal launch rack.
box((-363,1431,47),(311,145,98),8,13)
for i in range(2):
    y=1380+94*i
    box((-363,y,98),(309,16,21),0,4)
    box((-363,y,111),(273,5,4),7)
for i in range(7):
    x=-485+i*40
    box((x,1509,63),(23,8,24),3 if i in (1,5) else 6)
box((-362,1332,152),(304,26,146),2,8)
box((-368,1318,230),(294,37,8),10)
for j in range(6):box((-455+36*j,1355,151),(18,33,87),0,6,(0,.11,0))
lcd(-300,1524,86,84,32)
tank(-13,1351,-28,72,263,3)
# Restrained remnants of the guide rails for the damaged shutter.
for y in (1604,2051):
    box((-841,y,176),(96,66,352),6,17)
    box((-796,y,131),(19,58,241),2,5)
    for j in range(7):
        box((-788,y,42+j*27),(14,46,15),3 if j not in (1,4) else 4,2)
    beam((-615,y,3),(-822,y,179),34,28,8,5)
    box((-831,y,335),(202,79,57),1,15)
    for j in range(4):
        pipe((-746,y,365+j*19),(-935,y,365+j*19),7,2)
# Dedicated travelling coupling behind the shutter.
box((-1344,2125,42),(153,105,89),0,12)
for x in (-1374,-1344,-1314):
    box((x,2068,58),(18,14,25),4 if x==-1344 else 3,4)
    path([(x,2125,84),(x,2240,113),(x,2334,99),(x,2411,24)],9,6)
for s in (-1,1):
    box((-1344+s*59,2110,109),(14,52,82),1,4)
digits((-1344,2068,23),23,'03',7)
# Chamber. A parallel feed of resonator bottles and a large caged flywheel.
pipe((-2730,2301,230),(-1565,2301,230),191,2,32)
for i in range(6):
    x=-2690+i*208
    collar(x,2301,230,61,220,220,46,0,32)
    for k in range(12):
        angle=k*tau/12
        p=(x,2301+220*cos(angle),230+220*sin(angle))
        box(p,(32,22,58),8,5,(angle,0,0))
        if i<5:
            box((x+108,p[1],p[2]),(159,12,36),1 if i!=3 else 3,4,(angle,0,0))
            box((x+109,2301+201*cos(angle+.26),230+201*sin(angle+.26)),(159,13,17),7,1,(angle+.26,0,0))
    if i in (1,4):
        beam((x,2071,4),(x,2173,252),41,42,8,8)
for i in range(5):
    x=-2605+i*237
    tank(x,1381,-25,85,266,8 if i%2 else 2)
    box((x,1464,146),(50,22,31),1,3)
    beam((x,1465,223),(x,1593,341),26,28,0,5)
for i in range(4):
    cable((-1850-i*111,2048,485),(-2180-i*92,1691,438),144+20*i,7,6 if i!=1 else 9)
# The console faces towards the entering player (+X).
box((-2679,1810,97),(108,228,213),2,15)
box((-2624,1810,142),(7,185,84),6,4)
for j in range(19):
    y=1735+j*8
    h=19+12*sin(.89*j+.5)
    box((-2617,y,145+h/2),(5,4,h),7 if j<15 else 4)
    box((-2618,y,128),(3,4,9),10 if j>15 else 3)
for j in range(8):box((-2601,1740+20*j,81),(49,12,22),3 if j%3==1 else 8,4,(0,.38,0))
for side in (-1,1):box((-2592,1812+100*side,119),(31,13,173),1,5)
# Moving, crooked inner shutter. The intact motor holds just over a metre open.
kit('Bulk')
box((0,0,113),(43,374,212),8,9,(.052,0,0))
for i in range(9):
    y=(i-4)*39
    box((23,y,110+.063*y),(21,35,205),2 if i%3 else 6,6,(.03,.02,0))
    box((36,y,49+.063*y),(8,20,17),3 if i%2 else 1,3,(0,0,-.31))
beam((49,-173,166),(47,172,123),21,22,3)
for s in (-1,1):beam((-22,-180,121+63*s),(-42,180,119-42*s),14,21,0)

# Rotating flywheel at the exposed east bearing.
kit('Rotor')
pipe((-7,0,0),(11,0,0),167,6,32)
collar(24,0,0,18,176,176,14,8,32)
collar(27,0,0,16,77,77,8,3,24)
pipe((18,0,0),(49,0,0),38,2,16)
for j in range(19):
    a=tau*j/19
    def P(rad,da=0):return (21,rad*cos(a+da),rad*sin(a+da))
    beam(P(38),P(153,.22),18,11,8 if j%2 else 2,3)
    pipe(P(166),V(P(166))+V((18,0,0)),5,7 if j%3==1 else 1,7)
# A single rigid panel, instanced at each severable solar hinge.
kit('Sail')
box((0,0,0),(1662,1318,95),11,19)
for s in (-1,1):
    box((811*s,0,0),(54,1346,173),8,17)
    box((0,637*s,0),(1621,41,137),1,7)
    for j in range(5):box((0,236*(j-2),s*50),(1590,15,21),8)
    box((0,0,55*s),(29,1314,25),1)
    for x in (-613,-205,206,618):box((x,0,50*s),(9,1298,14),2)
    pipe((-814,626*s,0),(-686,626*s,0),51,3,8)
    pipe((696,626*s,0),(814,626*s,0),51,3,8)
