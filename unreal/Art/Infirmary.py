"""Medical deck and thermal station assets. All units in centimetres."""
from pathlib import Path
art=Path(__file__).resolve().parent
exec(compile((art/'Expedition.py').read_text(encoding='utf-8-sig').split("kit('Uplink')")[0],'Equipment','exec'))
kit('Manifold')
base(173,116,51)
for j in (-1,1):
    tank(j*71,3,47,18,134,1)
    for z in [64,84,122,149]:box((71*j,2,z),(41,47,5),2,2)
    pipe((j*48,17,170),(j*48,26,229),4.3,0)
    pipe((j*42,7,212),(j*42,-23,217),5,8)
box((0,8,110),(109,81,123),2,9)
lcd(0,-32,142,84,43)
for i in range(9):box(((i-4)*8,-41,112),(5,11,6),7 if i==1 else 3 if i==6 else 8)
rim((0,-42,78),(27),(0,1,0),9,7,3,22)
pipe((0,-32,78),(0,-59,78),6.,6,18)
for j in range(4):pipe((0,-48,78),(23*cos(j*pi/2),-48,78+23*sin(j*pi/2)),3,1)
box((0,11,219),(105,28,19),2,4)
box((0,-4,215),(97,3,7),10,2)
beacon((44,9,229))
kit('Gate')
for side in [-1,1]:
    box((side*115,1,125),(18,19,251),2,5)
    box((side*110,-11,146),(6,7,144),7,1)
    for i in range(9):box((side*114,-13,32+i*22),(12,8,7),8 if i%3 else 3,2)
box((0,-4,238),(211,9,18),8,1)
for i in range(24):box(((i-11.5)*7.7,-11,238),(3,7,13),3,0,(0,.386,0))
kit('Medic')
box((0,0,52),(142,77,108),2,7)
box((0,-32,56),(136,28,51),6,4)
for j in range(26):box(((j-12.5)*4.7,-49,56),(1.7,9,44),8,0,(0,-.07,0))
box((0,2,111),(159,99,13),1,3)
box((0,11,154),(145,31,86),8,5)
lcd(0,-6,153,126,66)
for j in range(17):box(((j-8)*7.9,-29,119),(5.26,16,4),7 if j in [4,11] else 3 if j==12 else 6,1)
for j in [-1,1]:
    pipe((j*72,1,117),(j*72,1,201),3,5)
    beacon((j*72,1,201),7)
kit('Bore')
base(208,142,64)
tank(0,3,62,41,131)
for j in [-1,1]:
    leg((j*96,0,45),(j*48,0,399),13)
    cable((0,12,224),(j*42,13,289),44,3,6)
    beam((j*54,0,315),(j*187,119,-8),9,9,0)
for z in [89,168,244,308,367]:
    rim((0,0,z),54,Z if 'Z' in globals() else (0,0,1),12,7,8)
pipe((0,0,43),(0,0,477),9,3,24)
box((0,0,405),(136,65,42),8,5);box((0,-33,405),(96,6,17),10)
beacon((0,0,477))
lcd(0,-75,107,88,55)
kit('Research')
base(175,129,78)
for side in [-1,1]:
    for j in (-1,1):tank(59*side,34*j,72,21,71,2)
    box((side*56,0,153),(54,103,13),3,4)
lcd(0,-62,114,77,42)
leg((0,37,66),(0,35,238),13);dish((0,35,248),83,(-.29,-.4,.88))
beacon((-56,0,159))
kit('Ward')
# Deck-local bays, built around the two straight interaction paths.
for i in range(10):
    x=1559+292*i
    for y in [1538,2297]:
        box((x,y,462),(284,349,25),0,9);box((x,y,444),(232,219,24),2,5)
        box((x,y,426),(201,147,12),1,4)
        for j in [-1,1]:box((x,y+j*69,417),(186,9,6),7,1)
    for y in [997,2908]:
        if y<1000 and 1940<x<2360:continue
        box((x,y,192),(272,25,348),1,7)
        for side in [-1,1]:
            box((x+side*133,y,204),(14,46,421),6,4)
            box((x+side*133,y,225),(6,51,196),7,1)
        for k in range(7):box((x+(k-3)*33,y,361),(16,41,44),2,1,(0,.41,0))
    for y in [1227,2151,2586]:
        box((x,y,3),(261,5,2),8)
        box((x-47,y,4),(136,3,2),7 if i%3 else 3)
    for y in [1240,2640]:
        beam((x,y,474),(x,951 if y==1240 else 2929,296),35,29,2,8)
for j in range(6):
    x=1441+46*j
    pipe((x,1086,397),(x,2857,398),14,0 if j%2 else 8)
    pipe((4411-x+1422,1086,392),(4411-x+1422,2837,392),16,6 if j%2 else 1)
