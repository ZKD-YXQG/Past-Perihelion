"""Simulate the radiation upset on an existing *original* Asteria film roll.
The six clips retain a native 60 Hz camera exposure for every displayed frame.
Work on the luma and chroma planes separately, like the receiver in the game.
Do not contaminate the caption plane or the downloadable 0.0.8 negative.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import os, subprocess
import av
import numpy as np

def ease(t,a,b):
    x=max(0.,min(1.,(t-a)/(b-a)))
    return x*x*(3.-2.*x)

def severity(label,t):
    if label=='failure':
        # The local attitude display still has a short-lived shielded clock.
        return .046+.34*ease(t,.21,4.14)+.145*ease(t,6.11,9.45)
    return .165+.273*ease(t,.572,3.673)+.551*ease(t,4.58,5.91)

def convert(label,i,yuv,old,rng):
    t=i/60.
    h=yuv.shape[0]*2//3
    strength=severity(label,t)
    y=yuv[:h]
    rows=y.shape[0]
    line=int((29*i+81*np.sin(t*1.571))%rows)
    # Offset a few packets, never an entire frame. Timecode and geometry
    # remain in lockstep. Missing packets retain their previous sample.
    for j in range(int(1+14*strength)):
        a=int(rng.integers(0,rows-12)) if j else line
        b=min(rows,a+1+int(rng.integers(1,6)*strength))
        motion=int(rng.normal(0,17.)*strength)
        if j%4==1 and old is not None:y[a:b]=old[a:b]
        else:y[a:b]=np.roll(y[a:b],motion,axis=1)
    # Composite modest monochrome receiver noise. Keep symbols readable
    # throughout the board shot. Only the final isolated core loses sync.
    generation=rng.integers(-64,65,size=(rows,y.shape[1]//2),dtype=np.int16)
    noise=np.repeat(generation,2,axis=1).astype('f')
    gain=.4 if label=='failure' else .468
    rough=y.astype('f')+noise*(strength*gain)
    rolling=np.arange(rows,dtype='f')[:,None]
    rough+=np.sin(rolling*.711+t*22.)*strength*2.13
    rough-=np.exp(-np.square((rolling-line)/23.))*strength*9.
    if label=='disconnect':
        loss=ease(t,4.97,5.946)
        rough=16.+(rough-16.)*(1.-.889*loss)
    y[:]=np.clip(rough,16,235)
    c=yuv[h:].reshape(2,h//2,-1)
    for j in range(2):
        offset=round((1 if j else -1)*strength*(1.63+np.sin(t*17.)))
        ch=np.roll(c[j],offset,axis=1).astype('f')
        c[j]=np.clip(128+(ch-128)*(1.-strength**2*.671),16,240)
    return yuv

def develop(src,dst,label,seconds,ff):
    assert label in ('failure','disconnect') and src.resolve()!=dst.resolve()
    if dst.exists() and dst.stat().st_mtime>max(src.stat().st_mtime,Path(__file__).stat().st_mtime):return dst
    pending=dst.with_suffix('.developing.mp4')
    job=[str(ff),'-v','error','-nostdin','-y','-f','rawvideo','-pix_fmt','yuv420p',
         '-s:v','1920x804','-framerate','60','-i','pipe:0','-an','-c:v','libx264',
         '-threads','3','-preset','fast','-profile:v','high','-level:v','4.2','-bf','0','-g','60',
         '-x264-params','open-gop=0:scenecut=0','-b:v','7200k','-maxrate','8200k','-bufsize','6000k',
         '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
         '-movie_timescale','60000','-video_track_timescale','60000',str(pending)]
    rng=np.random.default_rng(77953 if label=='failure' else 77319)
    n=0;old=None
    with av.open(str(src)) as camera,subprocess.Popen(job,stdin=subprocess.PIPE) as proc:
        for picture in camera.decode(video=0):
            assert picture.width==1920 and picture.height==804
            assert picture.pts*picture.time_base*60==n
            original=picture.to_ndarray(format='yuv420p')
            result=convert(label,n,original.copy(),old,rng)
            proc.stdin.write(result.tobytes())
            old=original
            n+=1
        proc.stdin.close()
        if proc.wait():raise RuntimeError('Receiver encoding failed')
    assert n==seconds*60
    with av.open(str(pending)) as proof:
        assert [v.pts*v.time_base*60 for v in proof.decode(video=0)]==list(range(n))
    os.replace(pending,dst)
    print('RECEIVER',label,n,'native exposures',flush=True)
    return dst
