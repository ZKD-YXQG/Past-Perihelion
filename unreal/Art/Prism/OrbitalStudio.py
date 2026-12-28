"""Create a packed, editable flight study. Blender 5.1, offline.
Run in a new background process, passing an unused .blend destination after --.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys, os, math
import bpy
from mathutils import Vector as V, Matrix
from math import pi, tau, cos, sin

home=Path(__file__).resolve().parent
ref=home.parent/'Prologue/Camera.py'
if not bpy.app.background or '--' not in sys.argv:
    raise SystemExit('Use Blender in background mode with an unused output path')
destination=Path(sys.argv[sys.argv.index('--')+1]).resolve()
if destination.suffix.lower()!='.blend' or destination.exists():
    raise FileExistsError(destination.name)
destination.parent.mkdir(exist_ok=True,parents=True)
scope={'__file__':str(ref)}
prior=sys.argv
sys.argv=['blender','--','wake','1920','32','1']
try:
    exec(compile(ref.read_bytes().split(b'\nscene()\n')[0],str(ref),'exec'),scope)
finally:
    sys.argv=prior
scope['scene']()
load=scope['load']
load('Machinery')
load('SurfaceFinish')
s=scope['s'];cam=scope['cam']
s.name='ASTERIA     /     outbound'
s.render.resolution_y=1080
s.cycles.device='CPU'
s.cycles.denoiser='OPENIMAGEDENOISE'
s.cycles.denoising_use_gpu=False
s.cycles.samples=32
s.render.use_motion_blur=False
s.render.use_persistent_data=True
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGB'
s.render.filepath='//inspection/Asteria_'
s.view_settings.exposure=.08
ship=scope['axis']('ASTERIA • 503 m')
paints=scope['enamel8']()

# The native collections retain the artist's object boundaries. The exploded
# gallery is not part of this study. Include the entire flight-only lock.
with bpy.data.libraries.load(str(home.parent/'Asteria.blend'),link=False) as (src,dst):
    dst.collections=[key for key in src.collections if key in ('common','flight','whole','deck')]
datum=next(o for c in dst.collections for o in c.objects if o.name.startswith('00 longitudinal'))
inv=datum.matrix_basis.inverted()
count=0
for c in dst.collections:
    for ob in c.objects:
        if ob.type!='MESH':continue
        me=ob.data.copy()
        slots=[m['slot'] for m in me.materials]
        for i,k in enumerate(slots):me.materials[i]=paints[k]
        me.transform(Matrix.Scale(.01,4) @ inv @ ob.matrix_basis)
        mid=sum((V(corner) for corner in ob.bound_box),V())/8
        origin=Matrix.Scale(.01,4) @ inv @ ob.matrix_basis @ mid
        me.transform(Matrix.Translation(-origin))
        node=scope['ob']('Frame '+ob.name,me,ship)
        node.location=origin
        count+=1
# The hidden port flight modules are present above. Never add 18 copies.
scope['refit'](ship,paints,True,False)
assert sum('04 outboard' in o.name for o in s.objects)==1
assert sum(o.name.startswith('K12 • Turbine') for o in s.objects)==2
# The dish holding a tracking bearing should not snap at the loop point.
for o in s.objects:
    if o.name=='Search':
        o.animation_data_clear()
        o.rotation_euler=(.37,0.,.13)
s.frame_start=1;s.frame_end=900;s.render.fps=60
s.render.fps_base=1.
world=s.world
world.use_nodes=True
tree=world.node_tree
bg=next(node for node in tree.nodes if node.type=='BACKGROUND')
bg.inputs['Color'].default_value=(.086,.112,.156,1.)
bg.inputs['Strength'].default_value=.52
light=scope['light']
for k,p,col,w,size,h in [
        ('Sun deck',(112.,-83.,381.),(1.,.952,.846),2950000.,305.,118.),
        ('Horizon',(-182.,297.,133.),(.647,.802,1.),3930000.,407.,33.),
        ('Copper',(-401.,-124.,-39.),(.878,.788,.722),1054000.,136.,75.),
        ('Return',(243.,-43.,-247.),(.428,.657,1.),903000.,226.,97.),
        ('Side wash',(-51.,-423.,19.),(.754,.833,1.),1526000.,423.,125.)]:
    light(k,p,(0.,0.,0.),col,w,size,height=h)
# A uniform sweep in azimuth. Use a 15 s periodic curve and set the omitted
# next key as well, so motion at the loop does not ease into a stop.
cam.name='CAM_Lookdev_Hull';cam.data.lens=70.
cam.data.clip_start=.41;cam.data.clip_end=5900.
last=None
for frame in range(1,902):
    t=(frame-1)/900.
    azimuth=t*tau+.577
    elevation=.097+.293*cos(t*tau)
    distance=1279.-76.*sin(azimuth)**2
    eye=V((-sin(azimuth)*cos(elevation),-cos(azimuth)*cos(elevation),sin(elevation)))*distance
    aim=(0.,0.,6.1)
    rot=scope['orient'](eye,aim,0)
    if last is not None and rot.dot(last)<0.:rot.negate()
    last=rot.copy()
    scope['pos'](cam,eye,frame)
    scope['kv'](cam,'rotation_quaternion',rot,frame)
for label,frame in [('Port / coolant',1),('Six chambers',143),('Starboard',368),('Shield',593),('Lock / service',818)]:
    s.timeline_markers.new(label,frame=frame)
s.frame_set(1)
for o in s.objects:o.select_set(False)
ship.select_set(True)
bpy.context.view_layer.objects.active=ship
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.clip_end=6000.;space.clip_start=.032
            space.region_3d.view_location=(0,0,6.1)
            space.region_3d.view_distance=528.
            space.region_3d.view_perspective='CAMERA'
            space.shading.color_type='MATERIAL'
            space.overlay.show_overlays=False

# Remove superseded authoring data, then embed both original finish sheets.
bpy.data.orphans_purge(do_recursive=True)
# Appending local copies may leave the now-unused library descriptor in
# memory until the first reopen. Check dependencies before removing it.
for lib in list(bpy.data.libraries):
    linked=[x for x in bpy.data.user_map() if x.library==lib]
    assert not linked,[(x.name,x.users) for x in linked]
    bpy.data.libraries.remove(lib)
assert not len(bpy.data.libraries) and not len(bpy.data.texts)
packed=[]
for im in bpy.data.images:
    if im.source!='FILE':continue
    path=Path(im.filepath)
    assert path.name in ('Seam.png','KeplerMill.png'),path.name
    im.pack()
    im.filepath='//'+path.name
    for pf in im.packed_files:pf.filepath='//'+path.name
    packed.append(path.name)
assert sorted(packed)==['KeplerMill.png','Seam.png'],packed
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(destination),compress=True,relative_remap=False)
print('KEPLER_ORBITAL_STUDIO',count,'editable sections',len(s.objects),'objects',len(packed),'embedded sheets',flush=True)
