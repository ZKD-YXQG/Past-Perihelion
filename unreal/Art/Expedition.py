"""Modular equipment for the ice traverse. Run from Blender, dimensions in cm."""
from pathlib import Path
art=Path(__file__).parent
# Reuse the same bevelled section, pressure fittings and material slots as the ship.
exec(compile((art/'Ark.py').read_text(encoding='utf-8-sig').split('# Spine runs')[0],'Asteria tools','exec'))
stage='site'
def kit(s):
    global name
    name='Site'+s
def rim(p,r,ax,h,t,m,n=20,span=tau):
    k=V(ax).normalized();a=k.orthogonal().normalized();b=k.cross(a)
    def section(i):
        u=i*span/n
        return [V(p)+k*o+(a*cos(u)+b*sin(u))*R for R,o in ((r-t,-h/2),(r,-h/2),(r,h/2),(r-t,h/2))]
    for i in range(n):join(section(i),section(i+1),m)
def lcd(x,y,z,w,h):
    box((x,y,z),(w,8,h),6,3)
    box((x,y-5,z),(w-6,2,h-6),11)
    for i in range(9):
        v=rng.uniform(.11,.61)*h
        box((x+(i-4)*.091*w,y-6.5,z-h*.29+v/2),(w*.063,1,v),7 if i!=7 else 4)
    box((x,y-6.5,z+h*.34),(w*.82,1,1.4),7)
def tank(x,y,z,r,H,c=1):
    pipe((x,y,z),(x,y,z+H),r,c,16)
    for t in (.06,.21,.82,.94):pipe((x,y,z+t*H),(x,y,z+t*H+4),r+2.4,0 if t<.8 else 3,16)
    pipe((x,y,z+H),(x,y,z+H+8),r*.26,6)
    pipe((x-r*.34,y,z+H+7),(x+r*.34,y,z+H+7),3.3,3)
def base(w,d,h,t=3):
    box((0,0,h/2-15),(w,d,h+30),2,13)
    box((0,0,h-5),(w+5,d+5,9),t,3)
    for s in (-1,1):
        for k in (-1,1):
            beam((s*(w*.45),k*d*.46,h-3),(s*(w*.61),k*d*.57,-24),11,15,0,3)
    for i in range(8):box(((i-3.5)*w*.078,-d*.51,h*.44),(w*.042,4,h*.39),6,1,(0,.23,0))
def cable(a,b,sag,r,m=6):
    path([V(a).lerp(V(b),k/10)+V((0,0,-sag*sin(k*pi/10))) for k in range(11)],r,m,6)
def beacon(p,c=4):
    x,y,z=p
    for off,wd,r,m in [(0,11,9,6),(11,14,6,c),(25,3,8,1)]:
        pipe((x,y,z+off),(x,y,z+off+wd),r,m,10)
def leg(a,b,h):
    for k in range(3):
        q=k*tau/3
        beam(V(a)+V((cos(q),sin(q),0))*h,V(b)+V((cos(q),sin(q),0))*h,7,6,1 if k else 3,2)
    n=int(max(1,(V(b)-V(a)).length/(h*2.8)))
    for j in range(n):
        for k in range(3):
            q=k*tau/3
            start=V(a).lerp(V(b),j/n);end=V(a).lerp(V(b),(j+1)/n)
            pipe(start+V((cos(q)*h,sin(q)*h,0)),end+V((cos(q+tau/3)*h,sin(q+tau/3)*h,0)),2,0)
def dish(p,r,axis):
    normal=V(axis).normalized()
    a=normal.orthogonal().normalized();b=normal.cross(a)
    def point(j,q):return V(p)+q*r*(a*cos(j*tau/32)+b*sin(j*tau/32))+normal*r*q*q*.37
    for j in range(32):
        if j in (8,9,10,28):continue
        for i in (.04,.35,.67):
            q=i+.31
            f=[point(j,i),point(j+1,i),point(j+1,q),point(j,q)]
            join(f,[v-normal*4 for v in f],1 if j not in (6,7,13,14) else 3)
        beam(point(j,.99),point(j+1,.99),6,5,2)
        if j%4==0:beam(V(p)-normal*13,point(j,.99)-normal*5,6,7,0)
        if j%11==0:pipe(point(j,.87),V(p)+normal*.69*r,2.3,2)
    pipe(V(p)+normal*.59*r,V(p)+normal*.79*r,9,3,12)
kit('Uplink')
base(159,117,73)
box((0,7,108),(117,93,79),8,9)
lcd(0,-42,111,78,38)
leg((0,15,144),(-71,24,311),28)
dish((-71,24,311),143,(.76,-.17,.72))
pipe((43,21,121),(44,26,291),3.3,2)
beacon((44,26,291))
cable((44,26,242),(-71,24,311),92,3)
for i in range(3):cable((12*i-24,12,137),(-82,14+i*6,301),117-i*23,2.7,3 if i==1 else 6)
kit('Cell')
base(237,121,49)
for i in range(3):
    x=71*(i-1)
    tank(x,3,44,31,152,1 if i!=1 else 3)
    pipe((x,3,203),(x,12,224),8,8)
    for j in range(5):
        pipe((x,12,217+j*9),(x,12,221+j*9),16,2)
    cable((x,12,259),(x+67,12,237),57,3.4,6)
    box((x,-42,74),(49,13,63),2,6)
    box((x,-50,89),(19,3,8),7 if i==1 else 4)
