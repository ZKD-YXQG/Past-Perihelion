"""Expose ranges in an existing local master. Keep stereo score on its separate clock.
Blender --factory-startup --disable-autoexec --offline-mode -b Master.blend -P Expose.py
 -- Folder frames[1,31,69-72 or all] samples scale
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import bpy,sys,time,shutil,os,json,hashlib
def expose(args):
    base=Path(args[0]);base.mkdir(exist_ok=True,parents=True)
    s=bpy.context.scene
    frames=[]
    q=int(args[2]);ratio=int(args[3])
    if args[1]=='all':frames=list(range(1,s.frame_end+1))
    else:
        for item in args[1].split(','):
            lim=list(map(int,item.split('-')))
            frames.extend(range(lim[0],lim[-1]+1))
    assert not bpy.data.libraries and s.render.fps==60
    assert frames and 0<min(frames)<=max(frames)<=s.frame_end
    assert 0<ratio<=100 and q>0
    master=Path(bpy.data.filepath)
    with master.open('rb') as f:src=hashlib.file_digest(f,'sha256').hexdigest()
    spec=dict(name=master.name,sha256=src,fps=60,samples=q,scale=ratio,frames=s.frame_end)
    log=base/'exposure.json'
    if log.exists():
        if json.loads(log.read_text())!=spec:raise RuntimeError('Use a fresh output for a different master.')
    else:
        assert not list(base.glob('*.jpg'));log.write_text(json.dumps(spec,indent=2)+'\n')
    pref=bpy.context.preferences.addons['cycles'].preferences
    for api in ('OPTIX','CUDA'):
        try:
            pref.compute_device_type=api;pref.get_devices()
            if not any(d.type==api for d in pref.devices):continue
            for d in pref.devices:d.use=d.type==api
            s.cycles.device='GPU';s.cycles.denoising_use_gpu=True
            if api=='OPTIX':s.cycles.denoiser='OPTIX'
            print('OPTICS_GPU',api,flush=True);break
        except Exception as ex:print(type(ex).__name__)
    if s.cycles.device!='GPU':print('OPTICS_CPU')
    s.cycles.samples=q;s.cycles.adaptive_min_samples=min(7,q)
    s.cycles.adaptive_threshold=.039
    s.cycles.use_animated_seed=False
    s.render.resolution_percentage=ratio
    s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=98
    s.render.use_persistent_data=True
    s.render.film_transparent=False
    t=time.perf_counter();n=0
    for k in frames:
        if any((p/'PAUSE').is_file() for p in (base,base.parent)):raise RuntimeError('Paused at a frame boundary')
        if shutil.disk_usage(base).free<12*2**30:raise RuntimeError('Low storage')
        out=base/('%04d.jpg'%k)
        if out.exists():
            assert out.stat().st_size>4096 and out.read_bytes()[-2:]==b'\xff\xd9'
            continue
        tmp=base/('pass-%04d.jpg'%k)
        s.frame_set(k);s.render.filepath=str(tmp)
        bpy.ops.render.render(write_still=True)
        assert tmp.stat().st_size>4096 and tmp.read_bytes()[-2:]==b'\xff\xd9'
        tmp.replace(out)
        n+=1
        if n<=4 or n%8==0:
            print(f'EXPOSURE {base.name} frame={k} mean={(time.perf_counter()-t)/n:.3f}',flush=True)
    print('CAMERA_OK',base.name,len(frames),round(time.perf_counter()-t,2),flush=True)
if __name__=='__main__':expose(sys.argv[sys.argv.index('--')+1:])
