"""Centimetres, +X points toward the buried bow. Export triangles in UE winding."""
import bpy, math, random, struct, pathlib
from mathutils import Vector, Matrix, Euler
from math import sin,cos,pi,tau
bpy.ops.wm.read_factory_settings(use_empty=True)
root=pathlib.Path(__file__).resolve().parents[1]
rng=random.Random(315)
slots=[]
for name,rgb in zip(['Carbon','Titanium','Blue enamel','Rescue ochre','Emergency','Ice','Scorch','Navigation'],[(.065,.08,.09),(.68,.76,.78),(.09,.19,.27),(.85,.25,.03),(1,.18,.01),(.75,.88,.94),(.016,.018,.02),(.06,.9,1)]):
    m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);slots.append(m)
def add(name,v,f,mat,bevel=0):
    me=bpy.data.meshes.new(name);me.from_pydata(v,[],f);me.update()
    obj=bpy.data.objects.new(name,me);bpy.context.collection.objects.link(obj);me.materials.append(slots[mat])
    if bevel:
        mod=obj.modifiers.new('Edge break','BEVEL');mod.width=bevel;mod.segments=2
    return obj
def box(name,loc,d,mat,b=0,rot=(0,0,0)):
    obj=add(name,[(a*d[0]/2,b1*d[1]/2,c*d[2]/2) for c in (-1,1) for b1 in (-1,1) for a in (-1,1)],[(0,2,3,1),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)],mat,b)
    obj.location=loc;obj.rotation_euler=rot;return obj
def body(name,profile,mat,offset=(0,0),n=48,start=0,arc=tau,cap=True):
    # Profile order follows the exterior from stern to bow.
    v=[];f=[]
    for x,r in profile:
        for j in range(n+1):
            a=start+arc*j/n
            v.append((x,offset[0]+r*cos(a),offset[1]+r*sin(a)))
    for i in range(len(profile)-1):
        for j in range(n):
            k=i*(n+1)+j;f.append((k,k+1,k+n+2,k+n+1))
    if cap:
        f.extend([tuple(reversed(range(n))),tuple(range(len(v)-n-1,len(v)-1))])
    return add(name,v,f,mat)
def plate(x,l,r,a,span,m,offset=(0,0)):
    body('Shingle',[(x,r-12),(x+6,r),(x+l-6,r),(x+l,r-12)],m,offset,5,a,span,False)
def stripe(x,r,w,m,offset=(0,0)):
    body('Pressure hoop',[(x-w/2,r-12),(x-w/2+5,r),(x+w/2-5,r),(x+w/2,r-12)],m,offset,48,cap=False)
def rib(x,r,a,d,m,offset=(0,0),b=2):
    box('Spine',(x,offset[0]+r*cos(a),offset[1]+r*sin(a)),d,m,b,(a,0,0))
body('Keel',[(-3620,510),(-3180,670),(-2640,688),(-2100,670),(2290,670),(3250,561),(4700,90)],0)
for i in range(13):
    x=-3010+i*403
    for j in range(16):
        a=j*pi/8
        if (i,j) in [(3,6),(4,6),(4,7),(8,5),(5,6),(1,3)]:continue
        m=2 if j in (0,7,8,15) else 1
        if i in (1,10):m=3
        plate(x,386,712,a+.009,pi/8-.018,m)
        if i<8 and j in (2,3,4,5,6,7):
            rib(x+175,713,a+.18,(255,12,15),0)
            for k in (25,340):rib(x+k,717,a+.11,(18,14,45),0)
    stripe(x-7,716,26,0)
for x in (-3140,-2530,-1020,96,1370):
    stripe(x,738,52,2)
    stripe(x,741,14,3)
for a in (.63,2.44,2.65,1.36,1.78):
    for j in range(5):
        rib(-2700+j*830,742,a,(817,42,38),0,b=6)
        rib(-2700+j*830,766,a,(621,11,18),3 if j==2 else 1)
for i in range(23):
    rib(-1800+i*45,700,2.52,(26,22,210),6)
    rib(-1800+i*45,725,2.52,(8,17,196),3 if i%5==0 else 0)
