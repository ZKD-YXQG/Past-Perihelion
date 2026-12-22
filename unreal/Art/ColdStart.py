"""01 / auxiliary bus, 07 / cold store. Blender 5, centimetres, +Y faces
the player. Keep each moving item separate, its origin is the game pivot.
From the Unreal folder: blender -b --factory-startup -P Art/ColdStart.py
"""
import bpy, math, struct
from pathlib import Path
from mathutils import Vector as V, Euler
from math import pi, sin, cos, tau, radians as rad
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
s=bpy.context.scene
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
s.unit_settings.length_unit='CENTIMETERS'
def ob(name,data,parent=None):
    o=bpy.data.objects.new(name,data);s.collection.objects.link(o);o.parent=parent;return o
def axis(name,origin):
    obj=ob(name,None);obj.location=origin;return obj
def mod(n):
    p=root/'Art'/'Prologue'/(n+'.py')
    exec(compile(p.read_bytes(),str(p),'exec'),globals())
mod('Machinery')
def surface(n,col):
    item=bpy.data.materials.new(n);item['slot']=len(bpy.data.materials)-1
    item.diffuse_color=(*col,1);return item
metal,paint,blue,orange,heat,glass,black,led=[surface(n,c) for n,c in [
    ('Nickel',(.16,.2,.24)),('Enamel',(.67,.72,.75)),('Ceramic',(.04,.3,.35)),
    ('Warning',(.9,.21,.053)),('Trip',(.99,.04,.01)),('Cover',(.25,.41,.48)),
    ('Gasket',(.014,.021,.024)),('Signal',(.041,.82,.97))]]
parts={}
class Piece:
    def __init__(self,name,origin):
        self.name=name;self.base=axis(name,origin);parts[self.name]=self.base
        self.b=Parts();self.d=Parts()
    def box(self,p,size,m=metal,rotation=None,small=False):
        (self.d if small else self.b).box(p,size,m,rotation)
    def rod(self,x,y,z,r,h,m=metal,n=16):
        self.d.rod((x,y-h*.5,z),(x,y+h*.5,z),r,m,n)
    def ring(self,x,y,z,r,w,h,m=metal,n=24):
        self.d.ring((x,y,z),Y,r,w,h,m,n)
    def bolts(self,x,y,z,a,b,r=.43):
        for u in [-1,1]:
            for v in [-1,1]:
                self.rod(x+u*a,y,z+v*b,r*1.4,.21,black,10)
                self.rod(x+u*a,y+.09,z+v*b,r,.31,paint,6)
    def text(self,x,y,z,msg,h,mat=paint):
        f=font(msg,(x,y,z),msg,h,mat,parent=self.base)
        f.data.extrude=.045;f.data.resolution_u=2;f.data.fill_mode='BOTH'
    def end(self,w=.39):
        if self.b.pts:self.b.put(self.name+' • panels',self.base,w,2)
        if self.d.pts:self.d.put(self.name+' • precision',self.base)
# A common load centre with three independent, physically keyed service links.
board=Piece('RelayBench',(-40,-239,145))
B=board.box
B((0,-5,0),(139,28,78),metal)
B((0,6,0),(136,8,74),black)
B((-15,9,0),(91,3.5,66),metal)
B((46,9,0),(33,4,65),paint)
B((-60,11.2,2),(11,2.8,60),blue)
B((-15,11,27),(66,1.9,11),black)
board.text(-60,12.68,25,'01',6.78)
board.text(-14,12.04,28,'A U X     /     L I F E    S U P P O R T',2.79)
board.text(-14,12.04,24,'HOT     BUS      •      LIMIT    3 A',1.69,orange)
for i in range(17):
    B((-60,12.61,17-i*2.53),(6.78,.38,1.12),black,small=True)
    B((-60,12.93,17-i*2.53),(4.93,.135,.36),orange if i<4 else metal,small=True)