box((0,13,124),(253,18,39),8)
for k in (-1,1):
    beam((135*k,0,-26),(106*k,0,197),16,17,1,4)
    beam((135*k,0,-28),(106*k,65,33),19,14,0)
    path([(110*k,-11,164),(133*k,40,145),(159*k,91,49),(212*k,128,-17)],8,6)
lcd(0,-53,70,42,29)
digits((0,-32,144),29,'62',0)
beacon((109,0,197))

# A belly section of the lifeboat doubles as a windbreak. The emergency
# inverter fits between the surviving half-frames. Negative Y is the entry.
kit('Refuge')
def arch(i,d,y):
    a=i*pi/12
    return V((cos(a)*d,y,sin(a)*d*.87+69))
for j in range(5):
    y=-128+j*119
    for i in range(12):
        if (j==0 and 5<i<11) or j==1 and i==7:continue
        a=arch(i,345,y)
        beam(a,arch(i+1,345,y),17,23,1 if j else 3,4)
        if j<4 and not (j==0 and i in (4,6,7,8)):
            b=arch(i+1,338,y)
            faces=lambda d:[arch(i,d,y),arch(i+1,d,y),arch(i+1,d,y+116),arch(i,d,y+116)]
            join(faces(348),faces(358),3 if j==1 or i in (2,9) else 2)
            if 3<i<9 and j in (2,3):
                beam(arch(i,362,y),arch(i+1,362,y),109,9,5)
    for side in (0,12):
        beam(arch(side,345,y),arch(side,345,y)-V((0,0,108)),23,23,1)
        if j<4:beam(arch(side,345,y),arch(side,345,y+119),16,38,0)
for s in (-1,1):
    box((s*326,111,20),(36,511,149),2,12)
    beam((s*318,-130,88),(s*318,296,88),11,7,10)
    cable((s*312,-88,174),(s*260,285,233),105,3,3)
    tank(s*210,245,-9,45,234,1)
    pipe((s*211,244,236),(s*171,171,168),8,0)
    box((s*219,269,97),(186,53,287),2,17)
    beam((s*117,254,-36),(s*119,254,259),19,32,3,4)
    box((s*118,230,129),(7,8,154),7)
    beam((s*123,250,239),(s*76,245,314),18,14,8)
    for j in range(3):box((s*(152+j*59),239,108),(39,5,204),8,4)
    box((s*274,-59,48),(40,59,116),0,7)
    for j in range(11):box((s*252,-58,14+8*j),(4,43,4),10)
for j in range(6):beam(arch(j+3,320,324),arch(j+4,320,324),55,73,3,6)
base(133,81,47)
box((0,20,111),(118,62,129),1,14)
lcd(0,-13,136,84,48)
for j in range(4):box((36-j*23,-13,78),(14,12,39),3 if j%2==1 else 6,4)
digits((0,237,273),42,'04',1)
box((0,246,282),(238,12,75),2,5)
leg((288,252,157),(283,267,545),16)
beacon((283,267,545))
cable((283,267,531),(0,261,272),78,3.5)
kit('Cache')
base(192,166,94,1)
for i in range(7):
    box((27*(i-3),0,99),(24,151,18),3,6)
for x in (-67,67):
    box((x,0,104),(15,179,15),0,3)
    for y in (-86,86):
        box((x,y,44),(15,12,119),0,3)
        box((x,y*1.11,75),(19,9,28),1,3)
digits((0,-85,57),46,'14',1)
for x in (-44,0,44):
    box((x,7,127),(40,67,33),1,5)
    box((x,-28,132),(31,4,9),7)
box((8,87,162),(166,13,124),2,6,(-.19,0,0))
lcd(6,73,163,81,53)
for s in (-1,1):beam((93*s,-15,108),(85*s,103,189),9,8,0)
pipe((98,78,57),(111,112,317),4,1)
beacon((111,112,317))
kit('Mast')
base(192,157,72)
leg((0,0,61),(42,-37,592),64)
leg((42,-37,592),(290,88,1105),37)
for x,y,z in [(42,-37,592),(244,61,1003)]:
    beam((x-162,y,z),(x+140,y,z+49),19,31,3,6)
    for s in (-1,1):
        d=V((x+145*s,y,z+24+s*21))
        beam(d-V((10,3,55)),d+V((12,3,60)),12,15,1)
        for j in range(6):beam(d+V((0,2,j*18-41)),d+V((71*s,8,19+j*18-41)),7,6,8)
    cable((x-144,y,z),(0,-42,74),53,3.2)
