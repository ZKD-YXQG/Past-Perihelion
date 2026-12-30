"""Check the final film, six media assets and all cooked-source music beds.
Optional game recording comes from -MeridianListener (a private UE mixer).
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import argparse,json,hashlib
import numpy as np
from scipy.io import wavfile
from PrismSound import muxed,true_peak
UE=Path(__file__).resolve().parents[1]
SR=48000

def load(path):
    rate,data=wavfile.read(path,mmap=True)
    assert data.dtype==np.int16 and rate==SR and data.ndim==2 and data.shape[1]==2,path.name
    return data
def checksum(path):
    with path.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()
def blocks(x,samples=SR):
    y=x[:len(x)//samples*samples].astype('f').reshape(-1,samples,2)/32768
    return 10*np.log10(1.e-12+np.mean(y*y,axis=(1,2)))
def main(a):
    bank=UE/'Saved/MeridianSound'
    cues=json.loads((bank/'index.json').read_bytes())
    desc=json.loads((a.desk/'ledger.json').read_bytes())
    library=json.loads((a.desk/'exposures.json').read_bytes())
    assert len(cues)==19 and len(desc)==6 and sum(len(v) for v in library.values())==158
    assert not any(c.get('bus')=='score' for notes in library.values() for c in notes)
    for name,spec in cues.items():
        path=bank/(name+'.wav')
        assert path.is_file() and checksum(path)==spec['sha256']
        raw=load(path)
        assert len(raw)==spec['samples'] and spec['peak']<-2.9
        if spec['loop']:
            # A loop's wrap must be as quiet as the intended local programme.
            jumps=np.abs(np.diff(raw.astype('f'),axis=0))
            seam=np.max(np.abs(raw[0].astype('f')-raw[-1]))
            assert seam<=max(26,np.percentile(jumps[::11],99.95)*2.2),(name,seam)
        assert (UE/'Content/Prism/Meridian'/(name+'.uasset')).is_file()
    score=load(a.desk/'Meridian.wav')
    master=load(a.desk/'Prism.wav')
    assert len(master)==len(score)==286*SR
    levels=blocks(score)
    assert np.all(levels[1:-1]>-51),np.where(levels<-51)
    assert min(levels[40:54])>-40
    print('ORCHESTRA',min(levels[40:54]),'dBFS minimum per second across the old gap',flush=True)
    count=0
    for j,(name,item) in enumerate(desc.items()):
        seconds=item['seconds'];steps=SR*seconds
        assert SR*item['at']==count
        track=load(bank/('M11_'+name+'.wav'))
        assert len(track)==steps+round(item['tail']*SR)
        assert np.abs(track[SR:steps-SR].astype('i')-score[count+SR:count+steps-SR]).max()<=2
        path=a.desk/(name+'.wav');fx=load(path)
        assert len(fx)==steps and checksum(path)==item['fx']
        muxed(name,seconds,fx,UE/'Content/Movies'/(name+'_HD.mp4'),a.ffmpeg)
        combined=(fx[::6].astype('f')+score[count:count+steps:6])/32768.
        final=master[count:count+steps:6].astype('f')/32768.
        assert np.corrcoef(combined.ravel(),final.ravel())[0,1]>.995,name
        if name=='Approach':
            sample=steps+28*SR
            assert np.abs(track[steps:sample].astype('i')-score[count+steps:count+sample]).max()<=2
        if j<5:
            assert item['tail']>=3.
            roll=blocks(track[steps:steps+2*SR])
            assert len(roll)==2 and min(roll)>-55,(name,roll)
        count+=steps
    assert count==len(master)
    muxed('Screening',286,master,a.film,a.ffmpeg)
    peak=20*np.log10(true_peak(master.astype('f')/32768.))
    assert peak<-.9,peak
    if a.listener:
        witness=load(a.listener)
        db=blocks(witness,SR//4)
        assert len(witness)>SR*94
        # A deliberate pause is exercised during reel two. Every second through
        # the inspection, piloting and handover before that must carry audio.
        assert min(db[8:-48])>-55,(np.argmin(db[8:-48]),min(db[8:-48]))
        print('LISTENER',len(witness)/SR,'min',min(db[8:-48]),flush=True)
    if a.screening:
        mix=load(a.screening)
        assert 283<len(mix)/SR<310
        volume=blocks(mix,SR//10)[8:-16]
        assert np.isfinite(volume).all() and min(volume)>-60.,float(np.argmin(volume))*.1
        print('SCREENING',round(len(mix)/SR,3),'seconds, minimum interior 100 ms',round(float(min(volume)),2))
    print('MERIDIAN_SCORE_OK',count,'sample frames',round(float(peak),2),'dBTP',flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('desk',type=Path)
    p.add_argument('film',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--listener',type=Path)
    p.add_argument('--screening',type=Path,help='PrivatePrint.wav from the six-reel check')
    main(p.parse_args())
