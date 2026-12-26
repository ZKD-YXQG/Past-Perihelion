"""Tether and lock. The native scene animates the locking sleeve and
coupling boom separately along their true axes, in centimetres."""
g=Parts()
# Two anchoring ice screws and their toothed shoes; the post folds at the collar.
for side in [-1,1]:
    for i in [-1,1]:
        x,y=56*side,i*27
        g.rod((x,y,-22),(x,y,23),4.6,fe,12)
        g.ring((x,y,3),Z,10,4,5,inox,12)
        g.box((x,y,12),(24,19,13),blue)
        for k in range(6):g.box((x-10+k*4,y,4),(2.4,21,9),black,(.19,0,0))
        g.rod((x,y,21),(0,0,54),4.71,amber,8)
    g.box((57*side,1,46),(13,22,63),iv)
    for k in range(5):g.box((side*57,-10.4,27+k*7.4),(13,1.41,3.44),amber if k%2 else black,(0,.237*side,0))
    g.rod((58*side,1,66),(58*side,1,92),3.1,fe)
    g.ring((58*side,1,81),Z,7.2,3.7,8,amber,14)
    g.rod((58*side,1,86),(58*side,1,95),5.77,lit,14)
    g.ring((58*side,1,95),Z,6,5,3,inox,14)
g.box((0,0,15),(131,51,12),fe)
g.box((0,6,49),(95,34,55),blue)
for side in [-1,1]:
    x=37*side
    g.box((x,-14,49),(22,9,52),iv)
    for k in range(10):g.box((x,-19.1,32+k*3),(14,1.33,1.48),black,(.29,0,0))
    g.rod((x,-12,82),(x,-12,98),2,inox,8)
    g.cable([(x,8,47),(x+side*12,12,74),(x+side*5,7,94),(x-side*7,5,89),(side*8,0,81)],3.31,black,10)
    for i in [-1,1]:
        for k in [-1,1]:g.rod((x+7*i,-18,49+k*22),(x+7*i,-21,49+k*22),1,fe,6)
# Receiving socket at (0,-25,61). Local -Y faces the driver.
g.rod((0,7,61),(0,-24.7,61),23.6,fe,32)
for i,(r,w) in enumerate(((24,5),(19,.9),(17,3),(13,2),(11,2),(7,4),(3,2))):
    g.ring((0,-24-.73*i,61),Y,r,w,3.81,[amber,black,inox,lit,fe,black,lit][i],32)
for k in range(14):
    a=tau*k/14
    g.rod((21*cos(a),-24,61+21*sin(a)),(21*cos(a),-27.7,61+21*sin(a)),1.234,inox,6)
for j in [-1,1]:
    g.box((j*23,-13,86),(26,6,8.6),black)
    for k in range(7):g.box((j*(15+2.54*k),-16,86),(1.88,1.99,4.47),lit if j==1 or k<3 else amber)
write(g,'Dock',21)
g=Parts()
for slot in range(3):
    a=tau*slot/3
    for i in range(5):
        t=a+(i-2)*.243
        g.box((17.1*cos(t),0,17.1*sin(t)),(4,6,3.62),amber if i%2 else iv,(0,-t,0))
    g.box((21.7*cos(a),.64,21.7*sin(a)),(3.41,8.2,7.13),fe,(0,-a,0))
    g.box((22.9*cos(a),-3.81,22.9*sin(a)),(3.52,1.6,5.1),lit,(0,-a,0))
g.ring((0,0,0),Y,16.32,1.31,3.62,black,42)
write(g,'Lock',22)
g=Parts()
g.rod((0,0,0),(100,0,0),4.8,inox,18)
g.rod((0,0,0),(46,0,0),6.21,blue,18)
for i in range(9):
    x=3+i*5
    g.ring((x,0,0),X,7.11,1.44,2.21,black if i not in (1,8) else amber,18)
for j in [-1,1]:
    g.rod((3,6*j,0),(96,6*j,0),1.18,fe,9)
    g.rod((1,5*j,2.3),(38,5*j,2.3),1.26,lit,9)
for i,(rad,mat) in enumerate(((7.4,black),(8.1,amber),(9,fe),(8.31,lit),(7.22,black))):
    g.ring((87+i*3,0,0),X,rad,5,2.67,mat,18)
write(g,'Arm',23)