for k in [-1,1]:
    B((k*67,8,0),(3.28,7,77.2),paint)
    B((0,7.8,k*37),(134,6,2.6),paint)
    for z in (-32,-15,15,32):
        board.rod(k*67,11.56,z,.77,.59,black,8)
        board.rod(k*67,11.81,z,.51,.37,metal,6)
    for j in range(6):B((k*64,10.2,31-j*1.64),(1.4,1.1,.61),metal,small=True)
for i,x in enumerate([-36,-10,16]):
    B((x,11,-5),(22,2,51),black)
    B((x,11.94,8.5),(19,1.4,23.26),metal)
    B((x,11.97,-18),(18.36,2.12,17.91),metal)
    board.text(x,12.84,17,('A   2 A','B   4 A','C   1 A')[i],3.17)
    board.text(x,12.87,.62,('PUMP','HEATER','DOOR')[i],1.92)
    for z in (9,-17):
        board.rod(x,13.56,z,6.41,1.66,black,28)
        board.ring(x,14.5,z,5.872,.71,1.56,paint,32)
        board.ring(x,14.99,z,4.81,1.1,2.08,orange if i==1 else blue,32)
        board.ring(x,14.34,z,3.61,.81,.76,metal,28)
        for j in range(3):
            angle=j*tau/3+pi/2
            board.rod(x+1.77*cos(angle),14.85,z+1.77*sin(angle),.42,.932,paint,10)
        for j in range(6):
            a=j*tau/6
            board.rod(x+5.54*cos(a),15.37,z+5.54*sin(a),.27,.4,metal,6)
    board.bolts(x,12.88,8.5,8.42,10.22,.31)
    board.bolts(x,13.16,-18,8.2,7.86,.3)
    # Recessed parking clips carry the unplugged ends, clear of the bench.
    board.rod(x+8.25,12,-26,4.74,9.1,black,22)
    board.ring(x+8.25,16.33,-26,4.92,.58,2.77,metal,24)
    for z in (-27.8,-28.82):
        B((x,12.61,z),(13,2.12,.41),metal,small=True)
    B((x,12.6,-5.82),(12.6,2.6,2.09),metal)
    B((x,14,-5.82),(10.3,.36,1.2),black,small=True)
# Breaker and visible lock-out flag.
B((46,11,1),(23,4,39),black)
B((46,13.1,1),(12.2,2,37),metal)
B((46,14.3,1),(6.2,.7,33),black)
B((46,11.31,25),(27,1.53,7.83),metal)
board.text(46,12.22,25,'BUS   07',3.51)
board.text(46,11.22,-25,'ISOLATE',3.62,black)
for j in range(11):
    B((45.6+(j-5)*1.98,11.31,-29.6),(.98,.37,2.42),orange,(0,.411,0),True)
for k in [-1,1]:
    B((46+8.39*k,14.4,0),(4.6,4.8,31.8),metal)
    board.rod(46+8.39*k,16.97,0,2.,1.467,paint,12)
board.bolts(45,11.2,0,14,30.6)
board.end()
lever=Piece('RelayLever',(6,-221,145))
for k in (-1,1):lever.box((k*5.56,8,0),(2.23,19.71,3.14),metal)
lever.d.rod((-10.73,0,0),(10.73,0,0),1.547,paint,20)
lever.d.rod((-9.42,16.7,0),(9.42,16.7,0),2.758,orange,24)
for j in range(-4,5):
    lever.d.ring((1.62*j,16.7,0),X,2.823,.12,.391,black,18)
for side in (-1,1):lever.d.rod((8.2*side,16.7,0),(9.97*side,16.7,0),3.13,black,20)
lever.end(.45)
jack=Piece('RelayJack',(-76,-223,154))
for y,r,h,m in [(0,2.917,5,metal),(2.19,4.37,2.8,metal),(4.39,4.22,1.96,orange),(6.7,3.36,3.25,black),(8.88,2.491,2.07,orange),(11.3,1.904,3.064,black)]:
    jack.rod(0,y,0,r,h,m,20)
