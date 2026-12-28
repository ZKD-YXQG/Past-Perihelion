"""Develop one uninterrupted run from the packed assembly master.
Run in offline Blender with a trusted local Asteria-Assembly.blend already
open and -- <destination folder> [first] [last] [samples]. No other file
is overwritten. A PAUSE file at the destination stops after the active frame.
"""
# SPDX-License-Identifier: MIT
import bpy,sys,time,os,hashlib,json,shutil
from pathlib import Path
argv=sys.argv[sys.argv.index('--')+1:]
root=Path(argv[0]).resolve()
root.mkdir(parents=True,exist_ok=True)
s=bpy.context.scene
a,b,q=[int(v) for v in (argv[1:4]+['1','2160','10'][len(argv[1:4]):])]
assert s.frame_end==2160 and s.render.fps==60 and 1<=a<=b<=s.frame_end
assert (s.render.resolution_x,s.render.resolution_y)==(1920,804) and s.camera
assert 'Services.json' in bpy.data.texts
source=Path(bpy.data.filepath)
with source.open('rb') as stream:
    sha=hashlib.file_digest(stream,'sha256').hexdigest()
meta=root/'exposure.json'
key=dict(source=sha,rate=60,seconds=36,width=1920,height=804,samples=q)
if meta.exists():assert json.loads(meta.read_text())==key,'Use an empty directory after changing the scene.'
else:
    assert not list(root.glob('*.jpg'))
    meta.write_text(json.dumps(key,indent=2))
pref=bpy.context.preferences.addons['cycles'].preferences
for api in ['OPTIX','CUDA']:
    try:
        pref.compute_device_type=api;pref.get_devices()
        if not any(d.type==api for d in pref.devices):continue
        for d in pref.devices:d.use=d.type==api
        s.cycles.device='GPU';s.cycles.denoising_use_gpu=True
        if api=='OPTIX':s.cycles.denoiser='OPTIX'
        print('DEVICE',api,flush=True);break
    except Exception as exc:print(exc)
s.render.use_motion_blur=False
s.cycles.samples=q;s.cycles.adaptive_min_samples=min(5,q)
s.cycles.adaptive_threshold=.048
s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1;s.cycles.glossy_bounces=2
s.cycles.transmission_bounces=3;s.cycles.sample_clamp_indirect=1.5
s.render.resolution_percentage=100
s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=97
s.render.use_persistent_data=True
# Leave space for the authoring session as well as the next exposure.
# A low-space or low-commit stop is resumable with the same master and settings.
def pressure():
    if shutil.disk_usage(root).free < 2*1024**3:return 'disk space'
    if sys.platform=='win32':
        import ctypes
        class Status(ctypes.Structure):
            _fields_=[('size',ctypes.c_uint32),('load',ctypes.c_uint32)]+[
                (k,ctypes.c_uint64) for k in ('ram','ram_free','commit','commit_free',
                                            'address','address_free','extended')]
        status=Status()
        status.size=ctypes.sizeof(status)
        if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
            if status.commit_free < 1536*1024**2:return 'memory commit'
            if status.ram_free < 768*1024**2:return 'available memory'
    return ''
start=time.monotonic();n=0
def verify(f):
    with f.open('rb') as st:
        assert st.read(2)==b'\xff\xd8' and st.seek(-2,2)>15000 and st.read(2)==b'\xff\xd9',f
for i in range(a,b+1):
    if (root/'PAUSE').exists() or (root.parents[1]/'PAUSE').exists():
        print('Paused ahead of frame',i,flush=True);break
    target=root/f'{i:04}.jpg'
    if target.exists():verify(target);continue
    reason=pressure()
    if reason:
        print('Paused ahead of frame',i,'because of low',reason,flush=True)
        break
    dst=target.with_suffix('.next.jpg')
    s.frame_set(i);s.render.filepath=str(dst)
    bpy.ops.render.render(write_still=True)
    verify(dst);dst.replace(target)
    n+=1;elapsed=time.monotonic()-start
    if n%10==0 or n<4 or i==b:
        print('YARD',i,'of',b,'seconds',round(elapsed,1),'sec/frame',round(elapsed/n,2),
              'remaining_min',round((b-i)*elapsed/n/60,1),flush=True)
else:print('EXPOSED',a,b,'60 fps',flush=True)
