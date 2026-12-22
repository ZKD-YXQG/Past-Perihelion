"""The corridor that remained on board, built in cm. Execute through ColdStart.py.
All colliders are built on the tilted UE deck. Leave the central stretcher lane
and the turn toward the third berth open.
"""
import random
rng=random.Random(11446)
# Close-up grip for the two-pole isolator. Palm faces the handle, fingers are
# wrapped round a 55 mm insulated bar. Origin = the centre of the grip.
hand=Piece('RelayGrip',(6,-206,145))
def pad(a,b,r,m):
    a,b=V(a),V(b)
    d=(a-b).length*.5
    hand.d.lathe((a+b)*.5,b-a,[(-d-r*.71,r*.31),(-d,r*.92),(0,r),(d,r*.911),(d+r*.7,r*.365)],m,12)
pad((-2.79,5.69,-1.24),(3.35,5.97,-2.321),3.21,black)
hand.box((.73,8.67,-1.86),(8.31,2.42,6.22),metal,(.18,.087,0))
hand.box((.72,9.858,-1.56),(6.97,.64,4.61),paint,(.16,.087,0))
for i in range(3):
    hand.box((-1.82+i*1.08,10.24,-1.3),(.761,.32,2.42),orange,(.19,.097,0),True)
for j in range(4):
    x=-3.17+2.11*j
    z=[-.39,.096,.06,-.54][j]
    thickness=[1.167,1.202,1.153,1.04][j]
    a=(x,6.87,.41+z)
    b=(x-.39,3.43,3.171+z)
    c=(x-.46,.172,4.218+z)
    d=(x-.319,-2.814,3.18+z)
    e=(x,-3.93,.734+z)
    pad(a,b,thickness*1.24,metal)
    pad(b,c,thickness,black);pad(c,d,thickness,metal);pad(d,e,thickness,black)
    pad((x,6.55,1.41+z),(x-.26,4.06,3.31+z),.907,paint)
    pad((x-.49,1.71,4.31+z),(x-.48,-.47,4.86+z),.719,paint)
    hand.d.ring(c,X,.96,.33,1.57,metal,10)
pad((3.72,6.79,-3.5),(5.58,3.02,-4.03),1.88,metal)
pad((5.58,3.02,-4.03),(4.08,.21,-4.01),1.52,paint)
pad((4.08,.21,-4.01),(1.4,-1.11,-4.03),1.25,black)
pad((1.85,6,-4.28),(5.92,11.1,-10.3),4.74,black)
wrist=V((6.71,11.61,-11.14));normal=V((.31,.56,-.79)).normalized()
hand.d.lathe(wrist,normal,[(-4,4.77),(0,5.947),(8.,6.93),(18,7.242),(39,8.94),(75,9.9)],metal,20)
for i,col in enumerate([black,paint,metal,orange,black]):
    hand.d.ring(wrist+normal*i*1.62,normal,7.02+i*.09,1.32,1.49,col,22)
for t in range(4):hand.d.ring(wrist+normal*(9+t*2.18),normal,7.21+.19*t,.814,.84,black,18)
hand.end(.39)

# Seven structural bays. The split side near the pressure ward is a walkable
# connection, not a texture. One coolant line slips out from a crushed bay.
hall=Piece('RelayHall',(0,0,0));B=hall.box
for i in range(8):
    x=1382+i*128
    B((x,0,242),(126,102,8),metal)
    B((x,0,238),(103,47,4.1),black)
    B((x,0,.97),(124,167,1.51),metal)
    for side in [-1,1]:
        B((x,side*45,238),(109,13,9),black)
        B((x,side*45,232.9),(88,4.18,1.9),led if i in (0,2,7) else heat if i==5 else metal,small=True)
        B((x,side*76,2.21),(114,2.913,1.49),orange if side==1 else blue,small=True)
        if side==1 and 1948<x<2325:continue
        y=side*113
        tilt=(rng.uniform(-.03,.03),0,0) if i!=4 else (side*.067,0,.006)
        B((x,y,136),(118,11.36,146),paint if i not in (3,4) else metal,tilt)
        B((x,y*.94,49),(116,16.34,32),metal)
        B((x,side*98,213),(119,21,56),metal,(side*.638,0,0))
        B((x,side*103,21),(116,18.1,25),black)
        B((x,side*92,22),(68,2.2,3),led if i%3==0 else orange,small=True)
        B((x+52,side*102,116),(9.33,11,214),metal,tilt)
        B((x+52,side*95,153),(4,3,71),black,small=True)
        B((x+52,side*92,171),(2.8,2.2,21.9),heat if i==4 else led,small=True)
        if not (side==1 and i==3):
            hall.d.rod((x-61,side*87,88),(x+61,side*87,88),2.504,metal,12)
            hall.d.rod((x+43,side*87,88),(x+43,side*108,83),2.3,black,10)
        if (i+side)%3==0:
            B((x-11,side*104,161),(73,9,41),metal)
            for j in range(10):B((x-39+j*6.13,side*98,163),(3.27,4,27.39),black,(0,-.31,0),True)
        elif side==-1 and i==1:
            font('Bay plate',(x,-105,151),'0 7',26,metal,(pi/2,0,pi),hall.base)
            font('Bay plate',(x,-104.8,125),'C R Y O    /    L I N K',5.65,metal,(pi/2,0,pi),hall.base)
        else:
            for j in range(3):B((x-37+j*11,side*106,156),(5.8,3.13,21),orange,(0,-.41,0),True)
        if side<0:
            for j in range(2):hall.d.rod((x-64,-84-j*7,214),(x+64,-84-j*7,214),3.23,metal,8)
    if i in (0,2,4,6):
        B((x-42,0,226),(14,209,14.43),metal)
        B((x-42,0,219),(6,86,2.39),black,small=True)
        for j in range(3):
            B((x+18+j*9,0,2.1),(3.46,49,.84),orange,(0,0,.18),True)
