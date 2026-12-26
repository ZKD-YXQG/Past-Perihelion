"""Eos: prefab rescue equipment from cargo rails, landing struts and pressure tanks.
The districts are built only after a work order. All dimensions in centimetres.
blender --background --factory-startup --python-exit-code 1 -P Art/Prism/Districts.py
"""
from pathlib import Path
exec(compile(Path(__file__).with_name('Workshop.py').read_bytes(),'Workshop.py','exec'))
def tank(g,x,y,z,r,h,paint=iv):
    g.lathe((x,y,z),Z,[(0,.61*r),(.13*h,r),(.86*h,r),(.96*h,.74*r),(h,.31*r)],paint,22)
    for j,k in enumerate([.16,.24,.63,.83]):
        g.ring((x,y,z+k*h),Z,1.026*r,.124*r,.026*h,blue if j!=2 else amber,24)
    g.rod((x,y,z+h),(x,y,z+h+31),.239*r,inox)
    g.ring((x,y,z+h+21),Z,r*.506,r*.189,13,black,17)
    for j in range(4):
        t=j*pi/2.
        g.rod((x+.68*r*cos(t),y+.68*r*sin(t),z+.16*h),(x+.68*r*cos(t),y+.68*r*sin(t),z-61),r*.088,fe,7)
def trunk(g,x,y,z,w,d,h,paint=iv):
    g.box((x,y,z+h*.5),(w,d,h),paint)
    for side in [-1,1]:
        g.box((x,y+side*d*.496,z+h*.61),(w*.942,16,h*.29),blue)
        g.box((x,y+side*d*.506,z+h*.617),(w*.891,14,h*.211),black)
        for j in range(7):
            g.box((x+w*(j-3)*.1231,y+side*(d*.5+11),z+h*.628),(w*.086,11,h*.131),warm if j%4 else fe)
        for k in [-1,1]:
            g.box((x+side*(w*.5-21),y+d*.47*k,z+h*.51),(51,51,h*1.21),fe)
            g.box((x+side*(w*.5-21),y+d*.47*k,z+h+.081*h),(41,39,14),amber)
        for i in range(4):
            g.box((x+side*w*.277,y+.221*d*(i-1.5),z+h+12),(.272*w,.192*d,24),inox if i!=2 else blue)
    g.box((x,y,z+h+21),(w*.288,d*.68,46),blue)
    for j in range(13):
        g.box((x,y+(j-6)*d*.048,z+h+51),(w*.226,d*.023,16),inox,(-.27,0,0))
def lattice(g,a,b,w,n=8):
    a,b=V(a),V(b);d=b-a;y=d.orthogonal().normalized()*w*.5;z=d.normalized().cross(y)
    p=(y+z,-y+z,-y-z,y-z)
    for j,l in enumerate(p):
        m=p[(j+1)%4];g.rod(a+l,b+l,w*.083,iv if j%2 else amber,7)
        for i in range(n):
            u=a+d*i/n;v=u+d/n
            g.rod(u+l,u+m,w*.046,fe,5)
            g.rod(u+(m if i%2 else l),v+(l if i%2 else m),w*.038,inox,5)
def plate(g,w,d):
    g.box((0,0,31),(w,d,47),black)
    for s in [-1,1]:
        g.box((0,d*.499*s,51),(w,28,31),inox)
        g.box((s*w*.474,0,44),(31,d,24),amber)
        for j in [-1,1]:
            x=s*w*.442;y=d*.391*j
            g.rod((x,y,-186),(x,y,68),33,fe,10)
            g.ring((x,y,-11),Z,64,41,24,amber,12)
            g.rod((x,y,54),(x,y,191),6,inox,6)
            g.box((x,y,196),(14,14,22),warm if j<0 else lit)
        for j in range(9):
            g.box((w*(j-4)*.094,d*.423*s,61),(w*.084,d*.097,21),blue if j%3 else fe)