# Engine shells, recesses, radial nozzle petals, cooling rings and external plumbing.
for y,z,r,x in [(-674,117,316,-4180),(674,117,316,-4180),(0,0,431,-3970)]:
    off=(y,z)
    body('Turbopump',[(x,r),(x+180,r*.91),(x+350,r),(x+650,r),(x+760,r*1.07),(x+1330,r*1.07),(x+1620,r*.71),(x+1920,30)],0,off,48,cap=False)
    body('Bell',[(x+340,15),(x+305,r*.5),(x+130,r*.78),(x,r*.89),(x,r)],6,off,64,cap=False)
    for t in (82,156,223):stripe(x+t,r*(.89-.00087*t),22,3 if t==156 else 0,off)
    for i in range(24):
        a=tau*i/24
        plate(x,225,r+7,a,.242,1 if i%3 else 2,off)
        plate(x+770,530,r*1.07+12,a,.241,1 if i%4 else 3,off)
        rib(x+550,r+12,a,(360,30,24),2,off)
        if i%3==0:rib(x+544,r+32,a,(222,9,11),4,off)
    for t in (285,354,420,685,740,1290):
        stripe(x+t,r*1.1,32,1 if t in (285,740) else 0,off)
    box('Engine pylon',(x+1460,y*.72,z),(520,480,244),2,22)
for i in range(2):
    box('Dorsal fin',(-2720+i*480,0,878-i*80),(500,112,550-i*150),2,25,(0,-.38,0))
    box('Warning bar',(-2710+i*480,0,1140-i*147),(470,117,36),3,6,(0,-.38,0))
for k in range(6):
    box('Transponder',(-490+k*62,86,847),(34,28,325-21*k),0,4,(0,-.34,0))
box('Communications bay',(-310,86,756),(593,292,135),1,34)
for i in range(11):box('Louvre',(-510+i*38,-67,770),(19,21,87),0,3)

# Recessed observation strips and emergency radiators. Real centimetres at export.
for j in range(11):
    x=-2960+j*403
    for angle in (2.82,.32):
        rib(x+180,720,angle,(348,24,63),6,b=1)
        for i in range(8):
            rib(x+35+i*41,733,angle,(26,6,15),7 if (i+j)%6 else 0,b=0)
for j in range(4):
    x=-2560+j*1100
    for side in (-1,1):
        box('Thermal manifold',(x,side*420,710),(735,206,160),0,18)
        for k in range(12):box('Ceramic fin',(x-324+58*k,side*429,816),(32,236,95),2 if k%4 else 1,3,(0,-.27,0))
bpy.context.view_layer.update()
flight={ob:ob.matrix_world.copy() for ob in bpy.context.scene.objects}
# Ice-choked blast wound, folded edges, dead window rows
for ob in list(flight):
    if ob.name.startswith('Spine') and ob.location.y<0 and ob.location.z>0 and rng.random()<.48:
        ob.data.materials[0]=slots[6]
for j in range(42):
    t=tau*j/42
    x=-1020+510*cos(t)
    z=307+194*sin(t)
    y=-math.sqrt(722**2-z*z)
    box('Burst armour',(x,y-40,z),(rng.uniform(48,144),rng.uniform(50,167),88),rng.choice([0,1,6,6]),4,(.4*sin(t),.9*cos(t),rng.uniform(-.45,.45)))
for i in range(5):
    for j in range(13):
        t=j/12
        box('Severed conduit',(-1750+1050*t,-745-67*sin(pi*t),285+i*32-165*sin(pi*t)),(96,17,17),0 if i%2 else 3,4,(0,.46*cos(pi*t),-.18*cos(pi*t)))
