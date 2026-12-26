"""Unstaged wreckage from Asteria. Centimetres in the same impact frame as the level."""
from pathlib import Path
art=Path(__file__).resolve().parent
exec(compile((art/'Expedition.py').read_text('utf-8-sig').split("kit('Uplink')")[0],'Asteria hardware','exec'))
def mark(p,c=4):
    x,y,z=p
    box(p,(36,18,12),6,4)
    for i in (-1,0,1):box((x+i*9,y-9,z+2),(6,3,5),c if i<1 else 7,.7)
def transform(pitch,roll,offset,yaw=0):
    pts=groups[stage,name][0];matrix=Euler(tuple(map(rad,(roll,pitch,yaw)))).to_matrix()
    pts[:]=[matrix@V(p)+V(offset) for p in pts]
def scatter(radius=154,count=21):
    for _ in range(count):
        a=rng.uniform(0,tau);x=cos(a)*rng.uniform(.5,1.45)*radius;y=sin(a)*rng.uniform(.59,1.13)*radius
        w=rng.uniform(14,94);dz=rng.uniform(2,21)
        box((x,y,-3.),(w,rng.uniform(6,44),dz),rng.choice([6,8,0,1,5,5,5]),min(3,dz*.31),
            (rng.uniform(-.21,.31),rng.uniform(-.24,.28),rng.uniform(-.47,.46)))
    for j in range(6):
        x,y=rng.uniform(-1,1)*radius,rng.uniform(-.61,.61)*radius
        beam((x,y,3),(x+78,y+7,rng.uniform(-12,11)),4,8,rng.choice([1,0,3]),.91)
def loose_ends(p,n=9):
    for j in range(n):
        q=V(p)+V((rng.uniform(-23,20),rng.uniform(-7,8),rng.uniform(-18,12)))
        path([q,q+V((34,7,-3)),q+V((rng.uniform(29,66),rng.uniform(-14,13),-27)),q+V((rng.uniform(17,78),-11,-rng.uniform(36,80)))],rng.uniform(1.1,3.1),rng.choice([0,6,6,3]))
def skin(p,q,r,material,lips=True):
    a,b=V(p),V(q);v=(b-a).normalized()
    pipe(a,b,r,material,36)
    for i in (0.,.051,.36,.76,.92,.98):
        point=a.lerp(b,i)
        pipe(point,point+v*(3.5 if i else 11),r+4,3 if i==.76 else 0,32)
    if lips:
        pipe(b,b+v*6,r*.82,6,32)
        pipe(b+v*6,b+v*12,r*.31,2,24)
        for j in range(18):
            u=v.orthogonal().normalized()
            q=b+(u*cos(tau*j/18)+v.cross(u)*sin(tau*j/18))*r*.93
            pipe(q,q+v*2,1.14,1,8)
def capsule(a,y,depth):
    # Each petal has a different failure line, but an unbroken interior passage.
    x=depth*cos(a);z=depth*.86*sin(a)
    return V((x+.115*y,y,z+52.-.17*y-abs(x)*.011))
kit('DropSection')
for i in range(19):
    a=-.18+i*(pi+.36)/19
    front=rng.uniform(-254,-136) if 3<i<15 else rng.uniform(-170,-104)
    if i in (6,7,8,12):front=rng.uniform(-55,13)
    for j in range(4):
        lo=front+(233-front)*j/4
        hi=front+(233-front)*(j+1)/4
        def patch(q,z):return [capsule(a+x,q,z+t) for x,t in ((.001,0),(.001,9),(.182,9),(.182,0))]
        join(patch(lo,302),patch(hi-1.5,302),1 if i not in (2,14,15,17) else 3)
        join(patch(lo,288),patch(hi-1.5,288),8 if (i+j)%5 else 2)
        if j==0:
            strip=[capsule(a+.077,lo,300),capsule(a+.065,lo-rng.uniform(32,88),rng.uniform(270,368))]
            beam(*strip,6,10,0,1.)
    for y in [42,191]:
        if y>front:
            join([capsule(a+u,y+v,r) for u,r,v in [(0,270,0),(.181,270,0),(.181,296,0),(0,296,0)]],
                 [capsule(a+u,y+13,r) for u,r in [(0,270),(.181,270),(.181,296),(0,296)]],2)
for i in range(12):
    a=.09+i*.241
    lo=capsule(a,-111,288)
    end=capsule(a+.11,rng.uniform(-242,-154),rng.uniform(223,337))
    cable(lo,end,18,3.4,0 if i%2 else 3)
for i in range(-2,3):
    x=i*89
    box((x,244,42),(87,28,301-abs(i)*58),8,10,(-.13,.02*i,.06))
    beam((x-43,201,-16),(x-41,238,195-abs(i)*25),7,8,0,.68)