for y in [1154,1493,1744,2048,2339,2621]:
    for x in [1443,4300]:
        box((x,y,176),(35,201,312),2,8)
        for z in [89,153,235,311]:
            box((x,y,z),(49,186,46),6,6)
            box((x,y,z),(51,77,8),7 if z==153 else 3)
for i in range(5):
    y=204+i*165
    for side in [-1,1]:
        box((2147+side*138,y,134),(15,21,281),2,4)
        box((2147+side*124,y,149),(7,6,143),7)
    box((2147,y,284),(272,149,34),0)
    box((2147,y,264),(188,16,8),7)
    for side in [-1,1]:box((2147+side*79,y,2),(4,144,1),10)
kit('Nursery')
base(361,99,61,0)
for k in range(3):
    h=57+76*k
    box((0,9,h),(345,84,13),6,3)
    box((0,38,h+34),(347,8,69),2)
    for j in range(8):
        x=(j-3.5)*39
        pipe((x,0,h),(x,0,h+19),14.,2)
        rim((x,0,h+18),15,(0,0,1),3,3,1)
    box((0,12,h+69),(347,73,11),2)
    for j in [-1,1]:pipe((172*j,-32,h),(172*j,-32,h+77),3.,1)
kit('Growth')
for k in range(3):
    h=57+76*k
    box((0,0,h+63),(314,16,2),10)
    for j in range(8):
        x=(j-3.5)*39
        z=h+18
        for g in range(6):
            a=g*tau/6+j
            head=V((x+cos(a)*rng.uniform(7,22),sin(a)*19,z+rng.uniform(14,39)))
            b=V((x,0,z));m=b.lerp(head,.52)+V((0,0,6))
            pipe(b,m,1.14,2,5)
            v=V((sin(a),-cos(a),0))*4.
            hull([b,m+v,head,m-v,m+V((0,0,3))],[(0,1,4),(1,2,4),(2,3,4),(3,0,4),(0,3,2,1)],2)
scene=bpy.context.scene;scene.unit_settings.scale_length=.01
for i,((st,label),(v,f,m)) in enumerate(groups.items()):
    me=bpy.data.meshes.new(label);me.from_pydata(v,[],f);me.update()
    for mat in mats:me.materials.append(mat)
    me.polygons.foreach_set('material_index',m)
    ob=bpy.data.objects.new(label,me);scene.collection.objects.link(ob)
    ob.location=(-2054+i*484,281,0) if label!='SiteWard' else (0,0,0)
    if label in ('SiteNursery','SiteGrowth'):ob.location=(3197,1104,0)
# Bring the hero cassette from the same scene used for the film into the playable ward.
# The baked mesh is supplied in this .blend for standalone edits.
studio=art.parent/'Saved/Reel/vault.blend'
if studio.exists():
    with bpy.data.libraries.load(str(studio),link=False) as (src,dst):
        dst.objects=['Cradle','Isolation tub','Pressure shell','Sun screen','Controller','Loom','Practical','Plenum','Canopy guide']
    for q in dst.objects:
        if q:scene.collection.objects.link(q)
    bpy.context.view_layer.update()
    origin=next(i for i in dst.objects if i and i.name=='Cradle').matrix_world.inverted()
    deps=bpy.context.evaluated_depsgraph_get()
    ids={'Satin trim':8,'Pressure':1,'Ceramic luminaire':7,'Work light':7,'Safety light':4,'Porcelain':1,'Thermal copper':3,'Laminate':11,'Tinted screen':11,'Aqua ink':7,'Phosphor':7,'Titanium':8,'Blued nickel':0,'Graphite':6,'Refractory':6}
    v=[];f=[];mi=[]
    for q in list(dst.objects):
        if q and q.type=='MESH':
            g=q.evaluated_get(deps);m=g.to_mesh()
            off=len(v);v.extend([(origin@g.matrix_world@u.co)*100. for u in m.vertices])
            for face in m.polygons:
                f.append(tuple(off+t for t in face.vertices));mi.append(ids.get(m.materials[face.material_index].name.split('.')[0],2))
            g.to_mesh_clear()
    me=bpy.data.meshes.new('Vault');me.from_pydata(v,[],f);me.update()
    for mat in mats:me.materials.append(mat)
    me.polygons.foreach_set('material_index',mi)
    ob=bpy.data.objects.new('SiteCradle',me);scene.collection.objects.link(ob);ob.location=(2800,2698,0)
    for q in list(dst.objects):
        if q:bpy.data.objects.remove(q,do_unlink=True)
    print('CASSETTE',len(f),'faces',flush=True)
bpy.context.preferences.filepaths.save_version=0
exp=art/'ExportExpedition.py'
bpy.data.texts.load(str(exp))
bpy.ops.wm.save_as_mainfile(filepath=str(art/'Infirmary.blend'))
exec(compile(exp.read_bytes(),str(exp),'exec'))