# Impact deformation. The bow continues well below the ice.
tilt=Matrix.Translation((0,2290,135))@Matrix.Rotation(.18,4,'Y')@Matrix.Diagonal((2.6,2.12,2.12,1))
bpy.context.view_layer.update()
for ob in list(bpy.context.scene.objects):ob.matrix_world=tilt@ob.matrix_world
# Surviving observation module, clear window and walkable side hatch.
box('Habitat roof',(330,0,356),(2060,792,39),2,14)
for j in range(8):
    box('Frost cap',(-580+j*256,0,381),(250,767,15),5,5)
    box('Shoulder',(-580+j*256,-392,316),(240,33,94),1,7)
for j in range(6):
    x=-590+j*183
    box('Apron',(x,-387,126),(177,17,242),2 if j!=3 else 3,6)
    for z in (40,220):box('Recess',(x,-399,z),(142,13,10),0,2)
for x in (-674,-324,57,411,608,1134,1319):
    box('Jamb',(x,-409,149),(21,50,315),1,4)
box('Window sill',(871,-397,55),(520,33,38),0,4)
box('Window crest',(871,-398,246),(520,35,30),0,4)
for x in (1146,):
    box('Airlock guide',(x,-406,129),(10,16,242),7,2)
box('Airlock locator',(1225,-398,278),(178,24,21),0,3)
for side in [-1,1]:
    for j in range(4):
        box('Cabin end',(-691 if side<0 else 1352,-273+j*183,157),(18,173,308),1,7)
# A snapped outrigger and twisted bracing on the far side.
for j in range(4):
    box('Wing root',(-1480+j*342,2100,440-j*100),(333,1420-j*155,95),1 if j%2 else 2,16,(.22,.08,-.23))
box('Broken spar',(-1980,2390,630),(118,2020,77),3,8,(.35,0,.2))
# Reinforcement between the torn habitat and the keel, plus avalanche debris.
for i in range(9):
    x=-608+210*i
    box('Roof rib',(x,125,411),(36,519,64),0,6)
    box('Roof shield',(x,16,409),(177,404,27),2 if i%3 else 1,7)
    box('Transit pipe',(x,-214,409),(192,55,50),0,11)
for i in range(9):
    box('Heat sink',(-456+i*73,-382,162),(31,58,182),0,6,(0,-.13,0))
    box('Heat sink edge',(-456+i*73,-411,162),(13,9,167),1,2,(0,-.13,0))
for i in range(7):
    box('Cable',(180+i*18,-413,108),(10,16,239),0 if i%3 else 3,3,(0,.16,0))
for i in range(64):
    x=rng.uniform(-5100,345)
    y=-1460+.62*x+rng.choice([-1,1])*rng.uniform(160,550)
    box('Splinter',(x,y,rng.uniform(-13,6)),(rng.uniform(22,156),rng.uniform(12,64),rng.uniform(7,29)),rng.choice([0,1,2,3,6]),2,(rng.uniform(-.32,.32),rng.uniform(-.27,.27),rng.uniform(-.4,1.1)))
# The escape gallery is suspended from the ship's keel on reinforced pressure collars.
for x in (-515,-118,279,676,1073,1410):
    box('Compression arch',(x,330,443),(94,1380,126),2,18,(.13,0,0))
    box('Arched shoulder',(x,488,585),(121,630,102),1,19,(.6,0,0))
    box('Abutment',(x,472,252),(152,180,540),0,22)
    box('Collar plate',(x,12,430),(107,590,36),1,8)
for y,z in ((529,517),(647,559),(784,580)):
    box('Keel shield',(357,y,z),(2190,145,84),2,23)
for j in range(6):
    box('Impact skirt',(-615+j*196,-421,289),(189,72,95),1 if j%3 else 3,12,(.26,0,0))

