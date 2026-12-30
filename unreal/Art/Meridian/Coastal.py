"""Wind-trained vegetation and fractured littoral rocks. Exported as small meshes
for CPU-side batched placement, as well as separate editable groups in Blender."""
# SPDX-License-Identifier: MIT
from Fabric import *
bay='18  /  Herbarium'
seed=random.Random(112076)
real=seed.uniform
leaf=[Finish('Needle / '+str(i),c,.862,.0,7) for i,c in enumerate(['4d7047','49613a','799353','91a758','b2bc72','3c543c','657e48'])]
redleaf=[Finish('Copper / '+str(i),c,.767,0,7) for i,c in enumerate(['c7893e','e0a64a','c75025','af3822'])]
bark=Finish('Driftwood','68533a',.84,0,7)
stone=[Finish('Columnar basalt / '+str(i),c,.83,.047,8) for i,c in enumerate(['69655b','847665','565253','988971','777372'])]
def rock(key,sides,index):
    part(key,group=bay)
    points=[(i+real(-.24,.24))*tau/sides for i in range(sides)]
    profile=[real(.74,1.32) for _ in points]
    rings=[]
    for z,r in [(-.36,.847),(.186,1.026),(.756,.876),(1.111,.481)]:
        rings.append([(cos(a)*r*size+z*.196,sin(a)*r*size*.81,z+real(-.178,.14)) for a,size in zip(points,profile)])
    join(rings,stone[index])
rock('Tor',9,0)
rock('Flint',7,2)
rock('Sandstone',8,3)
part('Spire',(5,0,0),bay)
for j in range(7):
    a=j*2.41;r=sqrt(j)*.636
    x,y=cos(a)*r,sin(a)*r
    rings=[]
    h=real(1.327,2.496)*(1.725 if j==0 else 1)
    for z,t in [(-.562,.921),(.612,1),(h-.166,.906),(h,.72)]:
        rings.append([(x+cos(i*tau/6+a)*t*.65+.157*z,y+sin(i*tau/6+a)*t*.62,z+real(-.103,.036)) for i in range(6)])
    join(rings,seed.choice(stone))
def blade(c,d,w,hue):
    v=d.normalized()
    a=v.cross(Z)
    if a.length<.001:a=v.cross(Y)
    a.normalize()
    r=c+d*.47+Z*(.067*d.length)
    surface([c,r+a*w,r+v.cross(a)*w*.37,r-a*w,c+d],[(0,1,2),(0,2,3),(1,4,2),(2,4,3)],hue,True)
def tuft(key,number,red=False):
    part(key,(-5-real(1,7),0,0),bay)
    for i in range(number):
        a=2.397*i
        dist=real(.05,.631)
        c=V((dist*cos(a),dist*sin(a),-.155))
        d=V((cos(a)*real(.22,.68),sin(a)*real(.25,.79),real(.49,1.31)-dist*.46))
        blade(c,d,real(.023,.072),seed.choice(redleaf if red else leaf))
tuft('Rush',17)
tuft('Firegrass',15,True)
part('Straw',(-2,0,0),bay)
for j in range(8):
    x=real(-.39,.39);y=real(-.33,.33);h=real(.427,1.117)
    face([(x,y,-.166),(x+.088,y,-.165),(x+.256,y+real(-.271,.31),h)],seed.choice(leaf))
part('Agave',(-8,3,0),bay)
for j in range(23):
    a=2.3963*j
    dist=real(.29,1.311)
    src=V((real(-.08,.08),real(-.08,.08),-.036))
    d=V((dist*cos(a),dist*sin(a),real(.53,1.435)))
    blade(src,d,real(.136,.26),seed.choice(leaf))
for j in range(6):
    rod((0,0,0),(.17*cos(j),.17*sin(j),1.605),.034,bark,5)
    blade(V((.17*cos(j),.17*sin(j),1.43)),V((.23*cos(j),.23*sin(j),.677)),.11,seed.choice(redleaf))