def mast(g,x,y,h=921):
    g.rod((x,y,48),(x,y,h),27,blue,12)
    lattice(g,(x,y,64),(x,y,h*.72),116,7)
    for j in range(3):
        a=tau*j/3
        g.rod((x,y,h*.68),(x+261*cos(a),y+261*sin(a),24),4.,fe,6)
        g.box((x,y,h*.731+j*61),(283,93,21),iv)
    g.rod((x,y,h),(x,y,h+23),17,red,9)
    for j in range(5):g.ring((x,y,.44*h+j*29),Z,47,29,14,amber if j%2 else fe)
def solar(g,x,y,z,w=405):
    for j in range(6):
        a=j-2.5
        g.box((x+w*a*.173,y,z),(w*.164,571,13),pv,(.33,0,0))
        for v in range(8):
            g.box((x+w*a*.173,y+(v-3.5)*69,z+(v-3.5)*23.64+7),(w*.16,2,2),inox,(.33,0,0))
    g.rod((x,y,60),(x,y,z),12,inox)
exec(compile((root/'Art/Prism/Aprons.py').read_bytes(),'Aprons.py','exec'))
def station(k):
    g=Parts()
    plate(g,1190 if k in (5,8) else 861,735 if k in (8,12) else 623)
    if k==1:
        trunk(g,-212,51,73,318,418,233,blue)
        for j in range(3):
            tank(g,183,(j-1)*174,67,71,233,amber)
            for i in range(5):g.ring((183,(j-1)*174,199+i*21),Z,84,18,13,black,19)
    elif k in (2,7):
        trunk(g,122,60,61,387,317,173,iv if k==7 else amber)
        g.rod((-247,0,43),(-247,0,415),83,fe,14)
        lattice(g,(-247,0,317),(-473,-336,662),81,6)
        g.rod((-473,-336,660),(-473,-336,112),3,inox)
        g.box((-473,-336,127),(49,51,63),amber)
        if k==7:
            for j in range(4):
                g.ring((127,0,316+j*43),Z,144,62,21,blue if j%2 else inox,26)
            g.rod((127,0,-163),(127,0,511),34,black,12)
    elif k in (3,12):
        for j in [-1,1]:
            tank(g,209*j,0,71,157,391 if k==3 else 287)
            for p in [-1,1]:
                g.cable([(219*j,0,311),(216*j,p*223,311),(161*j,p*263,223),(0,p*261,187),(0,p*261,-86)],21,amber if k==12 else inox,9)
        if k==12:
            for j in range(9):g.ring((0,0,271+j*43),Z,97,42,36,fe if j%3 else warm,22)
            g.rod((0,0,-76),(0,0,741),59,black,22)
    elif k==4:
        g.lathe((0,0,69),Z,[(0,98),(162,71),(320,37),(1257,22)],iv,22)
        for j in range(5):g.ring((0,0,143+j*121),Z,77-j*9,27,22,amber,18)
        g.rod((0,123,1326),(0,-123,1326),85,blue,18)
        g.box((0,0,1420),(41,26,19),red)
    elif k==5:
        trunk(g,0,0,58,1041,432,267)
        for j in range(8):
            g.ring(((j-3.5)*139,0,172),X,296,39,31,blue if j%2 else amber,14)
    elif k==6:
        for j in [-1,1]:
            trunk(g,j*201,0,61,352,497,318,blue)
            for i in range(7):
                g.box((201*j,-273,89+i*18),(291,19,11),inox if i%3 else lit)
        for j in range(3):g.cable([(-176,-213+j*24,422),(-56,-169+j*24,501),(162,-168+j*24,411)],11,amber,9)
    elif k==8:
        # Lamella dome with alternate unlit blades, melted out of an escape blister.
        g.lathe((0,0,58),Z,[(0,346),(96,347),(193,294),(306,221),(379,112),(401,56)],pv,36)
        for i in range(24):
            a=tau*i/24
            g.cable([(r*cos(a),r*sin(a),z) for z,r in [(47,361),(159,361),(254,307),(374,233),(452,119),(465,54)]],7,iv if i%4 else amber,6)
        for j,(z,r) in enumerate([(141,351),(219,322),(327,261),(419,169)]):g.ring((0,0,z),Z,r+11,35,14,warm if j%2 else inox,36)
        for side in [-1,1]:trunk(g,side*481,0,64,196,319,171,blue)
    elif k in (9,10):
        mast(g,0,0,1086 if k==9 else 1231)
        if k==9:
            g.lathe((0,-130,811),Y,[(-163,269),(-93,246),(0,157),(31,51)],iv,38)
            g.lathe((0,-298,811),Y,[(-6,252),(8,259)],fe,32)
            for j in range(4):
                a=j*pi/2;g.rod((251*cos(a),-301,811+251*sin(a)),(0,-478,811),5,inox)
            g.rod((0,-480,811),(0,-446,811),16,lit,12)
    elif k==11:
        trunk(g,0,0,69,691,457,159,blue)
        g.rod((0,0,254),(0,0,319),236,fe,22)
        for j in range(4):g.ring((0,0,321),Z,201-j*43,13,7,lit if j%2 else amber,41)
    elif k==13:
        for j in range(4):
            trunk(g,(j-1.5)*182,0,60,169,471,217,iv if j%2 else amber)
    elif k==14:
        for j in range(3):
            trunk(g,(j-1)*246,89,57,231,292,164,blue if j==2 else iv)
        for j in range(7):
            g.box((j*83-262,-121,111),(76,147,113),amber)
    elif k==15:
        tank(g,-122,0,61,151,211,amber)
        solar(g,161,0,244,314)
    elif k==16:
        for side in [-1,1]:
            lattice(g,(side*326,0,33),(side*326,0,631),109,6)
            trunk(g,side*278,0,62,213,419,222,amber)
        lattice(g,(-362,0,642),(362,0,642),89,6)
    apron(g,k)
    write(g,'Quarter%02d'%k,k-1)
