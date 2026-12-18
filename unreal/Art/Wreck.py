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
# Shattered outer skin around the port breach. Keep the fragments attached to the ribs.
for i in range(16):
    x=-1630+i*72
    width=rng.uniform(31,74)
    top=rng.uniform(420,620)
    y=-math.sqrt(704**2-top**2)
    box('Bent titanium',(x,y-67,top),(width,33,rng.uniform(144,308)),[0,6,1,2][i%4],5,(rng.uniform(-.89,.56),rng.uniform(-.54,.37),.13))
for i in range(5):
    for j in range(13):
        t=j/12
        x=-1750+1050*t
        z=285+i*32-165*sin(pi*t)
        y=-math.sqrt(730**2-z**2)-65*sin(pi*t)
        box('Severed conduit',(x,y,z),(96,17,17),0 if i%2 else 3,4,(0,.46*cos(pi*t),-.18*cos(pi*t)))
for i in range(9):
    rib(-1900+i*260,700,2.99,(200,47,57),1)
# Impact deformation. The bow continues well below the ice.
tilt=Matrix.Translation((0,1190,52))@Matrix.Rotation(.225,4,'Y')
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
for x in (1146,1304):
    box('Airlock guide',(x,-406,129),(10,16,242),7,2)
box('Airlock locator',(1225,-398,278),(178,24,21),7,3)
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
# The pressure door feeds a sheltered gangway rather than opening on the snow.
for x in (1102,1340):
    box('Lock wall',(x,-576,118),(30,361,276),2,10)
    for y in (-455,-572,-686):
        box('Lock rib',(x,y,125),(53,28,274),1,5)
        box('Latch',(x,y,169),(59,31,33),3,4)
    box('Track lamp',(x,-775,131),(16,12,220),7,3)
    box('Rail',(x,-866,61),(15,211,14),3,4,(.16,0,0))
    box('Footing',(x,-926,18),(18,20,95),0,3)
box('Airlock canopy',(1221,-575,270),(308,431,49),1,10)
box('Port lamp',(1221,-791,256),(176,14,7),7,2)
box('Shielded conduit',(1221,-586,242),(86,300,8),0,3)
box('Walk light',(1221,-586,237),(48,264,4),7,1)
box('Threshold',(1221,-575,-12),(243,416,23),0,3)
box('Ramp',(1221,-883,-34),(248,234,34),2,3,(.15,0,0))
for k in range(15):
    box('Anti slip',(1221,-420-k*24,1),(198,9,3),1,1)
for x in (1120,1322):
    box('Guide stripe',(x,-580,3),(7,354,3),3,1)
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
for name,objects in [('Wreck',ship),('Panel',scrap),('Coupling',coupling)]:
    with (root/'Content/Geometry'/(name+'.meshbin')).open('wb') as f:
        for obj in sorted(objects,key=lambda o:o.name):
            ob=obj.evaluated_get(deps);mesh=ob.to_mesh();mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                data=[slots.index(obj.data.materials[0])]
                for idx in reversed(tri.vertices):data.extend(ob.matrix_world@mesh.vertices[idx].co)
                f.write(struct.pack('<I9f',*data))
            ob.to_mesh_clear()
        print(name,len(objects),f.tell()//40)
for ob in scrap:ob.location.y-=1200
for ob in coupling:ob.location.y-=1600
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Wreck.blend'))


