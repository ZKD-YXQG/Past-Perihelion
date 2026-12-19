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

def axle(pt,r,w,mat,axis='Y'):
    rot=(pi/2,0,0) if axis=='Y' else (0,pi/2,0) if axis=='X' else (0,0,0)
    bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=r,depth=w,location=pt,rotation=rot)
    o=bpy.context.object;o.name='Drive coupling';o.data.materials.append(slots[mat])
    m=o.modifiers.new('Rim','BEVEL');m.width=min(.4,w*.17);m.segments=2
def oval(loc,size,mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=18,location=loc)
    o=bpy.context.object;o.scale=size;o.data.materials.append(slots[mat])
def ring(loc,r,w,mat):
    bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=w,major_segments=48,minor_segments=8,location=loc)
    bpy.context.object.data.materials.append(slots[mat])
# Pressure suit facing -X, boots at zero. Role colour uses material index 3.
oval((0,0,109),(16,24,30),1)
oval((0,0,86),(14,21,13),0)
box('PLSS',(16,0,113),(18,37,50),2,4)
box('Gasket',(-3,0,90),(28,43,8),0,2)
box('Chest plate',(-13,0,114),(10,35,24),2,4)
box('Harness',(-18,0,119),(2,31,5),3,.7)
box('Sensor',(-19,4,111),(2,14,6),0,.8)
for i in range(3):box('Oxygen',(-20,9-i*4,111),(1,2,3),7,.2)
for j in [-1,1]:
    y=12*j
    oval((0,y,67),(11,11,23),1)
    oval((-1,y,46),(10,11,10),0)
    box('Knee',(-9,y,46),(6,15,15),2,2)
    oval((0,y,29),(10,10,20),1)
    for z in (17,20,36,53,74):axle((0,y,z),10.6,2,3 if z==36 else 0,'Z')
    box('Boot',(-4,y,8),(29,20,15),0,4)
    box('Sole',(-4,y,2),(31,21,4),6,1)
    box('Tool',(2,y*1.77,71),(16,6,18),2,1.6)
    oval((0,j*26,125),(12,10,13),3)
    oval((-1,j*28,111),(9,9,17),1)
    oval((-1,j*29,98),(8,8,8),0)
    arm=oval((-6,j*29,88),(8,8,14),1)
    bpy.context.object.rotation_euler.y=.28
    axle((-10,j*29,78),8,5,3,'Z')
    oval((-12,j*29,71),(6,7,10),0)
    oval((-16,j*25,73),(4,3,6),6)
for z in (134,137,140):axle((0,0,z),16,2.7,0 if z==137 else 2,'Z')
oval((0,0,157),(18,18,19),1)
oval((-5,0,157),(16,17,16),0)
oval((-8,0,157),(14,16,13),6)
for j in [-1,1]:
    axle((0,18*j,156),7,4,2)
    axle((0,20*j,156),4,1,3)
    box('Helmet light',(-12,12*j,168),(5,6,3),7,1)
box('Rim',(-15,0,145),(7,24,4),2,1)
bpy.context.scene.unit_settings.scale_length=.01
deps=bpy.context.evaluated_depsgraph_get()
with (root/'Content/Geometry/Survivor.meshbin').open('wb') as f:
    for obj in bpy.context.scene.objects:
        ob=obj.evaluated_get(deps);mesh=ob.to_mesh();mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            data=[slots.index(obj.data.materials[0])]
            for idx in reversed(tri.vertices):data.extend(ob.matrix_world@mesh.vertices[idx].co)
            f.write(struct.pack('<I9f',*data))
        ob.to_mesh_clear()
    print('Survivor',len(bpy.context.scene.objects),f.tell()//40)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Survivor.blend'))