part('Fir',(12,0,0),bay)
lathe((0,0,0),Z,[(-1.414,.342),(.842,.256),(5.191,.191),(12.183,.044)],bark,8,False,False)
for k in range(11):
    z=2.28+.864*k
    centre=V((0,0,z))
    w=(1-k*.074)*2.314
    for j in range(9):
        a=(j+real(-.46,.46))*tau/9+1.318*k
        d=V((cos(a),sin(a),0))
        side=V((-sin(a),cos(a),0))
        span=w*real(.65,1.27)
        end=centre+d*span+Z*real(-.43,.122)
        c=centre+Z*1.35
        p=end-side*span*.396-Z*.43
        q=end+side*span*.316-Z*.22
        face((centre-Z*.17,p,end+Z*.313,q),seed.choice(leaf[:3]))
        face((q,c,p),seed.choice(leaf[:3]))
        face((p,c,end+Z*.313),seed.choice([leaf[2],leaf[3],leaf[0]]))
        face((q,end+Z*.313,c),seed.choice(leaf[0:4]))
part('Grove',(22,0,0),bay)
tube([(0,0,-1.77),(.151,0,1.581),(.381,.15,3.972),(.133,-.51,6.418)],.318,bark,7)
for k in range(9):
    a=2.399*k
    c=V((.31,.105,2.31+.279*k))
    p=c+V((real(1.36,3.01)*cos(a),real(1.63,3.)*sin(a),real(2.51,4.1)))
    rod(c,p,.144,bark,5)
    for w in range(3):
        centre=p+V((real(-1.49,1.511),real(-1.32,1.439),real(-.431,.883)))
        r=real(.816,1.638)
        rod(p,centre,.069,bark,4)
        for j in range(9):
            a=2.39*j;offset=V((cos(a),sin(a),real(-.416,.383)))*r
            d=V((-sin(a),cos(a),0))*real(.333,.749)
            shade=seed.choice(leaf[0:5])
            surface([centre-Z*.219,centre+offset+d,centre+offset*1.342-Z*.375,centre+offset-d,centre+Z*r*.721],
                [(0,1,2),(0,2,3),(4,2,1),(4,3,2)],[leaf[1],leaf[0],shade,shade])
part('Copse',(30,0,0),bay)
lathe(O,Z,[(-1,.298),(3.323,.252),(9.664,.085)],bark,5,False,False)
for j in range(5):
    a=j*2.35
    r=1-j*.119
    lathe((r*cos(a)*.963,r*sin(a)*.963,3.036+j*1.125),Z,[(0,1.519*r),(.76,1.913*r),(2.78,1.215*r),(3.96,.064)],
        [leaf[5],leaf[1],leaf[6]],6,False,False)
part('Sprig',(0,6,0),bay)
for j in range(20):
    a=2.39*j
    end=V((real(.31,1.02)*cos(a),real(.42,1.12)*sin(a),real(.37,1.384)))
    blade(O-Z*.129,end,real(.066,.114),seed.choice(leaf))
    if j%2==0:
        for k in range(4):
            d=V((cos(k*1.57),sin(k*1.57),.39))*.127
            blade(end-Z*.142,d,.056,seed.choice([lemon,pearl,paint]))
part('KiteBird',(3,6,6),bay)
loft([(-.51,.079,-.079,.034,.016),(.161,.133,-.104,.084,.03),(.492,.044,-.014,.039,.017)],greige,1)
for s in (-1,1):
    face(((.17,0,0),(.061,s*.49,.139),(-.217,s*.537,.138),(-.211,0,-.02)),bone)
    face(((.071,s*.469,.144),(-.33,s*1.122,.094),(-.192,s*.497,.117)),soot)
    face(((-.289,0,.024),(-.628,s*.236,.071),(-.512,0,-.023)),pearl)