for j in range(5):
    q=[]
    for t in range(15):
        a=t/14
        q.append((1456+454*a,83+j*2.262-19*sin(a*pi),232-(57+j*6)*sin(a*pi)**1.51+1.1*cos(t)))
    hall.d.cable(q,1.546,black if j in (0,3) else orange if j==2 else metal,9)
for j in range(19):
    x=rng.uniform(1436,1951)
    B((x,-rng.uniform(69,99),rng.uniform(3,16)),(rng.uniform(26,85),rng.uniform(4,21),rng.uniform(3,7)),
      rng.choice((metal,black,paint)),(rng.uniform(-.71,.36),rng.uniform(-.49,.42),rng.uniform(-.16,.37)))
# Embedded spool, clutch and warning plate next to the lift.
B((1770,101,86),(96,39,148),metal)
B((1770,82,114),(92,23,76),black)
B((1770,69,141),(86,7,16),orange)
font('Winch plate',(1770,65.2,141),'0 7   /   H O I S T',6.781,black,parent=hall.base)
for side in (-1,1):
    B((1770+side*38,65,102),(10,23,57),paint)
    B((1770+side*35,49,98),(5,4,22),orange)
    hall.d.rod((1770+side*25,77,104),(1770+side*25,77,187),2.31,black)
    hall.d.rod((1770+side*25,77,187),(1887,side*86,222),2.31,metal)
for j in range(6):B((1743+j*10.65,76,53),(6,22,11),black,small=True)
B((1770,55,155),(67,4,3.1),heat,small=True)
B((2344,0,145),(6,181,144),metal)
for k in range(7):B((2336,0,93+12*k),(8,155,5),black,small=True)
hall.end(1.12)

spool=Piece('RelayDrum',(1770,61,103))
spool.d.rod((-32,0,0),(32,0,0),16.95,metal,20)
for j in range(15):spool.d.ring((-29+j*4.16,0,0),X,18.68,2.43,3.73,black,18)
for sign in [-1,1]:spool.d.rod((sign*28,0,0),(sign*32,0,0),22,orange,32)
for j in range(8):
    t=pi*j/4
    spool.d.rod((-31,19*sin(t),19*cos(t)),(31,19*sin(t),19*cos(t)),1.17,metal if j%2 else orange)
spool.end()
panel=Piece('RelayCrush',(1890,0,120))
B=panel.box
B((0,0,0),(24,224,236),black)
for i in range(-4,5):
    z=rng.uniform(-6,6)
    B((-11,i*24,z),(11,22.8,219),metal if i%3 else paint,(.007,i*.028,.003))
    B((-22,i*24,32+z),(12,21,11),orange,(0,.07*i,0))
    for sgn in (-1,1):B((-29,i*23,sgn*89+z),(9,14,12),black)
for sgn in (-1,1):
    panel.d.rod((-21,-99,sgn*79),(-48,-11,sgn*11),9,metal,thick=11)
    panel.d.rod((-48,-11,sgn*11),(-27,104,-sgn*84),9,metal,thick=11)
    panel.d.rod((-28,sgn*77,62),(-28,sgn*77,117),4,black)
    B((-24,sgn*77,63),(24,29,22),orange)
B((-48,0,2),(14,54,43),metal)
B((-55,0,2),(6,46,28),black)
font('Lift marker',(-59,0,1),'07',18,paint,(pi/2,0,-pi/2),panel.base)
panel.end(.886)
