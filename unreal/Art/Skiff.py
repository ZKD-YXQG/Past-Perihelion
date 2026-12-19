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

# Six-wheel inspection rover. Forward +X, origin at capsule centre.
def axle(pt,r,w,mat,axis='Y'):
    rot=(pi/2,0,0) if axis=='Y' else (0,pi/2,0) if axis=='X' else (0,0,0)
    bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=r,depth=w,location=pt,rotation=rot)
    o=bpy.context.object;o.name='Drive coupling';o.data.materials.append(slots[mat])
    m=o.modifiers.new('Rim','BEVEL');m.width=min(.4,w*.17);m.segments=2
# A four-duct search aircraft, +X forward, centre at its autopilot.
def oval(loc,size,mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=18,location=loc)
    o=bpy.context.object;o.scale=size;o.data.materials.append(slots[mat])
def ring(loc,r,w,mat):
    bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=w,major_segments=48,minor_segments=8,location=loc)
    bpy.context.object.data.materials.append(slots[mat])
box('Spine',(0,0,0),(61,25,15),0,5)
box('Cowl',(1,0,6),(55,23,10),1,4)
box('Battery',(-4,0,10),(24,18,5),3,1.8)
oval((23,0,-9),(10,10,9),6)
for x,r,m in [(30,6,2),(32,5,0),(33,3.5,7)]:axle((x,0,-9),r,2,m,'X')
for side in (-1,1):
    for j in range(8):box('Vent',(-22+j*3,side*12,2),(1,2,5),6,.2)
    box('Rail',(0,side*13,-15),(41,2,2),0,.6)
    for fore in (-1,1):
        x=fore*27;y=side*34
        box('Strut',(x*.65,y*.57,0),(7,32,6),2,1,(0,0,-side*fore*.52))
        box('Skid',(x*.56,side*12,-9),(3,2,14),1,.5)
        ring((x,y,1),19,2.4,0);ring((x,y,3),19,.9,3 if fore<0 else 1)
        axle((x,y,2),4,8,2,'Z')
        for k in range(3):
            a=k*tau/3
            box('Blade',(x+9*cos(a),y+9*sin(a),3),(16,3,.9),1,.34,(.21,0,a))
        box('Position',(x,y+side*19,1),(8,2,2),7 if fore>0 else 4,.45)
bpy.context.scene.unit_settings.scale_length=.01
deps=bpy.context.evaluated_depsgraph_get()
with (root/'Content/Geometry/Skiff.meshbin').open('wb') as f:
    for obj in bpy.context.scene.objects:
        ob=obj.evaluated_get(deps);mesh=ob.to_mesh();mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            data=[slots.index(obj.data.materials[0])]
            for idx in reversed(tri.vertices):data.extend(ob.matrix_world@mesh.vertices[idx].co)
            f.write(struct.pack('<I9f',*data))
        ob.to_mesh_clear()
    print('Skiff',len(bpy.context.scene.objects),f.tell()//40)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Skiff.blend'))