for j in range(12):
    a=j*pi/6
    jack.box((4.16*cos(a),2.26,4.16*sin(a)),(.66,1.68,.726),paint,(0,-a,0),True)
for j in range(5):jack.ring(0,9.92+j*.617,0,2.147,.34,.266,metal,20)
jack.end()
# Lockable tray. The front and contents move relative to the wall anchors.
locker=Piece('RelayLocker',(-526,303,129))
L=locker.box
L((0,-13,-22),(108,22,211),metal)
for k in (-1,1):
    L((k*51,15,-22),(6,38,210),paint)
    L((k*46,25,-17),(4,9,189),black)
    L((k*47,31,18),(2.3,2.2,81),blue)
    for z in range(-96,82,24):locker.rod(k*51,34,z,1.,.88,metal,8)
for z in [-116,-101,-86,-71,-56,-41,25,73]:
    L((0,12,z),(92,36,5.9),metal)
    L((0,27,z),(88,5,5.38),black)
    L((0,30,z),(37,3,2.58),paint)
for z in [-108,-93,-78,-63,-48,-32,17,69]:
    L((0,17,z),(89,21,11),metal)
    for i in range(7):L(((i-3)*9,28,z),(5,.95,6.2),black,small=True)
L((0,21,48),(87,18,32),blue)
locker.text(0,30.2,52,'S E R V I C E',7.93,paint)
locker.text(0,30.2,41,'07   /   AUX  01',4.56,paint)
L((0,-2,-1),(91,11,53),black)
for k in (-1,1):
    L((k*42,16,-8),(4.3,32,25),black)
    L((k*39,14,-12),(2.1,31,1.96),paint)
locker.end(.87)
tray=Piece('RelayTray',(-526,303,129))
tray.box((0,14,-18),(78,37,3),black)
tray.box((0,31.5,-6),(83,4,27),metal)
tray.box((0,33.31,-6),(79,1.83,24),black)
tray.box((0,34.45,-6),(73,.91,19),orange)
tray.text(0,35.02,-3,'B Y P A S S     /    0 1',3.61,black)
for k in (-1,1):
    tray.box((k*37,14,-12),(3.05,36,11),metal)
    tray.box((k*15,37,-11),(3,8,3),black)
tray.d.rod((-17,39,-11),(17,39,-11),1.68,metal,16);tray.end()
kit=Piece('RelayKit',(-526,303,129))
kit.box((0,12,-11),(67,30,10),blue)
for i in range(3):
    for j in range(4):kit.d.ring(((i-1)*21,11,-4+j*1.52),Z,9.71,.992,1.56,orange if i==1 else black,20)
    kit.box(((i-1)*21,11,-.32),(3,21,2.38),paint)
kit.end()

# Door control. A mechanical gauge is readable even with no emission.
seal=Piece('RelayPressure',(352,193,129));L=seal.box
L((0,-2,0),(88,14,105),metal)
L((0,5,0),(84,3,101),black)
L((0,7,0),(78,2.7,96),paint)
L((0,8,40),(71,2,10),blue)
seal.text(0,9.23,40,'0 7      /      P R E S S U R E',4.67)
seal.bolts(0,8.72,0,37,45,.67)
seal.rod(0,9.8,6,26.15,4,black,48)
seal.ring(0,11,6,25,1.2,4,metal,48)
seal.ring(0,11.57,6,23.7,.61,3.17,paint,48)
seal.text(0,12.12,-2,'kPa',3.18)
seal.text(0,12.12,-8.1,'07   /   96',3.42,led)
for v in range(74,111):
    a=rad(-119+(v-74)*238./36)
    r=20.74
    L((r*sin(a),12.17,6+r*cos(a)),(.58 if v%2 else .89,.29,5 if v==96 else 3.38 if not v%2 else 1.81),led if v==96 else paint,(0,a,0),True)
    if v in [74,80,86,92,96,102,110]:
        seal.text(15.92*sin(a),12.23,6+15.92*cos(a),str(v),2.66,led if v==96 else paint)
