"""Export one editable, self-contained shot using the original camera and keys.

Run a fresh, offline, factory-startup Blender process per file. Study exports
do not render frames, replace existing projects or open production negatives.
"""
# SPDX-License-Identifier: MIT
import os
from pathlib import Path
import sys

import bpy

def start(kind):
    source = Path(__file__).resolve().parents[1] / 'Prologue/Camera.py'
    # Use exactly the scene construction path. Stop before the first render.
    script, marker, _ = source.read_bytes().partition(b'\nif selection.startswith(\'draft=\')')
    assert marker and script.rstrip().endswith(b'load(module[shot])')
    scope = {'__file__':str(source)}
    os.environ['PP_RATE'] = '60'
    argv = sys.argv
    try:
        sys.argv = ['blender','--',kind,'3840','16','study']
        exec(compile(script, str(source), 'exec'),scope)
    finally:
        sys.argv = argv
    return scope


def arrange(sc, cam, a, yard):
    # Use one collection per service or carriage. Moving a fixed camera
    # between collections leaves the original parent-space transforms intact.
    groups = {}
    roots = {}
    if yard:
        roots.update(zip(a['modules'],('01  Engines','02  Ward','03  Command')))
        roots[a['dock']] = '04  Slipway'
        # The original unsplit hull supplies the materials but is hidden from
        # the film. Remove it, so Solid mode cannot show a second, intact ship.
        ref = a['old']
        assert ref.hide_render and not ref.children
        bpy.data.objects.remove(ref,do_unlink=True)
    else:
        roots[a['brain']] = roots[a['rim8']] = '01  Nucleus'
        for i, channel in enumerate(a['ROOM']):
            for kind in ('portals','mirrors','ways'):
                roots[a[kind][i]] = '1%d  %s' % (i + 1, channel)

    def classify(obj):
        if obj.type == 'CAMERA':
            return '00  Cameras'
        if obj.type == 'LIGHT':
            return '90  Lights'
        if not yard:
            if obj.name.startswith(('Clock balance','Latitude scan','Escapement')):
                return '02  Clock'
            for i, channel in enumerate(a['ROOM']):
                if obj.name.startswith(('Receive / '+channel,'Latch / '+channel,'Write '+channel)):
                    return '1%d  %s' % (i + 1, channel)
        current = obj
        while current:
            if current in roots:
                return roots[current]
            current = current.parent
        if yard and obj.name.startswith('Earth'):
            return '05  Earth'
        return '06  Datum' if yard else '03  Archive'

    for obj in list(sc.objects):
        k = classify(obj)
        if k not in groups:
            group = bpy.data.collections.new(k)
            groups[k] = group
            sc.collection.children.link(group)
        groups[k].objects.link(obj)
        sc.collection.objects.unlink(obj)
    assert all(len(ob.users_collection)==1 for ob in sc.objects)

    def orthographic(label, xyz, rot, span):
        body = bpy.data.cameras.new(label)
        body.type = 'ORTHO'
        body.ortho_scale = span
        body.clip_start,body.clip_end = .02,3500.
        c = bpy.data.objects.new(label,body)
        groups['00  Cameras'].objects.link(c)
        c.location,c.rotation_euler = xyz,rot

    cam.name = 'CAM_01_Film'
    if yard:
        orthographic('CAM_02_Profile',(0,-1050.,35.),(1.570796327,0,0),804.)
        orthographic('CAM_03_Plan',(0,16.,1100.),(0,0,0),836.)
        markers = [(1,'Haul'),(535,'Aft seated'),(619,'Bow seated'),(649,'Locks'),(720,'Cut')]
        sc['Earth textures'] = '8k Earth Day Map, Earth Night Map, Earth Clouds. Solar System Scope. https://www.solarsystemscope.com/textures/'
        sc['Earth use'] = 'Projection and illumination adjusted. CC BY 4.0 https://creativecommons.org/licenses/by/4.0/'
    else:
        orthographic('CAM_02_Ports',(0,0,47.),(0,0,0),76.)
        orthographic('CAM_03_Core',(0,-4.9,1.88),(1.570796327,0,0),7.1)
        markers = [(1,'First light'),(331,'Epoch lock'),(420,'Cut')]
        for i,t in zip(a['order'],a['ARRIVALS']):
            markers.append((1+round(t*60),a['ROOM'][i]))
    for frame, name in sorted(markers):
        sc.timeline_markers.new(name,frame=frame)
    sc.camera = cam
    sc.frame_set(226 if yard else 331)
    sc['Screening in (seconds)'] = 0 if yard else 22
    sc['Project'] = 'Past Perihelion / 0.0.8 Kepler Yard'
    for ob in sc.objects:
        ob.select_set(False)
    focus = a['modules'][0] if yard else a['brain']
    focus.select_set(True)
    bpy.context.view_layer.objects.active = focus
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type != 'VIEW_3D':
                continue
            v = area.spaces.active
            v.clip_start = .05 if yard else .008
            v.clip_end = 1100000. if yard else 240.
            v.region_3d.view_location = (0,0,8 if yard else 1.886)
            v.region_3d.view_distance = 842. if yard else 9.
            v.region_3d.view_perspective = 'CAMERA'
            v.shading.color_type = 'MATERIAL'
            v.overlay.show_overlays = False


def embed(yard):
    bpy.data.orphans_purge(do_recursive=True)
    assert not bpy.data.libraries and not bpy.data.texts
    packed = []
    for im in bpy.data.images:
        if im.source != 'FILE':
            continue
        key = Path(im.filepath).name
        if not im.packed_file:
            im.pack()
        im.filepath = '//'+key
        for f in im.packed_files:
            f.filepath = '//'+key
        assert im.packed_file
        packed.append(key)
    allowed = {'Seam.png','KeplerMill.png','Belt.exr',
               '8k_earth_clouds.jpg','8k_earth_daymap.jpg','8k_earth_nightmap.jpg'}
    assert set(packed) <= allowed and (not yard or set(packed)==allowed),packed
    return len(packed)


if __name__ == '__main__':
    assert bpy.app.background
    k, out = sys.argv[sys.argv.index('--')+1:]
    if k not in ('foundry','genesis'):
        raise ValueError(k)
    target = Path(out).resolve()
    if target.suffix.lower() != '.blend' or target.exists():
        raise FileExistsError(target.name)
    target.parent.mkdir(exist_ok=True,parents=True)
    a = start(k)
    sc = a['s']
    sc.name = 'Kepler / ' + k
    sc.render.image_settings.file_format = 'PNG'
    sc.render.filepath = '//inspection/'+k+'_'
    sc.render.use_overwrite = False
    sc.render.use_compositing = sc.compositing_node_group is not None
    sc.render.compositor_device = 'CPU'
    sc.cycles.device = 'CPU'
    sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    sc.cycles.denoising_use_gpu = False
    sc.cycles.max_bounces = 3
    sc.cycles.transmission_bounces = 3
    sc.cycles.diffuse_bounces = 1
    sc.cycles.glossy_bounces = 2
    arrange(sc,a['cam'],a,k=='foundry')
    count = embed(k=='foundry')
    assert not target.exists()
    bpy.context.preferences.filepaths.save_version = 0
    ok = bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True,relative_remap=False)
    assert 'FINISHED' in ok and target.is_file()
    print('KEPLER_STUDY_SAVED', k,len(sc.objects),'objects',len(bpy.data.actions),'actions',count,'packed',flush=True)
