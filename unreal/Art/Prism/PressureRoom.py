"""Cabin 17. Centimetres, Z up, lens facing +Y. Four independently
articulated shunts; auxiliary cut-out and wired sockets. No albedo cards.
blender -b --factory-startup -P Art/Prism/PressureRoom.py"""
from pathlib import Path
exec(compile(Path(__file__).with_name('Workshop.py').read_bytes(),'Workshop.py','exec'))
# Share the clinic's mould radii and finish with the emergency switchgear.
kit8=(root/'Art/Prologue/CabinKit.py').read_text('utf-8-sig')
exec(compile(kit8[kit8.index('def pill8'):kit8.index('def loops8')],'CabinKit.py','exec'))
def cushion(g,x,y,z,w,h,c,thickness,r):
    pill8(g,(x,y+thickness*.5,z),(w,thickness,h),r,c,1,5)
def screw(g,x,y,z,r=1.16,c=inox):
    g.rod((x,y,z),(x,y-1.23,z),r,c,6)
    g.box((x,y-1.3,z),(1.16*r,.34,.32*r),black,(0,-.73,0))
def tray(g,x,y,z,w,h,c,thick=3,fasteners=True):
    g.box((x,y+thick*.5,z),(w,thick,h),c)
    if fasteners:
        for a in [-1,1]:
            for b in [-1,1]:screw(g,x+a*(w*.5-2.84),y-.24,z+b*(h*.5-2.84))
def cable(g,points,r,m):
    # Piecewise cubic routing, bend radii at brackets, clips on the long runs.
    v=list(map(V,points))
    for n in range(len(v)-1):
        a,b,c,d=[v[min(max(0,n+k),len(v)-1)] for k in [-1,0,1,2]]
        last=b
        for j in range(1,6):
            t=j/5
            p=(b*2+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a+d-3*c)*t**3)*.5
            g.rod(last,p,r,m,9)
            if j==3:g.ring((last+p)*.5,p-last,r*1.143,r*.336,r*.721,inox if n%3 else black,9)
            last=p
def rail(g,x,y,z,rx,n=7):
    g.rod((x-rx,y,z),(x+rx,y,z),3.1,fe,10)
    for i in range(n):g.ring((x-rx+i*2*rx/(n-1),y,z),X,4.16,1.26,1.7,amber if i==2 else inox,12)
    for i in (-1,1):
        g.box((x+i*rx,y+5,z),(8,13,14),blue)
        screw(g,x+i*rx,y-4,z)
# Warped crash liner, pressure floor, emergency ceiling runners.
g=Parts()
g.box((0,81.,155),(948,39,375),black)
for j in range(12):
    x=(j-5.5)*79
    for k in range(5):
        tray(g,x,46+float((j+2*k)%4),k*69.+27.,78.,67.9,blue if k%3==0 else fe,19.)
    g.box((x,15,-8),(77.42,904,16),fe)
    g.box((x,15,339),(78,902,16),blue)
    for k in range(11):
        g.box((x,21-30*k,.3),(72,29,2),black)
        for i in (-1,1):g.box((x+22*i,21-30*k,1.51),(22,26.8,.67),inox if k%5 else fe)
for side in (-1,1):
    g.box((side*389,-198,165),(12,531,334),black)
    for j in range(4):
        x=side*(159+68*j)
        g.box((x,29,166),(16.1,41,352),fe,(0,side*.028 if j==1 else 0.,0))
        for z in range(11,310,37):
            g.box((x,6,z),(13,6,17),blue)
            g.rod((x,6,z),(x,-2,z),3.27,inox,6)
        g.rod((x,5,306),(x,-412,306),5.+j*.94,inox if j%2 else fe,14)
        for l in range(6):
            g.ring((x,-55*l,306),Y,9+j,3,6,amber if l%4==2 else blue,14)
    for j in range(4):
        x=side*(169+11*j)
        cable(g,[(x+41*side,-11,21),(x+33*side,-9,143),(x,-12,211),(x,6,288),(side*(61+j*24),8,327)],4.,[iv,black,amber,fe][j])
    for z in [18,265,284]:
        rail(g,217*side,0,z,81,12)
    tray(g,238*side,5,148,73,174,iv,14)
    for n in range(11):
        tray(g,238*side,2,85+n*12.,62.,9.4,black,4,False)
        for j in range(6):
            g.box((238*side+8*j-21,.1,85+n*12),(2,4,3),lit if (n+j)%7==0 else inox)
    g.box((120*side,-26,316),(26,177,25),black)
    for j in range(7):g.box((120*side,11-22*j,302),(16,19,2),warm if side==1 else lit)