for k in [-1,1]:
    L((k*31.5,9.25,5),(6,2.24,38),metal)
    for j in range(11):
        L((k*31.5,10.4,20-j*3),(4.2,.48,1.25),black,small=True)
    L((k*24,9.26,-32),(19,2.72,17),black)
    seal.text(k*24,10.86,-29,'+ 7' if k==-1 else '- 4',5.7)
    seal.text(k*24,10.86,-36,'FILL' if k==-1 else 'VENT',2.66,led)
seal.rod(0,8.71,-30,8,9,metal,24)
seal.end(.49)
needle=Piece('RelayNeedle',(338.41,193,135))
needle.box((0,0,9.54),(.72,.71,20.51),orange)
needle.rod(0,0,0,2.36,1.48,metal)
needle.rod(0,.82,0,1.07,.69,paint)
needle.end(.12)
wheel=Piece('RelayWheel',(334,193,99))
wheel.ring(0,0,0,11.56,2.25,1.9,orange,36)
wheel.rod(0,-2,0,3.7,7.91,metal,18)
for i in range(4):
    a=pi/2*i
    wheel.d.rod((0,0,0),(10.4*cos(a),0,10.4*sin(a)),.934,orange)
wheel.rod(10,1.61,0,1.77,4.4,black)
wheel.rod(10,4.41,0,1.42,1.28,paint,12);wheel.end()
# 07, the other side of the same pressure partition as the film.
for sign,title in ((-1,'RelayPort'),(1,'RelayStarboard')):
    f=Piece(title,(404,0,0));L=f.box
    L((sign*65,0,128),(129.6,14,256),black)
    L((sign*65,4,129),(125,11,249),paint)
    L((sign*65,9.23,132),(112,5.5,218),metal)
    L((sign*65,11.25,143),(96,4.6,173),black)
    L((sign*65,13.26,143),(89,2.31,162),blue)
    L((sign*66,14.1,99),(85,2.92,5),orange)
    L((sign*6.5,9.45,122),(4.2,8,241),metal)
    f.bolts(sign*65,14.8,145,38,69,.99)
    if sign<0:
        f.text(-65,14.63,173,'07',49.6)
        f.text(-65,14.63,132,'C R Y O   /   B A Y',7.88)
        f.text(-65,14.68,115,'036    -    079',5.89)
    else:
        L((65,14.39,168),(54,4.8,68),metal)
        L((65,16.17,168),(47,2,61),black)
        f.text(65,17.57,184,'SEALED',8.93,orange)
        for j in range(4):L((65,17.66,171-j*7),(32,1,1.2),blue)
        f.text(65,14.68,121,'A U X    /    0 1',6.12)
    for j in range(4):L((sign*65,12.57,17+j*8.3),(85,4.69,3.34),metal)
    for j in range(3):
        L((sign*65,-6.1,44+j*83),(118,5.65,35),metal)
    for side in [-1,1]:L((sign*65+side*44,-6.5,128),(4.1,8.8,244),paint)
    f.end(1.342)
# Recorder reader and the thawed primary cell.
dock=Piece('RelayDock',(965,221,122));L=dock.box
L((0,-5,0),(108,23,67),metal)
L((0,5,0),(104,5,63),black)
L((0,8,22),(82,4,13),blue)
dock.text(0,10.24,22,'0 5    /    P R I M A R Y',6.1)
for side in [-1,1]:
    L((side*42,9,-6),(11,7,39),paint)
    for z in range(-19,15,6):L((side*42,13,z),(6,1,2),black)
    L((side*32,12,-6),(3.97,9.93,38),orange)
    L((0,10,-6+side*19),(68,14,3.5),metal)
