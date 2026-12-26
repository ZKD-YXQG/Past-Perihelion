"""Verify decoded WAVs, loop edges, film timing, gain and deployment."""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly
import pyloudnorm as pyln

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Art/Prologue'))
from PrismReel import segments,times

def read(p):
    hz,raw=wavfile.read(p,mmap=True)
    assert hz==48000 and raw.dtype==np.int16 and len(raw)>1200,p.name
    if raw.ndim<2:raw=raw[:,None]
    assert np.max(np.abs(raw.astype('i')))<32767 and raw.any(),p
    return raw
def checks(folder):
    lib=folder/'UE'
    catalog=json.loads((lib/'index.json').read_text(encoding='utf8'))
    assert {p.stem for p in (root/'Content/Acoustics').glob('*.uasset')}==set(catalog)
    assert len({v['sha256'] for v in catalog.values()})==len(catalog)==89
    assert sum(v['loop'] for v in catalog.values())==21
    spatial={f'Powder{i}' for i in range(6)}|{'Drive','Fan','Induction','Aeolian','KeelResonance','Leak','Finder','P7_Lock','P7_Turn'}
    for name,item in catalog.items():
        path=lib/(name+'.wav')
        with path.open('rb') as src:assert hashlib.file_digest(src,'sha256').hexdigest()==item['sha256'],name
        x=read(path)
        assert x.shape==(item['samples'],item['channels'])
        if name in spatial:assert item['channels']==1
        if name.startswith(('BT_','P7_Music')):assert item['channels']==2
        if not item['loop']:continue
        assert len(x)>4*48000,name
        natural=np.percentile(np.abs(np.diff(x.astype('f'),axis=0)),99.8)
        splice=np.max(np.abs(x[0].astype('i')-x[-1].astype('i')))
        assert splice<=natural,name
    print('89 unique game files / 21 loops / mono point sources OK')
    notes=json.loads((folder/'exposures.json').read_text('utf8'))
    stamp=[('Yard','self-test',[16.013]),('Approach','deflection',[33.39,35.08,36.31]),
           ('Approach','bridge impact',[37.34,39.79,42.38,44.43,46.91]),
           ('Strike','gouge',[1.86,3.98,5.935,6.37,7.58,9.91,10.348]),
           ('Strike','core strike',[15.43]),('Land','shelf',[24.378])]
    for name,tag,times7 in stamp:
        events=[d['at'] for d in notes[name] if d['role'].startswith(tag)]
        assert len(events)==len(times7) and all(abs(a-b)<.055 for a,b in zip(events,times7)),(name,tag)
    print('Timing',sum(len(q) for q in notes.values()),'edits including the bridge, port, pump and landing')
    program=[(key,seconds) for (key,_),seconds in zip(segments,times)]+[('Vigil',180),('Prism-Suite',300)]
    for name,seconds in program:
        raw=read(folder/(name+'.wav'))
        assert raw.shape==(48000*seconds,2)
        x=raw.astype('f')/32768.
        loudness=pyln.Meter(48000).integrated_loudness(x)
        assert -22<loudness<-17.3,(name,loudness)
        # Inter-sample peak across short windows including overlap.
        highest=max(np.abs(resample_poly(x[max(0,i-96):i+240096],4,1,axis=0)).max()
                    for i in range(0,len(x),240000))
        assert highest<.947,(name,highest)
        print(name,len(raw)//48000,'s',round(loudness,2),'LUFS',round(float(20*np.log10(highest)),2),'dBTP (4x)',flush=True)
    return program
def muxed(label,duration,dry,mp4,ff):
    # Decoded AAC and MP3 may vary in amplitude. Compare content and channel
    # order at a fixed sample offset. Silence cannot count as a successful match.
    pcm=subprocess.check_output([ff,'-nostdin','-v','error','-xerror','-i',str(mp4),'-map','0:a:0','-ar','48000','-ac','2','-f','f32le','-'])
    actual=np.frombuffer(pcm,dtype='f').reshape(-1,2)
    assert abs(len(actual)-duration*48000)<1153,mp4
    n=min(len(dry),len(actual))
    a=dry[:n:13].astype('f')/32768.;b=actual[:n:13]
    err=np.sqrt(np.mean((a-b)**2,axis=0)/np.mean(a*a,axis=0))
    assert np.max(err)<.14,(mp4,err)
    print(label,'relative RMS error',np.round(err,4),flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('mix',type=Path)
    p.add_argument('--installed',action='store_true',help='Verify the HD and optional UHD reel soundtracks')
    p.add_argument('--ffmpeg',default='ffmpeg')
    a=p.parse_args()
    allfiles=checks(a.mix)
    for name,t in allfiles:
        dry=read(a.mix/(name+'.wav'))
        if name=='Prism-Suite':
            muxed(name,t,dry,a.mix/(name+'.mp3'),a.ffmpeg)
        elif name=='Vigil':
            muxed(name,t,dry,root/'Content/Movies/Vigil.mp4',a.ffmpeg)
        elif a.installed:
            muxed(name+' HD',t,dry,root/'Content/Movies'/(name+'_HD.mp4'),a.ffmpeg)
            fourk=root/'Saved/PrismReels'/(name+'_4K.mp4')
            if fourk.exists():muxed(name+' 4K',t,dry,fourk,a.ffmpeg)
    print('PRISM_SOUND_OK')