for k in range(1,17):station(k)
g=Parts()
for j in range(3):
    a=tau*j/3
    g.rod((0,0,0),(321*cos(a),0,321*sin(a)),29,fe,9)
    g.box((323*cos(a),0,323*sin(a)),(577,29,85),iv,(0,-a,.074))
    g.box((592*cos(a),0,592*sin(a)),(85,37,84),amber,(0,-a,.074))
g.rod((0,-71,0),(0,71,0),76,inox,24)
g.rod((0,-93,0),(0,-68,0),58,amber,18)
write(g,'WindRotor',16)
g=Parts()
trunk(g,546,117,31,293,489,187,amber)
tank(g,581,-243,61,99,237)
g.cable([(533,-127,151),(431,-216,164),(314,-232,156),(231,-243,111)],18,black)
write(g,'Expansion',17)
# Three swappable tool heads for the independently animated wheelsets.
for i in range(3):
    g=Parts()
    g.rod((0,0,11),(0,0,32),17,fe,18)
    g.ring((0,0,31),Z,19,9,5,amber,21)
    if i==0:
        g.rod((0,0,31),(22,0,62),7,inox,12);g.rod((17,0,62),(53,0,46),6,amber,10)
        for side in [-1,1]:
            g.cable([(53,0,46),(64,7*side,44),(66,6*side,37),(69,2*side,33)],2,fe,7)
    elif i==1:
        for side in [-1,1]:
            tank(g,1,side*11,22,8,29,blue)
            g.rod((13,side*14,34),(43,side*18,24),3,iv,8)
            g.rod((41,side*18,37),(41,side*18,-7),4,black)
        g.box((1,0,55),(28,21,8),lit)
    else:
        for j in [-1,1]:
            lattice(g,(0,0,38),(7,j*26,46),8,3)
            g.rod((4,23*j,39),(46,31*j,12),5,amber)
            g.rod((51,36*j,0),(46,31*j,12),4,fe)
        g.box((55,0,-3),(7,81,29),amber,(0,.219,0))
        for j in range(7):g.box((59,(j-3)*11,-16),(7,4,9),inox)
    write(g,'Bot%02d'%i,18+i)
exec(compile((root/'Art/Prism/Coupler.py').read_bytes(),'Coupler.py','exec'))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Prism/Eos.blend'))
