"""Conform the fixed-clock editor witness. Game mixer only. No device access."""
# SPDX-License-Identifier: MIT
import argparse, math, subprocess, wave
from pathlib import Path
import av
from PIL import Image
import numpy as np
import pyloudnorm as pyln

FRAMES, FPS, RATE = 7920, 60, 48000
SECONDS = FRAMES // FPS
POINTS = [53, 192, 395, 541, 647, 763, 897, 983, 1142, 1251, 1365, 1482, 1597, 1736, 1857, 1937, 2073, 2170, 2330, 2509, 2662, 2835, 3059, 3266, 3449, 3503, 3700, 3891, 4353, 4749, 4979, 5177, 5248, 5324, 5530, 5834, 5941, 6045, 6200, 6344, 6500, 6614, 6928, 7001, 7214, 7402, 7517, 7659, 7829, 7919]

def require(ok, msg):
    if not ok:raise ValueError(msg)

def mix(saved):
    wav=saved/'EchoMix.wav'
    with wave.open(str(wav),'rb') as f:
        require((f.getnchannels(), f.getsampwidth(), f.getframerate())==(2,2,RATE),'Expected stereo PCM16 at 48 kHz')
        require(abs(f.getnframes()-RATE*SECONDS)<=1024,'Mixer clock drift')
        samples=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').reshape(-1,2).astype('float32')/32768
    require(0<np.max(abs(samples))<.997,'Empty or clipped mixer recording')
    power=pyln.Meter(RATE).integrated_loudness(samples)
    gain=min(-21.2-power,-2.7-20*math.log10(np.max(abs(samples))))
    require(math.isfinite(gain) and -12<gain<14,'Review the audio bus level')
    print(f'MIX {len(samples)/RATE:.5f} s, {power:.2f} LUFS, review gain {gain:+.2f} dB',flush=True)
    return wav, gain

def verify(path,folder):
    seen=0
    errors=[]
    with av.open(str(path)) as c:
        require(len(c.streams.video)==len(c.streams.audio)==1,'Expected one picture and one soundtrack')
        v,a=c.streams.video[0],c.streams.audio[0]
        require((v.width,v.height,v.average_rate,v.frames)==(1920,1080,FPS,FRAMES),'Picture specification')
        require(a.sample_rate==RATE and a.channels==2 and abs(a.duration*a.time_base-SECONDS)<.023,'Audio specification')
        require(not v.start_time and not a.start_time,'Offset on first sample')
        v.thread_count=3
        for f in c.decode(v):
            require(f.pts*f.time_base*FPS==seen,'Nonmonotonic, missing or repeated presentation time')
            if seen in POINTS:
                ref=np.asarray(Image.open(folder/f'E{seen:04}.png').convert('RGB'),dtype='int16')
                out=f.to_ndarray(format='rgb24').astype('int16')
                errors.append(float(np.abs(ref-out).mean()))
                require(np.std(out)>3 and errors[-1]<8,(seen,errors[-1]))
            seen+=1
    require(seen==FRAMES and len(errors)==len(POINTS),'Incomplete witness')
    with av.open(str(path)) as c:
        sound=np.concatenate([p.to_ndarray() for p in c.decode(audio=0)],axis=-1).T.copy()
        require(abs(len(sound)-RATE*SECONDS)<=1024 and 0.01<np.max(abs(sound))<.993,'Decoded mixer')
        lufs=pyln.Meter(RATE).integrated_loudness(sound)
        require(-24.<lufs<-18.,'Presentation level')
        for at,end in ((16.5,18.1),(35.6,37.6),(58.2,63.4),(83.,85.3),(91.52,94.5),(122.5,125.2)):
            section=sound[round(at*RATE):round(end*RATE)]
            require(np.sqrt(np.mean(section**2))>.009,('Missing spoken report',at,end))
    print(f'RELAY_CAPTURE_OK {seen} frames / {len(errors)} source comparisons. Max RGB MAE {max(errors):.3f}. Audio {lufs:.2f} LUFS.')

def pickup(folder,prior,count):
    if not count and not prior:return
    require(prior and 0<count<=3460 and prior.resolve()!=folder.resolve(),'Invalid source range')
    error=[]
    for n in range(count+12):
        name=f'E{n:04}.png'
        source=prior/name
        current=folder/name
        require(not source.is_symlink() and not current.is_symlink(),'Unexpected link')
        if n<count:
            require(source.read_bytes()==current.read_bytes(),f'Wrong prefix {name}')
        else:
            a=np.asarray(Image.open(source).convert('RGB'),dtype='int16')
            b=np.asarray(Image.open(current).convert('RGB'),dtype='int16')
            require(a.shape==b.shape==(1080,1920,3),'Mismatched takes')
            error.append(float(np.abs(a-b).mean()))
    require(max(error)<3.5 and np.mean(error)<2.,f'Different scene at resume point {error}')
    print('PICKUP_OK',count,'existing pictures. Overlap Max RGB MAE',round(max(error),4),flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('saved',type=Path,help='Saved directory in the temporary, isolated witness profile')
    p.add_argument('output',type=Path)
    p.add_argument('--gallery',default='Live')
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--check-only',action='store_true')
    p.add_argument('--compare-prefix',type=Path)
    p.add_argument('--reuse',type=int,default=0)
    a=p.parse_args()
    folder=a.saved/'Screenshots'/a.gallery
    require({f.name for f in folder.glob('E*.png')}=={f'E{i:04}.png' for i in range(FRAMES)},'Incomplete source take')
    pickup(folder,a.compare_prefix,a.reuse)
    wav,gain=mix(a.saved)
    if not a.check_only:
        require(a.output.suffix=='.mp4' and not a.output.exists(),'Choose a new MP4 output')
        pending=a.output.with_suffix('.pending.mp4')
        args=[a.ffmpeg,'-n','-nostdin','-loglevel','error','-framerate',str(FPS),'-threads','2',
              '-i',str(folder/'E%04d.png'),'-i',str(wav),'-map','0:v','-map','1:a',
              '-map_metadata','-1','-filter_threads','2','-c:v','libx264','-threads','5',
              '-preset','fast','-crf','16','-g','60','-bf','3','-pix_fmt','yuv420p',
              '-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,setsar=1',
              '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
              '-af',f'volume={gain:.4f}dB,apad=pad_dur=0.05,atrim=duration={SECONDS},afade=t=out:st={SECONDS-.65:.3f}:d=0.65',
              '-c:a','aac','-b:a','256k','-ar',str(RATE),'-movflags','+faststart',
              '-metadata','title=Past Perihelion / Relay / Gameplay','-metadata','artist=ZKD-YXQG',str(pending)]
        subprocess.run(args,check=True)
        verify(pending,folder)
        pending.rename(a.output)
    else:verify(a.output,folder)

if __name__=='__main__':main()