# The lock was sheared sideways; a 1.30 m route down the centre is left clear.
for side in (-1,1):
    x=1221+side*123
    for i in range(5 if side==1 else 3):
        y=-439-70*i
        box('Buckled wall',(x+side*3*i,y,119),(26,73,262),[2,0,1,6,2][i],5,(.018*i,-side*.024*i,side*.05*i))
        box('Bent rib',(x,y+21,127),(51,14,257),0 if i%2 else 1,3,(0,-side*.043*i,.07))
        for h in (23,135,209):box('Latch',(x-side*25,y+22,h),(8,18,15),3 if h==135 else 0,2)
    for i in range(16):
        y=-414-i*31
        z=rng.uniform(10,41)
        box('Gouged edge',(x+side*rng.uniform(-11,39),y,z),(rng.uniform(16,38),35,z*2),rng.choice([0,6,1,5]),2,(.23,rng.uniform(-.52,.49),.3))
    for k in range(3):
        for j in range(12):
            t=j/11
            box('Slack hose',(1221+side*(92+7*k+8*sin(pi*t)),-425-j*27,185+11*k-(60+7*k)*sin(pi*t)-27*t),(6,32,6),0 if k else 3,1,(.7*cos(pi*t),0,.06))
for j in range(7):
    box('Ruptured awning',(1096+42*j,-526-12*j,272-j*3),(41,213+21*j,29),1 if j%3 else 6,3,(.09-.03*j,.07,.023*j))
    box('Shear lip',(1096+42*j,-632-22*j,249+rng.uniform(-7,13)),(38,94,14),0,2,(rng.uniform(.1,.62),0,.08))
for j in range(3):
    box('Broken rail',(1362+17*j,-793-60*j,94-28*j),(16,82,14),3,3,(.44,.1,.25))
box('Crushed footing',(1392,-918,13),(20,27,76),0,3,(0,.35,0))
box('Surviving marker',(1333,-776,146),(12,14,92),7,2,(0,-.12,0))
box('Threshold',(1221,-575,-12),(243,416,23),0,3)
box('Ramp',(1221,-883,-34),(248,234,34),2,3,(.15,0,.025))
for k in range(15):
    if k in (6,10,11):continue
    box('Warped grating',(1221,-420-k*24,1),(rng.uniform(141,196),9,3),1 if k%3 else 6,1,(0,.02,rng.uniform(-.045,.045)))
for i in range(28):
    x=rng.choice((1025,1440))+rng.uniform(-61,61)
    box('Snow shelf',(x,-760+rng.uniform(-258,75),12),(rng.uniform(38,105),rng.uniform(50,151),rng.uniform(32,108)),5,12,(.37,.21,rng.random()))
for i in range(10):
    box('Crush girder',(-652+i*315,526,781-i*35),(120,551,149),2 if i%3 else 3,7,(.66,-.08,.04))
ship=set(bpy.context.scene.objects)
for j in range(7):
    box('Flayed panel',(-85+j*28,0,12+abs(j-3)*4),(25,112+rng.random()*47,13),1 if j%4 else 3,3,(rng.uniform(-.12,.19),0,.03))
for s in (-1,1):box('Cross section',(0,s*49,6),(224,11,17),0,2)
scrap=set(bpy.context.scene.objects)-ship
body('Torn coupling',[(-65,87),(-55,95),(-35,95),(-29,77),(50,77),(58,90),(68,90)],2,n=26,arc=5.4,cap=False)
for j in range(16):rib(0,81,j*.32,(141,12,12),1 if j%3 else 3)
coupling=set(bpy.context.scene.objects)-ship-scrap
bpy.context.scene.unit_settings.scale_length=.01
deps=bpy.context.evaluated_depsgraph_get()
for name,objects in [('Flight',flight),('Wreck',ship),('Panel',scrap),('Coupling',coupling)]:
    with (root/'Content/Geometry'/(name+'.meshbin')).open('wb') as f:
        for obj in sorted(objects,key=lambda o:o.name):
            ob=obj.evaluated_get(deps);mesh=ob.to_mesh();mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                data=[slots.index(obj.data.materials[0])]
                for idx in reversed(tri.vertices):data.extend((Matrix.Diagonal((2.6,2.12,2.12,1))@flight[obj] if name=="Flight" else ob.matrix_world)@mesh.vertices[idx].co)
                f.write(struct.pack('<I9f',*data))
            ob.to_mesh_clear()
        print(name,len(objects),f.tell()//40)
for ob in scrap:ob.location.y-=1200
for ob in coupling:ob.location.y-=1600
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Wreck.blend'))
