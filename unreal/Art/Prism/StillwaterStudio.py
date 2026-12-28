"""Deck 07, a single editable 27 second passage from the threshold to the ward.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/StillwaterStudio.py
The studio omits passengers and external image maps. The K-04 and CRYO
collections are also the masters used by Art/Infirmary.py for real-time play.
"""
# SPDX-License-Identifier: MIT
import sys
from pathlib import Path
import bpy

home = Path(__file__).resolve().parent
ref = home.parent / 'Prologue/Camera.py'
env = {'__file__': str(ref)}
sys.argv = ['blender', '--', 'crossing', '1920', '32', 'studio']
exec(compile(ref.read_bytes().split(b'\nscene()\n')[0], str(ref), 'exec'), env)
env['scene']()
s = env['s']
env['sec'] = 27
s.frame_end = env['N'] = env['fps'] * env['sec']
# The cabin is sealed. Make the file self-contained without bundling
# planet plates and hull scans which would never be visible from the aisle.
def sky(power, *_):
    s.world.use_nodes = True
    bg = s.world.node_tree.nodes['Background']
    bg.inputs[0].default_value = (.032, .046, .062, 1)
    bg.inputs[1].default_value = power
    return bg

def alloy(label, rgb, metal, rough, *_):
    return env['material'](label, rgb, metal, rough)

env.update(sky=sky, alloy=alloy)
env['load']('Machinery')
env['load']('Deck')
env['audit_passage']()

def group(root, label):
    items = [root, *root.children_recursive]
    coll = bpy.data.collections.new(label)
    s.collection.children.link(coll)
    for obj in items:
        coll.objects.link(obj)
        s.collection.objects.unlink(obj)
    root['export_group'] = label
    print(label, len(items), 'parts', flush=True)

group(env['rack'], 'CRYO / cassette')
group(env['porter_root'], 'K-04 / service')
s.name = '08   /   Stillwater'
s.render.filepath = '//renders/Stillwater_'
s.render.use_persistent_data = False
s.cycles.device = 'CPU'
s.cycles.denoiser = 'OPENIMAGEDENOISE'
s.cycles.denoising_use_gpu = False
s.render.compositor_device = 'CPU'
for event, label in (('REQUEST', '01   /   Reader'), ('HALT', '02   /   Brake'),
                     ('VERIFY', '03   /   Pressure'), ('SAFE', '04   /   Acknowledge'),
                     ('UNLOCK', '05   /   Latches'), ('START', '06   /   Motor'),
                     ('GO', '07   /   Depart'), ('PASSAGE_END', '08   /   Cut to gallery'),
                     ('PARK', '09   /   Service spur')):
    s.timeline_markers.new(label, frame=1+round(env[event] * env['fps']))
s.frame_set(593)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.region_3d.view_perspective = 'CAMERA'
            space.overlay.show_overlays = False
            space.shading.color_type = 'MATERIAL'
for ob in s.objects:
    ob.select_set(False)
root = env['porter_root']
root.select_set(True)
bpy.context.view_layer.objects.active = root
bpy.data.orphans_purge(do_recursive=True)
assert not bpy.data.libraries and not bpy.data.texts
assert not any(im.source == 'FILE' and im.filepath for im in bpy.data.images)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(home / 'Stillwater.blend'), compress=True)
print('STILLWATER', len(s.objects), len(env['all_racks']), s.frame_end, flush=True)
