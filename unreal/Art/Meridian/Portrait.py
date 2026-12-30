"""Vehicle turntable proof. It never alters the saved fleet master."""
# SPDX-License-Identifier: MIT
import bpy,sys,math
from pathlib import Path
from mathutils import Vector
from math import radians
args=sys.argv[sys.argv.index('--')+1:]
path=Path(args[0]);path.mkdir(parents=True,exist_ok=True)
which=args[1]
cfg={'Badger':((0,0,2.27),(-12,10,7.15),(13,9,6.81)),
     'Heron':((0,20,1.89),(-12,32,10),(14,30,8.9)),
     'Petrel':((0,40,1.2),(-15,51,10),(16,49,8.9))}
target,a,b=[Vector(p) for p in cfg[which]]
scene=bpy.context.scene
for folder in bpy.data.collections:folder.hide_render=which not in folder.name
scene.render.resolution_x=1280
scene.render.resolution_y=780
scene.render.resolution_percentage=100
scene.render.use_persistent_data=True
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX'
scene.cycles.samples=12
scene.cycles.use_denoising=True
scene.cycles.max_bounces=4
try:
    pref=bpy.context.preferences.addons['cycles'].preferences
    pref.compute_device_type='OPTIX'
    pref.get_devices()
    for d in pref.devices:d.use=(d.type=='OPTIX')
    if any(d.use for d in pref.devices):scene.cycles.device='GPU'
except Exception:pass
world=scene.world;world.color=(.27,.328,.385)
ground=bpy.data.materials.new('Turntable floor')
ground.diffuse_color=(.075,.107,.13,1.)
ground.use_nodes=True
ground.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=ground.diffuse_color
bpy.ops.mesh.primitive_plane_add(size=400,location=(target.x,target.y,-.012 if which!='Petrel' else -1.08))
bpy.context.object.data.materials.append(ground)
for pos,color,e,size in [((-5,-5,8),(.68,.859,1.),1520,7),((7,5,10),(1,.83,.66),1910,9),((-7,3,7),(1,.914,.77),960,3)]:
    bpy.ops.object.light_add(type='AREA',location=target+Vector(pos))
    lamp=bpy.context.object;lamp.data.color=color;lamp.data.energy=e;lamp.data.shape='DISK';lamp.data.size=size
    lamp.rotation_euler=(target-lamp.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add()
camera=bpy.context.object
camera.data.lens=45 if which=='Badger' else 42
scene.camera=camera
for k,loc in enumerate((a,b)):
    camera.location=loc
    camera.rotation_euler=(target-loc).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(path/(which+str(k)+'.png'))
    bpy.ops.render.render(write_still=True)
