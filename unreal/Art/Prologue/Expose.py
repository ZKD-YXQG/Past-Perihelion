"""Develop the shipyard edit at review resolution from the production scene keys."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys,os
base=Path(__file__).resolve().parent
sys.path.insert(0,str(base))
from FrameCut import span9
source=(base/'Camera.py').read_bytes().partition(b'\nif selection.startswith(\'draft=\')')[0]
assert source.rstrip().endswith(b'load(module[shot])')
args=sys.argv[sys.argv.index('--')+1:]
name9,wide9,count9,exposure9=args[:4]
if name9=='coast':
    source=source.replace(b'sec=length[shot]',b'sec=14')
if name9=='assembly':
    # Load the same optical pipeline without constructing a legacy three-piece yard.
    source=source.replace(b"if shot in ('puncture',",b"if shot in ('assembly','puncture',").replace(b"sec=length[shot]",("sec=%d"%span9["assembly"]).encode()).replace(b"load(module[shot])",b"load('Shipwright')")
scope9={'__file__':str(base/'Camera.py')}
exec(compile(source,str(base/'Camera.py'),'exec'),scope9)
import bpy,numpy as np
sc=bpy.context.scene
old9=scope9['sec']
new9=span9.get(name9,old9)
if old9!=new9:
    # Preserve the start exposure and retime optical, mechanism and lighting
    # keys together. Nothing here interpolates a pair of finished images.
    for act in bpy.data.actions:
        for layer in act.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for k in curve.keyframe_points:
                            for h in (k.co,k.handle_left,k.handle_right):
                                h.x=1+(h.x-1)*new9/old9
                        curve.update()
total9=new9*60
sc.frame_end=total9
if exposure9=='bores':
    import json
    test=base.parents[1]/'Tests/KeplerBulkheads.py'
    bpy.data.texts.new('Services.json').write(json.dumps({'doors':scope9['YARD10'].doors}))
    exec(compile(test.read_bytes(),str(test),'exec'),{'__file__':str(test)})
elif exposure9=='study':
    exec(compile((base/'SaveWorks.py').read_bytes(),'SaveWorks.py','exec'),scope9)
else:
    w9=int(wide9)
    assert sc.render.fps==60 and w9<=1920
    folder=scope9['frames']/name9
    folder.mkdir(exist_ok=True,parents=True)
    dynamic=name9 in ('graze','corehit','coast','bowshock','strikeice')
    sc.render.use_motion_blur=dynamic
    if dynamic:
        # A short physical exposure keeps edge-on shards legible without
        # blending pre-rendered images or softening a cut in the yard.
        sc.render.motion_blur_shutter=.27
    sc.cycles.max_bounces=3
    sc.cycles.diffuse_bounces=1
    sc.cycles.glossy_bounces=2
    sc.cycles.transmission_bounces=3
    atmospheric=name9 in ('bowshock','strikeice')
    sc.cycles.volume_step_rate=3.6 if atmospheric else 5.5
    sc.cycles.volume_max_steps=23 if atmospheric else 12
    sc.cycles.sample_clamp_indirect=1.5
    if os.environ.get('PP_CPU')=='1':
        sc.cycles.device='CPU'
        sc.cycles.denoising_use_gpu=False
        sc.cycles.denoiser='OPENIMAGEDENOISE'
        sc.render.compositor_device='CPU'
    sc.render.image_settings.quality=97
    if exposure9.startswith('take'):
        a,b=map(int,exposure9[4:].split(':'))
        assert 1<=a<=b<=total9
        import time,shutil
        def check_budget(frame):
            # Volumes and motion samples can stay resident for the whole
            # Blender process. Stop between frames so the next run can resume.
            if shutil.disk_usage(folder).free<6*1024**3:
                raise RuntimeError(f'Low disk space before frame {frame}')
            if sys.platform!='win32':return
            import ctypes
            class Status(ctypes.Structure):
                _fields_=[('size',ctypes.c_uint32),('load',ctypes.c_uint32)]+[
                    (key,ctypes.c_uint64) for key in ('ram','ram_free','commit','commit_free',
                                                       'address','address_free','extended')]
            mem=Status()
            mem.size=ctypes.sizeof(mem)
            if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(mem)):
                if mem.commit_free<2560*1024**2 or mem.ram_free<1280*1024**2:
                    raise RuntimeError(f'Low memory before {name9} frame {frame}. Resume with a smaller Block.')
        sc.render.use_overwrite=False
        sc.render.use_placeholder=False
        sc.render.use_file_extension=True
        start=time.monotonic()
        for j in range(a,b+1):
            if (folder/'PAUSE').exists() or (folder.parent.parent/'PAUSE').exists():
                print('PAUSED',name9,j,flush=True)
                break
            target=folder/f'{j:04}.jpg'
            if target.exists():
                with target.open('rb') as fp:
                    assert fp.read(2)==b'\xff\xd8' and fp.seek(-2,2)>15000 and fp.read(2)==b'\xff\xd9'
                continue
            check_budget(j)
            part=folder/f'frame-{j:04}.tmp.jpg'
            if part.exists():raise FileExistsError(part)
            sc.frame_set(j)
            sc.render.filepath=str(part)
            bpy.ops.render.render(write_still=True)
            with part.open('rb') as fp:
                assert fp.read(2)==b'\xff\xd8' and fp.seek(-2,2)>15000 and fp.read(2)==b'\xff\xd9'
            part.replace(target)
            if j%15==0 or j<a+3:print('FRAME',name9,j,'of',b,round(time.monotonic()-start,1),flush=True)
        else:print('FINISHED',name9,a,b,flush=True)
    else:
        scope9['N']=total9
        scope9['save']()