beacon((290,88,1105))
dish((171,22,825),201,(-.32,-.85,.71))
dish((28,-71,369),105,(.29,-.77,.54))
box((0,-78,109),(96,49,91),8,9)
lcd(0,-102,126,74,31)
for s in (-1,1):beam((0,0,379),(328*s,176,-29),18,18,0,4)
kit('Pump')
base(162,132,41)
pipe((-111,0,102),(111,0,102),55,8,20)
for x in (-107,-82,-52,27,71,105):
    pipe((x-6,0,102),(x+6,0,102),61,3 if x in (27,-82) else 2,20)
for x in (-78,-60,-42,-24):
    box((x,-52,106),(11,29,61),1,3)
tank(54,0,140,27,111,3)
path([(-88,0,148),(-88,0,187),(-58,0,217),(54,0,217)],7,6)
rim((-86,0,194),32,(0,0,1),5,6,3,16)
for i in range(3):pipe((-86,0,194),(-86+32*cos(tau*i/3),32*sin(tau*i/3),194),2.2,3)
lcd(32,-66,93,57,31)
kit('Rocks')
for j in range(14):
    a=j*2.43
    t=31*sqrt(j+.4)
    r=rng.uniform(28,62)
    h=rng.uniform(45,187) if j>0 else 269
    p=V((cos(a)*t,sin(a)*t,-63))
    d=V((rng.uniform(-39,39),rng.uniform(-33,33),h+61))
    def poly(q,b):
        return [p+d*q+V((cos(i*tau/6)*r*b,sin(i*tau/6)*r*b,r*.3*cos(i*tau/6))) for i in range(6)]
    join(poly(0,1.23),poly(.84,1),5 if j%3 else 8)
    join(poly(.84,1),poly(1,rng.random()*.82+.1),5)
kit('Spar')
for i in range(2):
    x=i*71
    leg((-520,136+x,-36),(329,-71+x,116),26)
for j in range(5):
    beam((-318+j*146,128-j*29,43+j*20),(-274+j*146,214-j*32,61+j*19),31,22,3)
rim((217,-12,119),125,(1,-.2,0),32,21,1,24,pi*1.39)
for i in range(5):
    beam((51+i*33,22,82),(61+i*29,173,111),56,8,11)
    cable((53+i*32,21,82),(302,-77,147),55+i*9,4,6)
kit('Journal')
base(71,48,41)
box((0,0,57),(58,44,47),3,7)
lcd(0,-22,61,41,24)
for s in (-1,1):
    beam((s*29,0,70),(s*29,0,92),5,5,0,2)
    box((s*22,-28,34),(11,6,23),1,2)
beam((-29,0,92),(29,0,92),8,5,8)
pipe((19,21,72),(25,42,158),2,8)
beacon((25,42,158),7)
kit('Pack')
box((0,10,104),(109,36,205),2,11)
box((0,-10,97),(91,7,164),6,3)
for s in (-1,1):
    tank(s*24,-27,47,17,88)
    box((s*46,-14,43),(4,7,38),10)
    beam((s*42,-13,144),(s*42,-8,189),8,7,0,2)
    path([(s*24,-27,139),(s*29,-31,158),(s*17,-39,174),(0,-35,167)],3,8)
box((0,-44,88),(29,12,73),3,4)
lcd(0,-51,109,24,16)
digits((0,-5,190),14,'01',1)
box((0,-9,7),(108,67,14),8,5)
box((0,-15,163),(69,11,3),7)
kit('Fuse')
tank(0,0,-5,29,183,3)
for s in (-1,1):
    pipe((s*41,0,-11),(s*41,0,144),6,0)
    box((s*44,0,144),(18,29,43),2,4)
    cable((s*43,0,143),(0,0,189),33,3.4,6)
rim((0,-36,107),37,(0,1,0),8,4,1,24)
for j in range(5):pipe((0,-39,107),(36*cos(j*tau/5),-39,107+36*sin(j*tau/5)),2.4,1)
beacon((0,0,185))

gallery=art/'DriveBay.py'
exec(compile(gallery.read_bytes(),str(gallery),'exec'))
# Editable grid in Blender, exported at each object's origin.
scene=bpy.context.scene
scene.unit_settings.scale_length=.01
for i,((st,label),(v,f,m)) in enumerate(groups.items()):
    me=bpy.data.meshes.new(label);me.from_pydata(v,[],f);me.update()
    for mat in mats:me.materials.append(mat)
    me.polygons.foreach_set('material_index',m)
    ob=bpy.data.objects.new(label,me);scene.collection.objects.link(ob)
    ob.location=((i%4)*1280,(i//4)*1090,0)
    if label=='SiteWorks':ob.location=(9630,0,0)
    if label=='SiteBulk':ob.location=(9630-840,1824,111)
exp=art/'ExportExpedition.py'
bpy.data.texts.load(str(exp))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(art/'Expedition.blend'))
exec(compile(exp.read_bytes(),str(exp),'exec'))
