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
box('Pressure tub',(0,0,-8),(69,39,22),0,4)
box('Rescue fairing',(0,0,3),(68,42,12),3,4)
box('Battery',(0,0,10),(44,34,6),1,1.8)
for j in range(11):box('Heatsink',(-18+j*3.6,0,13),(2,25,2),2,.4)
parts={}
for s in (-1,1):
    box('Bumper',(35*s,0,-6),(5,49,9),1,1)
    box('Running light',(38*s,0,-4),(2,33,2),7 if s>0 else 4,.4)
    box('Suspension',(0,s*23,-10),(57,5,5),1,1)
    for x in (-27,0,27):
        y=s*29
        axle((x,s*24,-19),4,14,1)
        fixed=set(bpy.context.scene.objects)
        axle((x,y,-20),11,11,6)
        axle((x,y+s*6,-20),8,2,2)
        axle((x,y+s*7,-20),5,1,3)
        for i in range(15):
            a=i*tau/15
            box('Chevron',(x+11*cos(a),y,-20+11*sin(a)),(2.1,12,2.5),0,.37,(0,-a,.12*s))
        for i in range(6):
            a=i*tau/6
            axle((x+3.5*cos(a),y+s*7.6,-20+3.5*sin(a)),.62,1,1)
        for obj in set(bpy.context.scene.objects)-fixed:
            parts[obj.name]=(x,s)
            obj['axle']=x;obj['outboard']=s
    axle((-26,s*14,28),.55,42,0,'Z')
    axle((-26,s*14,49),1,2,4,'Z')
axle((15,0,21),4.7,22,2,'Z')
axle((15,0,28),6,3,1,'Z')
box('Optics',(16,0,38),(14,34,15),1,3)
for s in (-1,1):
    axle((24,s*8,38),6,6,0,'X')
    axle((27.5,s*8,38),4,1.5,7,'X')
for k in range(6):box('Lidar',(-25,0,15+k*1.5),(9,13,.85),2 if k%2 else 7,.2)
bpy.context.scene.unit_settings.scale_length=.01
deps=bpy.context.evaluated_depsgraph_get()
def write(label,include,offset=Vector()):
    dest=root/'Content/Geometry'/(label+'.meshbin')
    with dest.open('wb') as f:
        for obj in bpy.context.scene.objects:
            if not include(obj):continue
            ob=obj.evaluated_get(deps);m=ob.to_mesh();m.calc_loop_triangles()
            for tri in m.loop_triangles:
                data=[slots.index(obj.data.materials[0])]
                for idx in reversed(tri.vertices):data.extend(ob.matrix_world@m.vertices[idx].co-offset)
                f.write(struct.pack('<I9f',*data))
            ob.to_mesh_clear()
        print('TRACK_RIG',label,f.tell()//40)
write('Rover',lambda obj:True)
write('RollingTub',lambda obj:obj.name not in parts)
for side in (-1,1):
    write('WheelL' if side<0 else 'WheelR',lambda obj:parts.get(obj.name)==(0,side),Vector((0,29*side,-20)))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Rover.blend'))
