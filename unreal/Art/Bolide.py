"""Low-altitude meteoroid, baked as a single fractured basalt mass."""
import bpy, math, struct, pathlib
from mathutils import Vector, noise
root=pathlib.Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=5,radius=1)
ob=bpy.context.active_object
ob.name='K-74 / leading fragment'
m=ob.data
for v in m.vertices:
    d=v.co.normalized()
    h=sum(noise.noise(d*freq,noise_basis='PERLIN_ORIGINAL')*strength for freq,strength in [(2,.34),(6,.16),(14,.08),(44,.042)])
    h-=.19*math.exp(-22*(d-Vector((.58,-.7,.4))).length_squared)
    v.co=Vector((min(.82,d.x)*627,d.y*467,d.z*564))*(1+h)
m.update()
with open(root/'Content/Geometry/Bolide.meshbin','wb') as f:
    for tri in m.polygons:
        slot=6 if noise.noise(tri.center*.009)<.1 else 0
        f.write(struct.pack('<I9f',slot,*(x for i in reversed(tri.vertices) for x in m.vertices[i].co)))
bpy.context.scene.unit_settings.scale_length=.01
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Bolide.blend'))
