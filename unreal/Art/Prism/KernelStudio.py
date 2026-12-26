"""Standalone editable study for the bridge projection, 300 frames at 60 Hz.
blender -b --factory-startup --disable-autoexec -P Art/Prism/KernelStudio.py
"""
import os
from pathlib import Path
home=Path(__file__).resolve().parent
reference=home.parent/'Prologue/Camera.py'
scope={'__file__':str(reference)}
import sys
sys.argv=['blender','--','post','1920','32','300']
exec(compile(reference.read_bytes().split(b'\nscene()\n')[0],str(reference),'exec'),scope)
globals().update({k:v for k,v in scope.items() if not k.startswith('_')})
scene()
s=scope['s']
cam=scope['cam']
load('Machinery')
load('Lattice')
load('Kernel')
# All editable components are local mesh data. No linked libraries, textures,
# drivers, executable text blocks or account-dependent data.
base=scope['source7']()
body,banks,points=scope['lens7']()
arcs=scope['horizon7']()
base.name='01   /   Projector'
body.name='02   /   Primary'
arcs.name='03   /   Bearings'
def progress(t):return smooth((t-.063)/.46)
for o in (body,arcs):
    kcurve(o,'location',lambda t:(0,0,.38+1.51*progress(t)+.044*sin(7.*t)*progress(t)),61)
    kcurve(o,'scale',lambda t:(.0001+progress(t)**.7,.0001+progress(t)**.7,.0001+progress(t)**1.6),71)
kcurve(body,'rotation_euler',lambda t:(.179+.127*sin(t*4),.34*t,2.*t),61)
kcurve(arcs,'rotation_euler',lambda t:(.18*sin(4*t),.243+.115*t,-1.722*t),61)
kcurve(points,'rotation_euler',lambda t:(.621*t,.14,1.263*t),41)
for j,bank in enumerate(banks):
    kcurve(bank,'scale',lambda t:(.001+.999*smooth((progress(t)-.104*j)/.392),)*3,107)
    kcurve(bank,'rotation_euler',lambda t:(0,0,(1.4+.13*j)*(1.-progress(t))+.27*t),57)
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.003,.011,.028,1)
light('Key',(-1.61,-1.731,4.051),(0.,0.,1.63),(.667,.912,1.),121.,1.817,height=.736)
light('Rim',(2.479,1.377,3.172),(0.,0.,1.79),(1.,.392,.151),98.,1.211,height=.416)
light('Fill',(1.91,-.341,2.571),(0.,0.,1.55),(.286,.731,1.),67.,1.37,height=.811)
light('Collimator',(0,0,.51),None,(.14,.647,1.),23.,.38,'POINT')
cam.location=(-.47,-7.36,3.21)
cam.data.lens=30.683
cam.rotation_quaternion=orient(cam.location,(0.,0.,1.367))
s.render.use_motion_blur=False
s.render.filepath='//renders/Prism_'
s.render.fps=60
s.name='PRIMARY   /   07'
s.view_settings.exposure=-.32
s.timeline_markers.new('Initiate',frame=19)
s.timeline_markers.new('Cache restored',frame=104)
s.timeline_markers.new('Field stable',frame=169)
s.frame_set(224)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_perspective='CAMERA'
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
for obj in list(s.objects):
    obj.select_set(False)
body.select_set(True)
bpy.context.view_layer.objects.active=body
assert len(bpy.data.libraries)==0 and len(bpy.data.texts)==0
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(home/'Primary.blend'),compress=True)
print('PRISM_STUDIO',len(s.objects),len(banks),s.frame_end,flush=True)
