import bpy, pathlib
from mathutils import Vector
root=pathlib.Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
palette=[(.045,.08,.11),(.59,.68,.69),(.04,.34,.43),(1,.32,.045),(.28,1,.83)]
mats=[]
for name,rgb in zip(['Basalt','Porcelain','Visor','Rescue','Pulse'],palette):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*rgb,1)
    mats.append(m)
def panel(name,loc,size,slot,r):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
    ob=bpy.context.object
    ob.name=name
    ob.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    ob.data.materials.append(mats[slot])
    mod=ob.modifiers.new('Fillet','BEVEL')
    mod.width=r
    mod.segments=5
# Local -Y is the front. Dimensions in centimetres.
panel('Pressure shell',(0,0,122),(120,94,242),0,27)
panel('Ceramic lid',(0,-28,121),(112,64,228),1,25)
panel('Seal',(0,-53,151),(94,27,139),0,12)
panel('Viewport',(0,-59,151),(81,23,122),2,11)
panel('Chin',(0,-56,53),(92,22,54),0,10)
panel('Release',(0,-68,55),(50,6,9),3,2)
for z in (14,226):
    panel('Dock collar',(0,-4,z),(129,104,20),1,8)
for side in (-1,1):
    panel('Ram',(57*side,-37,113),(12,27,166),0,5)
    for z in (49,176):
        panel('Clamp',(57*side,-42,z),(15,29,22),3,4)
    panel('Status',(55*side,-52,110),(2,5,69),4,2)
for i in range(5):
    panel('Vent',(-28+14*i,-68,39),(8,5,4),1,1)

import math,struct
def barrel(loc,r,d,slot,front=False,n=24):
    bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=d,location=loc,rotation=(math.pi/2 if front else 0,0,0))
    ob=bpy.context.object
    ob.name='Coupler'
    ob.data.materials.append(mats[slot])
    mod=ob.modifiers.new('Machined rim','BEVEL')
    mod.width=min(.42,r*.12,d*.16)
    mod.segments=2
def hose(pts,r,slot):
    curve=bpy.data.curves.new('Coolant','CURVE')
    curve.dimensions='3D'
    curve.bevel_depth=r
    curve.bevel_resolution=3
    curve.resolution_u=8
    spl=curve.splines.new('BEZIER')
    spl.bezier_points.add(len(pts)-1)
    for p,v in zip(spl.bezier_points,pts):
        p.co=v
        p.handle_left_type=p.handle_right_type='AUTO'
    ob=bpy.data.objects.new('Return line',curve)
    bpy.context.collection.objects.link(ob)
    curve.materials.append(mats[slot])
for s in [-1,1]:
    barrel((s*61,-49,121),3.8,162,1)
    for z in (45,61,166,187,203):
        barrel((s*61,-49,z),5.7,6,0)
        barrel((s*61,-49,z+3),5.4,1.3,3)
    for z in (57,176):
        hose([(s*62,-51,z),(s*70,-46,z+7),(s*71,-20,z+13),(s*56,-7,z+20)],2.2,0)
    hose([(s*50,-40,215),(s*58,-34,251),(s*45,-2,265),(s*38,19,299),(s*39,20,314)],3,0)
    for z in (22,72,91,128,165,200,226):
        barrel((s*43,-65,z),2.45,2,0,True)
        barrel((s*43,-66.2,z),1.48,1,1,True,6)
    panel('Inner gasket',(s*39,-69,153),(2,3,101),0,.8)
    panel('Lock grip',(s*34,-69,54),(4,6,29),1,1)
    for z in (39,69):panel('Grip mount',(s*34,-68,z),(8,8,5),0,1)
for i in range(9):
    panel('Heat exchanger',(-24+6*i,-58,224),(3,6,12),0,1)
    panel('Vent fin',(-24+6*i,-61,224),(1,1,10),1,.25)
for z in (97,204):
    panel('Viewport rim',(0,-70,z),(64,2,2),0,.5)
for i in range(7):
    panel('Telemetry',(-24+i*4,-71,113),(2,1,3+i%3),4 if i<4 else 0,.35)
panel('Readout',(0,-71,186),(46,1,1),4,.2)
panel('Latch inset',(0,-71,55),(34,2,5),0,.8)
for i in range(6):panel('Anti slip',(-11+i*4,-72,55),(1,1,4),1,.2)
for s in [-1,1]:
    for z in (9,21,231):
        panel('Docking band',(0,-56,z),(101,2,2),0,.6)
    panel('Foot',(s*43,-32,7),(31,73,14),0,4)
pod=set(bpy.context.scene.objects)
# Wall-mounted service terminal. Front faces -Y.
panel('Frame',(0,0,0),(85,13,99),0,6)
panel('Alloy face',(0,-6,0),(77,7,93),1,4)
panel('Gasket',(0,-10,9),(67,5,55),0,3)
panel('Display',(0,-13,9),(62,3,48),2,2)
for i in range(12):
    h=5+13*abs(math.sin(i*.7))
    panel('Scope',(-24+i*4.2,-15,3+h/2),(2,.6,h),4 if i<8 else 3,.2)
for i in range(3):panel('Bus',(-9+i*3,-15,26+i*2),(34+i*6,.8,1),4,.2)
for i in range(6):
    barrel((-26+i*10,-11,-28),4,6,0,True)
    barrel((-26+i*10,-15,-28),2.7,4,3 if i%2 else 4,True)
for s in (-1,1):
    for z in (-41,41):barrel((s*34,-10,z),1.6,2,0,True,6)
    hose([(s*30,0,-40),(s*30,0,-69),(s*22,4,-88),(s*24,10,-120)],2.3,0)
bpy.context.scene.unit_settings.scale_length=.01
deps=bpy.context.evaluated_depsgraph_get()
dest=root/'Content'/'Geometry'
dest.mkdir(exist_ok=True)
for name,objects in [('Pod',pod),('Terminal',set(bpy.context.scene.objects)-pod)]:
    with (dest/(name+'.meshbin')).open('wb') as f:
        for obj in sorted(objects,key=lambda o:o.name):
            ob=obj.evaluated_get(deps)
            mesh=ob.to_mesh()
            mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                data=[mats.index(obj.data.materials[0])]
                for idx in tri.vertices:
                    v=ob.matrix_world@mesh.vertices[idx].co
                    data.extend([-v.x,v.y,v.z])
                f.write(struct.pack('<I9f',*data))
            ob.to_mesh_clear()
        print(name,len(objects),f.tell()//40)
for ob in set(bpy.context.scene.objects)-pod: ob.location.x+=220
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Frost.blend'))
