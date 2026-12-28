"""Check a reopened KeplerStudies file with Blender in background mode."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import math
import sys

import bpy
import numpy as np

s = bpy.context.scene
assert bpy.app.background and bpy.data.filepath
assert s.name in ('Kepler / genesis','Kepler / foundry')
yard = s.name.endswith('foundry')
assert not bpy.data.texts and not bpy.data.libraries
assert (s.render.resolution_x,s.render.resolution_y,s.render.fps,s.render.fps_base)==(3840,1608,60,1)
assert (s.frame_start,s.frame_end)==(1,720 if yard else 420)
assert s.camera.name == 'CAM_01_Film' and len(bpy.data.cameras)==3
assert all(o.library is None and len(o.users_collection)==1 for o in s.objects)
images = [im for im in bpy.data.images if im.source=='FILE']
assert len(images)==(6 if yard else 0)
for im in images:
    assert im.packed_file and im.packed_file.size>0 and im.filepath=='//'+im.name
    assert all(f.filepath==im.filepath for f in im.packed_files)
assert not [p for p in bpy.utils.blend_paths(absolute=True,packed=False,local=True)
            if p and Path(p).suffix.lower() in ('.jpg','.png','.exr','.blend','.hdr','.ttf')]
markers = {x.name:x.frame for x in s.timeline_markers}
assert all(m.camera is None for m in s.timeline_markers)
s.frame_set(1)
if yard:
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from KeplerClearance import check_clearance
    from DockPlan import BULKS8, FEET8, STROKE8, carriage8
    assert markers=={'Haul':1,'Aft seated':535,'Bow seated':619,'Locks':649,'Cut':720}
    assert len([o for o in s.objects if o.name.startswith('Duplex radiator')])==18
    assert not any(o.hide_render for o in s.objects if o.type=='MESH')
    hardware = [s.objects[k] for k in ('01 • reaction chamber','02 • water and ward','03 • command section')]
    limits = []
    for part in hardware:
        pts = []
        for child in part.children_recursive:
            if child.type!='MESH':
                continue
            mat = np.array(part.matrix_world.inverted() @ child.matrix_world)
            vertices = np.empty(len(child.data.vertices)*3,dtype=np.float32)
            child.data.vertices.foreach_get('co',vertices)
            x = vertices.reshape(-1,3) @ mat[0,:3] + mat[0,3]
            pts.append((x.min(),x.max()))
        limits.append([min(q[0] for q in pts),max(q[1] for q in pts)])
    for i, stop in enumerate(BULKS8):
        assert abs(limits[i][1]-stop)<.0001 and abs(limits[i+1][0]-stop)<.0001
    contacts = [None,None]
    for frame in range(1,721):
        s.frame_set(frame)
        where = [obj.matrix_world.translation.x for obj in hardware]
        for j,x in enumerate(where):
            assert abs(x-carriage8((frame-1)/60,j))<.00002
            expected = np.eye(4)
            expected[0,3] = x
            assert np.max(np.abs(np.array(hardware[j].matrix_world) - expected))<.00002
        for j in range(2):
            gap = where[j+1]+limits[j+1][0]-where[j]-limits[j][1]
            assert gap>=-.00002,(j,frame,gap)
            if not contacts[j] and where[j+1]==where[j]:
                contacts[j]=frame
    assert contacts==[535,619],contacts
    check_clearance(s,hardware,FEET8,STROKE8)
    print('SLIPWAY_REOPEN',contacts,limits,flush=True)
else:
    events = ('POWER','LIFE','NAVIGATION','RESERVE','ECHO','SHIELD')
    hits = [64,104,147,192,238,282]
    assert [markers[c] for c in events]==hits and markers['Epoch lock']==331
    banks = [s.objects['Bank %02d'%(j+1)] for j in range(6)]
    for c in events:
        arrivals = [o for o in s.objects if o.name.startswith('Receive / '+c)]
        assert len(arrivals)==11 and all(o.type=='CURVE' and o.data.animation_data for o in arrivals)
    prev = [0.]*6
    for f in range(1,421):
        s.frame_set(f)
        sc = [obj.scale.x for obj in banks]
        for j,(v,hit) in enumerate(zip(sc,hits)):
            assert math.isfinite(v) and v+1.e-5>=prev[j]
            if f<hit-10:
                assert v<.001
            if f>hit+32:
                assert v>.999
        prev = sc
    print('FIRST_LIGHT_REOPEN',hits,flush=True)
print('STUDY_REOPEN_OK',s.name,s.frame_end,'frames',len(bpy.data.actions),'actions',flush=True)
