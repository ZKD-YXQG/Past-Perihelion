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
from PrismReel import segments,times,conform
from PassagePlan import REQUEST,SAFE,START,GO
from Watchdog import RESUME,ONLINE
from Descent import GROUND_CUT

def read(p):
    hz,raw=wavfile.read(p,mmap=True)
    assert hz==48000 and raw.dtype==np.int16 and len(raw)>1200,p.name
    if raw.ndim<2:raw=raw[:,None]
    assert np.max(np.abs(raw.astype('i')))<32767 and raw.any(),p
    return raw
def timing(notes, stamp):
    for name, tag, expected in stamp:
        actual = [cue['at'] for cue in notes[name] if cue['role'].startswith(tag)]
        assert len(actual) == len(expected), (name, tag, actual)
        assert all(abs(a-b) < .055 for a, b in zip(actual, expected)), (name, tag, actual)

def true_peak(x):
    # Include overlap so filter boundary samples cannot mask a peak.
    return max(np.abs(resample_poly(x[max(0,i-96):i+240096],4,1,axis=0)).max()
               for i in range(0,len(x),240000))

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
    # Separate archived dry calibration from the current film's gate.
    DRY_RESUME=5.+8./60.
    stamp=[('Yard','self-test',[16.013]),('Approach','deflection',[33.39,35.08,36.31]),
           ('Approach','bridge impact',[37.34,39.79,42.38,44.43,46.91]),
           ('Strike','gouge',[1.86,3.98,5.935,6.37,7.58,9.91,10.348]),
           ('Strike','core strike',[15.43]),('Land','shelf',[22.+GROUND_CUT]),
           ('Berth','door request',[9+REQUEST]),('Berth','seal verified',[9+SAFE]),
           ('Berth','sliding leaves',[9+START]),('Berth','cleaner departure',[9+GO]),
           ('Approach','watchdog',[37+DRY_RESUME]),('Approach','primary online',[37+ONLINE])]
    timing(notes, stamp)
    print('Timing',sum(len(q) for q in notes.values()),'edits including the bridge, port, pump and landing')
    # The 227 s picture edit on the reference desk is archived independently
    # from the expanded Kepler runtime timeline.
    program=[('Yard',21),('Berth',47),('Approach',60),('Front',26),('Strike',22),('Land',51),
             ('Vigil',180),('Prism-Suite',300)]
    for name,seconds in program:
        raw=read(folder/(name+'.wav'))
        assert raw.shape==(48000*seconds,2)
        x=raw.astype('f')/32768.
        loudness=pyln.Meter(48000).integrated_loudness(x)
        assert -22<loudness<-17.3,(name,loudness)
        highest=true_peak(x)
        assert highest<.947,(name,highest)
        print(name,len(raw)//48000,'s',round(loudness,2),'LUFS',round(float(20*np.log10(highest)),2),'dBTP (4x)',flush=True)
    return program
def rms(x, a, b):
    window = x[round(a*48000):round(b*48000)]
    return np.sqrt(np.mean(window**2))

def kepler_checks(folder):
    notes = json.loads((folder/'exposures.json').read_text('utf8'))
    masters = json.loads((folder/'masters.json').read_text('utf8'))
    program = [(name, seconds) for (name, _), seconds in zip(segments, times)]
    assert [seconds for _, seconds in program] == [58, 56, 64, 28, 25, 55]
    assert set(notes) == set(masters) == {name for name, _ in program}
    ecg = (45.635, 46.671, 47.913, 48.949, 50.191)
    timing(notes, [
        ('Yard','socket draw',[6.119,7.19,7.839,8.153,8.427,8.837]),
        ('Yard','deck contact',[11.97,12.731,13.186,14.993,15.49,17.856,18.315]),
        ('Yard','aisle door',[22.26,22.63,23.87]),
        ('Yard','pipe mate',[18.894,20.040,20.132,20.916]),
        ('Yard','carrier lock',[29.916,30.492,30.983,33.345])])
    old_cues=[
        ('Yard', 'weld', [12.0, 12.02, 14.226]),
        ('Yard', 'self-test', [16.30, 17.30, 19.60, 21.60]),
        ('Yard', 'beam return', [23.05, 23.72, 24.43, 25.18, 25.95, 26.68]),
        ('Yard', 'core online', [27.50]), ('Yard', 'projector rises', [29.30]),
        ('Berth', 'door request', [9+REQUEST]), ('Berth', 'seal verified', [9+SAFE]),
        ('Berth', 'sliding leaves', [9+START]), ('Berth', 'cleaner departure', [9+GO]),
        ('Approach', 'deflection', [33.39, 35.08, 36.31]),
        ('Approach', 'bridge impact', [37.34, 39.79, 42.38, 44.43, 54.91]),
        ('Approach', 'watchdog', [37+RESUME]), ('Approach', 'primary online', [45+ONLINE]),
        ('Approach', 'incoming pulse', [45.043]),
        ('Approach', 'pulse accepted', [47.601]),
        ('Approach', 'corridor open', [45+d for d in (3.677,3.909,4.212,4.54,4.818,5.075)]),
        ('Front', 'link break', [21.34]),
        ('Strike', 'gouge', [1.86, 3.98, 5.935, 6.37, 7.58, 9.91, 10.348]),
        ('Strike', 'core strike', [15.43]), ('Strike', 'loss of thrust', [17.55]),
        ('Land', 'shelf', [22.+GROUND_CUT]),
        ('Land', 'ECG pulse', ecg)]
    timing(notes,[(name,role,[conform(dict(segments)[name],t) for t in points])
                  for name,role,points in old_cues])
    ecg=tuple(v+4 for v in ecg)
    music = [(name, cue['at'], cue['at']+cue['length'])
             for name, _ in program for cue in notes[name] if cue.get('bus') == 'score']
    assert music[:2]==[('Yard',0.,40.),('Yard',53.3,58.)],music
    timing(notes,[('Front','receiver drift',[11.31,15.5,19.28,22.9]),('Front','radiation warning',[10.789]),
                  ('Yard','arc pickup',[.13,6.081,14.991,30.42])])
    assert {name for name, _, _ in music} == {'Yard','Berth','Approach'}, music
    bounds = {'Yard':(-23.,-19.), 'Berth':(-29.,-25.), 'Approach':(-29.5,-25.5),
              'Front':(-27.,-23.), 'Strike':(-24.,-20.), 'Land':(-26.,-22.)}
    for name, seconds in program:
        path = folder/(name+'.wav')
        raw = read(path)
        assert raw.shape == (48000*seconds,2), name
        assert not raw[[0,-1]].any(), name
        for cue in notes[name]:
            assert 0 <= cue['at'] < seconds and cue['at']+cue['length'] <= seconds+.001, cue
        meta = masters[name]
        assert meta['seconds'] == seconds and meta['samples'] == len(raw), name
        with path.open('rb') as src:
            assert hashlib.file_digest(src, 'sha256').hexdigest() == meta['sha256'], name
        x = raw.astype('f')/32768.
        assert np.corrcoef(x[::12].T)[0,1] < .97, name
        loudness = pyln.Meter(48000).integrated_loudness(x)
        assert bounds[name][0] < loudness < bounds[name][1], (name,loudness)
        assert abs(loudness-meta['integrated_lufs']) < .04, name
        tp = float(20*np.log10(true_peak(x)))
        assert tp < -3., (name,tp)
        if name == 'Front':
            assert rms(x, 9, 12) > 2.4*rms(x, 0, 5)
            # The backup receiver is now audible as the reference is lost.
            assert .035*rms(x, 9, 12)<rms(x,26,27.45)<.61*rms(x,9,12)
        elif name == 'Strike':
            assert rms(x, 18.43, 20.4) > 4*rms(x, 14, 18.2)
            assert rms(x, 23.6, 24.9) < .01*rms(x, 18.43, 20.4)
        elif name == 'Land':
            assert rms(x, 33.7, 35.9) < .015*rms(x, 28.32, 31.4)
            for at in ecg:
                left = round((at-.025)*48000)
                right = round((at+.075)*48000)
                transient = np.abs(x[left:right]).max(axis=1)
                background = x[round((at-.22)*48000):round((at-.06)*48000)]
                delay = (left+transient.argmax())/48000-at
                assert abs(delay) < .018, (at,delay)
                assert transient.max() > 1.4*np.abs(background).max(), at
        print(f'{name} {seconds}s {loudness:.2f} LUFS {tp:.2f} dBTP (4x)', flush=True)
    print('KEPLER PICTURE EDIT',sum(t for _,t in program),'s /',sum(map(len,notes.values())),'cues')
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
    p.add_argument('--film',type=Path,help='Verify 286 s masters in this separate directory')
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
    installed_program = [(a.mix,name,t) for name,t in allfiles if name not in ('Prism-Suite','Vigil')]
    if a.film:
        installed_program = [(a.film,name,t) for name,t in kepler_checks(a.film)]
    if a.installed:
        for folder,name,t in installed_program:
            dry=read(folder/(name+'.wav'))
            muxed(name+' HD',t,dry,root/'Content/Movies'/(name+'_HD.mp4'),a.ffmpeg)
            fourk=root/'Saved/KeplerReels'/(name+'_4K.mp4')
            if fourk.exists():muxed(name+' 4K',t,dry,fourk,a.ffmpeg)
    print('PRISM_SOUND_OK')