for j in range(11):L(((j-5)*4.61,9,-5),(1.84,5.73,21),metal)
dock.end(.83)
cell=Piece('RelayCell',(965,202,116))
cell.box((0,-3,0),(58,15,31),paint)
cell.box((0,2.83,0),(54,6.61,26),blue)
cell.box((0,6.29,0),(46,3,21),black)
for side in [-1,1]:cell.box((side*26,6,0),(3.86,11,24.56),orange)
for i in range(6):cell.box(((i-2.5)*5.73,8.43,1.82),(3.17,1.38,8.79),led)
cell.text(0,8.73,-6,'C E L L    /   0 5',2.88)
cell.end(.62)
# Matte, ridged pressure glove. +Y is toward the arm, knuckles around the plug.
glove=Piece('RelayGlove',(-76,-210,154))
def capsule(a,b,r,m):
    a,b=V(a),V(b)
    q=glove.d
    q.lathe((a+b)*.5,b-a,[(-.5*(b-a).length-r*.76,r*.37),(-.5*(b-a).length,r*.91),(0,r),(.5*(b-a).length,r*.91),(.5*(b-a).length+.76*r,r*.37)],m,10)
capsule((6.2,1,-2.2),(7.8,7,-3.9),4.13,metal)
capsule((7.4,7,-3.4),(12.7,14,-6.3),4.53,black)
for j in range(4):
    y=.11+j*2.07
    a=(6.1,y,-1.48)
    b=(3.18-.33*j,y,-4.12+.32*j)
    c=(-1.57+.23*j,y,-4.7+.21*j)
    d=(-3.94+.22*j,y,-2.81)
    for p,q in ((a,b),(b,c),(c,d)):
        capsule(p,q,1.18 if p==a else 1.07,metal if q!=d else black)
    capsule((2.17,y,-5.09),(.02,y,-5.21),.75,paint)
capsule((6.1,5.4,-1.1),(4.32,3.1,3.1),1.67,metal)
capsule((4.32,3.1,3.1),(.61,2.2,5.06),1.42,paint)
capsule((.61,2.2,5.06),(-2.2,2.2,4.19),1.22,black)
glove.box((9.1,5,-1.22),(2,6.4,6.66),paint,(0,.436,-.22))
d=V((.37,.81,-.47)).normalized()
glove.d.lathe((12,14,-7),d,[(-3,4.4),(0,6.28),(6,6.38),(31,8),(51,9)],metal,16)
for i,col in enumerate([black,paint,orange,black]):
    glove.d.ring(V((12,14,-7))+d*i*1.84,d,7.15,.99,1.51,col,20)
glove.end(.56)

for k in ('RelayTray','RelayKit','RelayLocker','RelayCell','RelayDock'):parts[k].rotation_euler.z=pi
for k in ('RelayPressure','RelayNeedle','RelayWheel','RelayPort','RelayStarboard'):parts[k].rotation_euler.z=pi/2
parts['RelayLever'].rotation_euler.x=.87
for model in ('BrokenGallery','Muster'):
    source=root/'Art'/(model+'.py')
    exec(compile(source.read_bytes(),str(source),'exec'),globals())
bpy.context.view_layer.update()
deps=bpy.context.evaluated_depsgraph_get()
for name,pivot in parts.items():
    file=root/'Content/Geometry'/(name+'.meshbin')
    with file.open('wb') as f:
        for item in pivot.children:
            obj=item.evaluated_get(deps);geo=obj.to_mesh();geo.calc_loop_triangles()
            mat=[m['slot'] for m in geo.materials]
            assert all(0<=i<8 for i in mat)
            verts=[v.co.copy() for v in geo.vertices] if item.type=='MESH' else [item.matrix_local@v.co for v in geo.vertices]
            for tri in geo.loop_triangles:
                if tri.area<.00002:continue
                a,b,c=tri.vertices
                f.write(struct.pack('<I9f',mat[tri.material_index],*verts[c],*verts[b],*verts[a]))
            obj.to_mesh_clear()
        print(name,f.tell()//40,flush=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/ColdStart.blend'),compress=True)
