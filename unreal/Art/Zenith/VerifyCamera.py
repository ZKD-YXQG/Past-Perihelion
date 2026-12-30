"""Read-only optical and media checks in a standalone Blender process."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import math,sys,bpy
s=bpy.context.scene
key=Path(bpy.data.filepath).stem
values={
    'IrisC':(212,[1,57,119,195,212],['Contact head','Lamp skate']),
    'Departure':(1050,[1,116,141,251,301,439,511,893,1050],['Jack jaws','Flight hardware']),
    'Holdover':(718,[1,134,243,281,409,461,561,711],['ZChrono','ZIndex'])}
frames,checks,labels=values[key]
assert not bpy.data.libraries and not any(t.use_module for t in bpy.data.texts)
assert all((t.source!='FILE' or (t.filepath.startswith('//') and t.packed_file))
    for t in bpy.data.images if t.type=='IMAGE')
assert s.frame_end==frames and s.render.fps==60 and s.render.resolution_x==1920 and s.render.resolution_y==804
assert s.camera and s.camera.type=='CAMERA'
assert all(any(n in k.name for k in s.objects) or n in s.name for n in labels)
poses=set()
for f in checks:
    s.frame_set(f)
    c=s.camera
    assert c.data.lens>6 and all(math.isfinite(i) for row in c.matrix_world for i in row)
    poses.add(tuple(round(i,5) for row in c.matrix_world for i in row))
assert len(poses)==len(checks)
print('ZENITH_CAMERA_VALID',key,frames,'camera marks',len(poses),'objects',len(s.objects),flush=True)