for i in range(5):
    x=-229+i*126
    g.rod((x,26,6),(x,26,312),7,black,14)
    g.ring((x,26,211),Z,10,3,13,amber,14)
for i in range(7):
    rail(g,0,27,248+12*i,167,13)
write(g,'TerminalWall',0,at=(0,0,0))
# Four isolated compartments. Busbars enter in pairs from an overhead isolator.
g=Parts()
for n in range(4):
    x=(n-1.5)*55
    tray(g,x,-11,147,54.7,163,black,44,False)
    cushion(g,x,-14,149,52.2,159,iv,7.1,8.72)
    cushion(g,x,-15.5,149,48.8,154,frost,5.16,7.3)
    cushion(g,x,-17,145,44.6,105,blue,6,6.12)
    cushion(g,x,-18.2,145,43.3,102.6,iv,5.14,4.81)
    cushion(g,x,-20,145,35.4,87,fe,5.,8.1)
    cushion(g,x,-22,149,24.9,69,black,6.,9.6)
    # Insulating finger guards and indented emergency-release tabs.
    for sign in (-1,1):
        q=x+21.4*sign
        cushion(g,q,-27.,146,5.7,89.8,iv,13.,2.81)
        cushion(g,q,-28.,146,3.6,67.4,blue,3.1,1.73)
        cushion(g,q,-28.5,162,1.3,19.6,lit,1.1,.64)
        for k in range(7):g.box((q,-28.5,122+k*3.34),(2.26,1.26,.97),inox)
        for z in (104.,188.):screw(g,q,-28.,z,.882)
        for z in (78.,221.):screw(g,x+21.3*sign,-16.,z,.917)
    # Engraved metal collar gives each cartridge an ID by touch.
    cushion(g,x,-19.,97.5,33.,7.6,blue,2.17,3.7)
    for k in range(n+1):
        cushion(g,x+(k-n*.5)*3.73,-20.3,97.5,1.48,4.71,frost,2.,.7)
    # Copper terminals with alternating ceramic and thermal insulators.
    for side in (-1,1):
        xx=x+side*16.
        g.rod((xx,2,211),(xx,2,267),4.3,ox,14)
        for k in range(5):
            g.ring((xx,2,230+k*4.1),Z,6.44,2.42,2.5,iv if k!=3 else amber,16)
        g.box((xx,-19,209),(9,8,24),black)
        for k in range(6):g.box((xx,-23,201+k*3.),(6.7,1.33,1.32),inox,(.17,0,0))
        for z in (121.,177.):
            g.rod((xx,-18,z),(xx,-26,z),2.9,black,10)
            g.ring((xx,-26,z),Y,2.76,1,1,amber,12)
            screw(g,xx,-26.2,z,1.6)
        tray(g,x+side*23.8,-18.6,146,2.72,103,inox,5,False)
        # Individual branching downleads dip under the pressure floor.
        xx=x+side*9.
        tray(g,xx,-18,81,16.,18,blue,12,False)
        g.rod((xx,-11,73),(xx,-11,52),4.1,fe,14)
        cable(g,[(xx,-11,67),(xx,-11,52),(xx+side*4,-14-n*3,37),(xx-14,-7,14),(xx-14,-4,-11)],3.67,
              [amber,ox,black,blue][(n+side)%4])
        for k in range(4):g.ring((xx,-11,56+k*3.2),Z,5.66,1.42,1.6,inox if k<3 else black,14)
    g.rod((x-16,-27,149),(x+16,-27,149),6.48,fe,24)
    for z in (-1,1):
        for i in range(7):
            g.box((x-6.3+i*2.1,-24.,149+z*22),(1.27,6.72,13.),ox if z==1 else inox)
        for side in [-1,1]:
            for k in range(3):
                g.box((x+side*16,-21.,149+(14+4.03*k)*z),(4,1.36,2.13),ox if k else black)
    for s0 in [-1,1]:
        g.ring((x+s0*14.1,-27,149),X,7.61,1.88,3.,inox,24)
        g.rod((x+s0*16.71,-27,149),(x+s0*18.53,-27,149),4.2,blue,8)
    cushion(g,x,-18,211,23.7,26.,blue,6.,7.21)
    cushion(g,x,-19,211,19.4,22.7,black,3.,8.33)
    g.ring((x,-21,211),Y,8.12,2.13,4,inox,27)
    g.rod((x,-20,211),(x,-23,211),6.5,pv,28)
    for k in range(18):
        ang=-.694+k*4.39/17
        g.box((x+5.68*cos(ang),-23.8,211+5.68*sin(ang)),(1.33,.51,.26 if k%4 else .68),iv,(0,-ang,0))
    # A separate moving needle mounts here in the runtime.
    g.ring((x,-23.6,211),Y,6.71,.333,.432,ox,28)
    g.rod((x,-23.,211),(x,-24.77,211),.78,inox,12)
    for k in range(9):
        g.box((x-10+2.4*k,-23.,82),(1.4,1.3,5.8),inox if k%3 else amber)