box((26,195,78),(136,64,191),0,11,(.12,.07,.03))
lcd(27,149,118,89,51)
for j in range(6):box((-22+j*17,157,66),(9,8,41),3 if j in (0,4) else 6,2)
for i in range(3):tank(123+41*i,165,-17,17,129)
for i in range(7):beam((-232.,123+i*7,144-i*3),(-98,167+i*2,119),3,5,i%3)
mark((34,158,187));loose_ends((147,142,87))
for side in (-1,1):
    beam((240*side,179,77),(342*side,-121,-2),37,24,3,4)
    for j in range(6):box(((294+j*14)*side,-124+j*56,-8),(82,179,39),5,12,(.15,.15*j,.13*j))
scatter(415,41)
kit('Downlink')
box((0,18,5),(171,95,147),2,11)
box((36,4,61),(114,122,61),8,5)
lcd(38,-63,61,82,35)
leg((-41,21,12),(-71,24,184),24)
dish((-71,24,181),133,(.55,-.51,.84))
for i in range(5):cable((-70,24,206),(21+i*6,-31,46),61-i*3,3,3 if i==1 else 6)
loose_ends((-28,-32,117));mark((22,-45,97))
transform(-17,21,(0,0,16));scatter()
kit('ColdStack')
for i in range(3):
    x=79*i-79;skin((x,0,-49),(x,16,159-7*i),31,1 if i!=1 else 3)
    for k in range(4):box((x-15+9*k,-32,71),(4,5,147),2,1)
    cable((x,16,167),(102.,21.,43.),47,3,0)
beam((-131,33,-61),(124,30,94),19,18,2)
box((7,-39,84),(104,29,103),0,5);lcd(7,-55,89,84,46)
mark((13,-29,136));loose_ends((56,-40,75))
transform(19,-9,(0,0,13));scatter(203)
kit('FallenMast')
leg((-51,0,-70),(79,-29,237),47);leg((79,-29,237),(493,43,27),32)
leg((493,43,27),(636,155,-54),21)
for j in (-1,1):
    a=V((72,36*j,176));b=V((124,118*j,142))
    beam(a,b,15,12,3,3);cable(b,(313,38*j,-1),51,3,6)
    for k in range(6):beam(b+V((0,0,-k*16)),b+V((-44,64*j,-k*18)),6,6,1)
box((12,-43,103),(101,51,157),8,7,(.14,.16,.11))
mark((66,-42,199));loose_ends((3,-64,138));scatter(258)
kit('ShearedValve')
for i in range(3):
    skin((-143,i*34-30,65-i*27),(103,i*34-30,78-i*31),13,0 if i!=2 else 3)
    beam((-149,i*34-32,67-i*27),(-185-36*i,i*19,-22),23,12,8)
box((-17,-2,48),(121,111,155),8,13)
box((-27,-43,94),(60,63,132),3,9)
rim((2,-89,117),33,(0,1,0),6,6,3,26)
for i in range(4):pipe((2,-89,117),(2+34*cos(i*pi/2),-89,117+34*sin(i*pi/2)),3,1)
mark((9,0,141));loose_ends((63,0,64));transform(-9,17,(0,0,17));scatter(183)
kit('ProbeCase')
box((4,3,66),(147,78,156),2,12)
for side in (-1,1):
    box((side*62,-47,64),(19,12,125),1,4)
    beam((62*side,15,94),(138*side,44,-55),31,48,8,6)
lcd(0,-45,86,91,40);dish((-30,37,151),81,(.58,-.16,.89))
loose_ends((55,-43,58));mark((13,-17,159));transform(17,16,(0,0,5));scatter(156)
kit('ColdHead')
skin((-257,0,-64),(94,-9,113),61,1)
for j in (-1,1):
    beam((-211,56*j,-68),(125,52*j,102),13,13,2,3)
    cable((58,62*j,108),(-13,71*j,42),39,4,6)
for k in range(14):
    a=tau*k/14
    beam((92,53*cos(a),113+51*sin(a)),(139,54*cos(a),138+50*sin(a)),5,7,0)
box((19,-53,61),(96,47,114),3,5);lcd(31,-78,82,64,27);mark((13,-66,125))
loose_ends((116,7,94));scatter(237)
scene=bpy.context.scene;scene.unit_settings.scale_length=.01
for i,((_,label),(v,f,m)) in enumerate(groups.items()):
    me=bpy.data.meshes.new(label);me.from_pydata(v,[],f);me.update()
    for mat in mats:me.materials.append(mat)
    me.polygons.foreach_set('material_index',m)
    ob=bpy.data.objects.new(label,me);scene.collection.objects.link(ob)
    ob.location=((i%3)*1200.0,(i//3)*990.,0.)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(art/'DriftWreck.blend'))
exec(compile((art/'ExportExpedition.py').read_bytes(),'ExportExpedition.py','exec'))
