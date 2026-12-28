"""Non-destructive edit of the new Sound performances for Past Perihelion.
The lossless inputs are complete recordings. This edit never plays MIDI,
runs an instrument, creates oscillators or constructs missing performance.
FFmpeg, scipy, numpy and pyloudnorm are required. Run from unreal/.
"""
import argparse
import functools
import hashlib
import json
import os
from pathlib import Path
import subprocess
os.environ.setdefault("OPENBLAS_NUM_THREADS","1")
import numpy as np
from scipy.io import wavfile
from scipy.signal import sosfilt, butter, resample_poly
from scipy.ndimage import maximum_filter1d, uniform_filter1d
import pyloudnorm as pyln

HERE=Path(__file__).resolve().parent
SRC=HERE/'PrismStage'
MANIFEST=json.loads((SRC/'recordings.json').read_text('utf-8'))
SR=48000
METER=pyln.Meter(SR)
def samples(seconds):
    return round(seconds*SR)
def db(amount):
    return 10.**(amount*.05)
def peak(x):
    return float(np.abs(x).max())
def value(x):
    return float(20*np.log10(max(1e-9,float(x))))
def cut(x,a=0,b=None):
    return np.ascontiguousarray(x[samples(a):samples(b) if b is not None else None]).copy()
def fade(x,start=.009,end=.047):
    i,j=min(len(x)//2,samples(start)),min(len(x)//2,samples(end))
    if i:x[:i]*=np.linspace(0,1,i,dtype='f')[:,None]
    if j:x[-j:]*=np.linspace(1,0,j,dtype='f')[:,None]
    return x
def band(x,hp=24,lp=None):
    for cutoff,kind in ((hp,'highpass'),(lp,'lowpass')):
        if cutoff:
            x=sosfilt(butter(2,cutoff,btype=kind,fs=SR,output='sos'),x,axis=0).astype('f')
    return x
def width(x,w):
    center=x.mean(axis=1,keepdims=True)
    return center+(x-center)*w
def balance(x,p):
    return x*np.sqrt(np.array([1-p,1+p],dtype='f'))
def grade(x,target):
    v=peak(x)
    if v<.0002:raise ValueError('Unusable source level')
    return x*(db(target)/v)
def normalize(x,loudness,limit):
    """Integrated programme gain with a common stereo gain envelope."""
    level=METER.integrated_loudness(x)
    if not np.isfinite(level):raise ValueError('Silent recording')
    x=x*db(loudness-level)
    ceiling=db(limit)
    if peak(x)>ceiling:
        # Hold peaks across the smoothing window instead of clipping samples.
        highs=maximum_filter1d(np.max(np.abs(x),axis=1),size=samples(.145)+1)
        mult=np.minimum(1.,ceiling/np.maximum(.00001,highs))
        x=x*uniform_filter1d(mult,size=samples(.087)+1)[:,None]
    return x
def dissolve(a,b,seconds):
    length=samples(seconds)
    assert length<min(len(a),len(b))
    pos=np.linspace(0,1,length,dtype='f')[:,None]
    bridge=a[-length:]*np.sqrt(1-pos)+b[:length]*np.sqrt(pos)
    return np.concatenate((a[:-length],bridge,b[length:]))
def seam(x,seconds):
    """Wrap the end across the beginning. The file boundary is an interior sample."""
    n=samples(seconds)
    assert len(x)>3*n
    t=np.linspace(0,1,n,dtype='f')[:,None]
    y=np.concatenate([x[n:-n],x[-n:]*np.sqrt(1-t)+x[:n]*np.sqrt(t)])
    return y
def panin(target,src,when,level=0,pan=0):
    i=samples(when)
    start=max(0,i);skip=max(0,-i)
    num=min(len(target)-start,len(src)-skip)
    if num<=0:raise ValueError('Cue outside reel')
    if pan:src=balance(src,pan)
    target[start:start+num]+=src[skip:skip+num]*db(level)
def write(path,x):
    if not .00001<peak(x)<.9999 or not np.isfinite(x).all():
        raise ValueError(str(path)+' invalid output '+str(peak(x)))
    if x.shape[1]==1:x=x[:,0]
    wavfile.write(str(path),SR,np.round(x*32767).astype('<i2'))
def sha(file):
    with file.open('rb') as reader:return hashlib.file_digest(reader,'sha256').hexdigest()

class Desk:
    def __init__(self,path,ffmpeg):
        self.path=path
        self.fxout=path/'UE'
        self.ff=ffmpeg
        self.prints={}
    @functools.lru_cache(maxsize=13)
    def source(self,stem):
        raw=SRC/(stem+'.flac')
        meta=MANIFEST[stem]
        if sha(raw)!=meta['sha256_file']:raise ValueError('Recording changed: '+stem)
        data=subprocess.check_output([self.ff,'-nostdin','-v','error','-xerror','-i',str(raw),
                                             '-map','0:a','-f','s16le','-'])
        if hashlib.sha256(data).hexdigest()!=meta['sha256_pcm16le']:raise ValueError('Audio checksum: '+stem)
        v=np.frombuffer(data,dtype='<i2').reshape(-1,2).astype('f')/32768.
        assert len(v)==samples(meta['seconds'])
        v.flags.writeable=False
        return v
    def clip(self,stem,a,b,speed=1.,hp=25,lp=15500):
        assert stem not in ('Asteria','FirstWatch','BlueHour','Kepler','GroundContact','Aegir','KeelOfLight')
        x=cut(self.source(stem),a,b)
        if speed!=1.:
            x=resample_poly(x,100,round(100*speed),axis=0).astype('f')
        return band(x,hp,lp)
    def deliver(self,name,x,repeat=False,stereo=False):
        if not stereo:
            x=x.mean(axis=1,keepdims=True)
        if repeat:
            # Compare against adjacent sample slopes to catch a hard wrap.
            slope=np.max(abs(x[0]-x[-1]))
            if slope>max(.002,1.03*np.max(np.abs(np.diff(x,axis=0)))):raise ValueError('Loop boundary '+name)
        if name in self.prints:raise ValueError('Duplicate sound '+name)
        self.fxout.mkdir(parents=True,exist_ok=True)
        fn=self.fxout/(name+'.wav')
        write(fn,x)
        self.prints[name]=dict(loop=bool(repeat),channels=x.shape[1],samples=len(x),peak=round(value(peak(x)),2),sha256=sha(fn))
    def save(self):
        target={q.stem for q in (HERE.parent/'Content/Acoustics').glob('*.uasset')}
        if set(self.prints)!=target:
            raise ValueError('Mismatch in game mix '+str(sorted(target^set(self.prints))))
        print('NEW_GAME_AUDIO',len(target),'of',len(self.prints),'loops',sum(v['loop'] for v in self.prints.values()))
        (self.fxout/'index.json').write_bytes((json.dumps(self.prints,sort_keys=True,indent=2)+'\n').encode())
    def mp3(self,stem):
        path=self.path/(stem+'.mp3')
        temp=self.path/(stem+'.edit.mp3')
        cmd=[self.ff,'-v','error','-nostdin','-xerror']
        subprocess.run(cmd+['-y','-i',str(self.path/(stem+'.wav')),'-codec:a','libmp3lame','-q:a','2',
            '-metadata','title=Past Perihelion | Prism','-metadata','artist=ZKD-YXQG / OpenAI Sound',str(temp)],check=True)
        subprocess.run(cmd+['-i',str(temp),'-f','null','-'],check=True)
        os.replace(temp,path)

def main():
    from StageFoley import surfaces
    from StageScore import performances, reels
    p=argparse.ArgumentParser()
    p.add_argument('output',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--mode',choices=['all','game','film'],default='all')
    args=p.parse_args()
    desk=Desk(args.output.resolve(),args.ffmpeg)
    if args.mode!='film':
        surfaces(desk)
        performances(desk)
        desk.save()
    if args.mode!='game':
        reels(desk)
    print('PRISM_SOUND_READY',args.mode)

if __name__=='__main__':
    main()