for side in [-1,1]:
    tray(g,side*116,-7,149,10,196,fe,21)
    for k in range(6):screw(g,side*116,-8,73+26*k,2.3)
for z in [61,233]:
    g.box((0,3,z),(247,34,6),fe)
    g.box((0,-14.16,z),(236,2,3.8),black)
    for i in range(16):
        g.box(((i-7.5)*14.34,-16,z),(3,2.7,4),amber,(0,.51,0))
write(g,'Switchboard',1,.094,(0,0,0))
# Dynamic bus gauges. 0..36 V scale. X-Z plane, centred on each pivot.
g=Parts()
g.box((2.63,0,0),(5.56,.54,.51),amber)
g.box((4.41,-.151,0),(2.31,.417,.36),warm)
g.rod((0,.47,0),(0,-.441,0),.769,fe,14)
g.rod((0,-.445,0),(0,-.517,0),.411,frost,14)
pointer=write(g,'Needle',5,.023,(-82.5,-25.,211.))
for i in range(4):
    q=pointer if not i else pointer.copy()
    if i:scene.collection.objects.link(q);q.location.x+=55*i
    for frame,val in ((1,0),(15,0),(24,(12+i*6)/36),(63,0)):
        q.rotation_euler.y=.694-4.39*val
        q.keyframe_insert('rotation_euler',frame=frame+i*9)
# The roller shaft is along X. Native pivots use identical origins.
g=Parts()
for side in (-1,1):
    x=9.72*side
    g.ring((x,0,0),X,6.61,4.72,4.1,ox,28)
    g.box((x,-16.,.38),(3.35,31.,6.39),amber)
    g.box((x,-18.2,.41),(3.44,15.,2.4),black)
    g.ring((x,-32.,0),X,4.76,3.11,6.48,inox,21)
    g.box((x,-13.,3.69),(2.34,19,.48),iv)
    g.rod((x,-32.,0),(x*1.43,-32.,0),2.8,black,8)
g.rod((-15.4,-32.,0),(15.4,-32.,0),3.46,iv,22)
for k in range(11):g.ring((1.51*(k-5),-32.,0),X,4.4,1.44,1.16,black if k not in (1,9) else amber,16)
a=write(g,'Isolator',2,.082,(27.5,-27.,149.))
for i,x in enumerate([-82.5,-27.5,82.5]):
    b=a.copy();scene.collection.objects.link(b);b.location.x=x
for obj in scene.objects:
    if obj.name.startswith("Isolator"):
        for frame,deg in [(1,38),(11,38),(18,-42),(21,-37),(24,-38),(54,-38),(63,41),(67,38)]:
            obj.rotation_euler.x=deg*pi/180
            obj.keyframe_insert('rotation_euler',frame=frame+int((obj.location.x+83)/55)*11)
# Remote cut-out; a sliding copper bus closes the circuit once potential matches.
g=Parts()
tray(g,145,2,148,42,169,black,12)
for side in [-1,1]:
    x=145+side*14
    g.rod((x,-22,76),(x,-22,218),3.1,inox,14)
    for z in [81,99,181,201,215]:
        g.ring((x,-22,z),Z,4.41,2.1,3.1,fe,14)
        g.box((x,-9,z),(7,29,5),blue)
    for z in [82,216]:screw(g,x,-27.,z,2.19)
for k in range(19):
    tray(g,145,-2,102+k*4.81,13,2.9,ox if k>10 else amber,5,False)
for z in [83,212]:
    g.box((145,-13,z),(21,22,17),iv)
    g.box((145,-25,z),(15,5,8),blue)
    g.box((145,-28,z),(12,1,3),warm if z==83 else lit)
write(g,'RailGate',3,.12,(0,0,0))
g=Parts()
for j in [-1,1]:
    g.lathe((j*14,0,0),Z,[(-11,5.12),(-7,6.44),(7,6.44),(11,5.12)],fe,18)
    for k in [-1,1]:g.ring((j*14,0,k*8),Z,6.82,2.37,3.2,amber,18)
g.box((0,-8,0),(41,14,14),amber)
g.box((0,-15,0),(33,2,9),black)
for i in range(9):g.box(((i-4)*3.09,-16.62,0),(1.58,1.4,5.73),iv,(0,-.37,0))
write(g,'Contactor',4,.097,(145,-22.,148.))
scene.frame_set(1)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Prism/PressureRoom.blend'),compress=True)
