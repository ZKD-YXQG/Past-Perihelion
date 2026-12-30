"""Conform the fixed-clock editor witness. Meridian, an unbroken 300 s of game time. Game mixer only. No device access."""
# SPDX-License-Identifier: MIT
import argparse, math, subprocess, wave
from pathlib import Path
import av
from PIL import Image
import numpy as np
import pyloudnorm as pyln

FRAMES, FPS, RATE = 18000, 60, 48000
SECONDS = FRAMES // FPS
POINTS = [11, 188, 542, 1098, 1353, 1513, 1704, 1993, 2177, 2485, 2669, 2702, 2766, 2880, 2965, 3003, 3034, 3049, 3069, 3081, 3096, 3122, 3143, 3198, 3312, 3481, 3778, 3970, 4139, 4418, 4639, 4802, 4962, 5128, 5200, 5251, 5284, 5305, 5340, 5424, 5567, 5659, 5741, 5820, 5899, 5923, 6013, 6173, 6335, 6581, 6711, 6824, 6920, 6988, 7074, 7212, 7330, 7675, 7924, 8145, 8310, 8508, 8601, 8793, 9020, 9240, 9436, 9610, 9740, 9845, 10069, 10360, 10439, 10584, 10861, 11114, 11346, 11661, 11958, 12091, 12204, 12345, 12515, 12837, 12951,
          13010, 13142, 13297, 13448, 13564, 13667, 13719, 13812, 13971, 14002, 14177, 14255, 14446, 14626, 14864, 15001, 15277, 15575, 15720, 15888, 15997, 16133, 16296, 16424, 16584, 16782, 16975, 17085, 17186, 17349, 17488, 17629, 17754, 17844, 17995]

def require(ok, msg):
    if not ok:raise ValueError(msg)

def mix(saved):
    wav=saved/'MeridianMix.wav'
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
                ref=np.asarray(Image.open(folder/f'M{seen:05}.png').convert('RGB'),dtype='int16')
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
        # The natural performance spans 300 seconds. Include all shot and
        # interface changes; a second of silence would invalidate the capture.
        windows=sound[:RATE*SECONDS].reshape(-1,RATE//2,2)
        values=10*np.log10(1.e-12+np.mean(windows**2,axis=(1,2)))
        require(min(values[2:-2])>-47,(min(values),float(np.argmin(values))*.5))
    print(f"MERIDIAN_TAKE_OK {seen} frames / {len(errors)} source checks. Max RGB MAE {max(errors):.3f}. Audio {lufs:.2f} LUFS. Quietest interior half-second {min(values[2:-2]):.2f} dBFS.")

def main():
    global POINTS,SECONDS,FRAMES
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('saved',type=Path,help='Saved directory in the temporary, isolated witness profile')
    p.add_argument('output',type=Path)
    p.add_argument('--gallery',default='Meridian')
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--check-only',action='store_true')
    p.add_argument('--trial',action='store_true',help='Check the standalone 55-second departure trial')
    a=p.parse_args()
    if a.trial:
        SECONDS=55
        FRAMES=55*FPS
        POINTS=[10,116,321,509,660,827,968,1063,1171,1251,1368,1481,1633,1741,1923,2051,2168,2232,2296,2405,
                2473,2494,2588,2669,2710,2813,2944,3004,3041,3090,3134,3226,3295]
    folder=a.saved/'Screenshots'/a.gallery
    require({f.name for f in folder.glob('M*.png')}=={f'M{i:05}.png' for i in range(FRAMES)},'Incomplete source take')
    wav,gain=mix(a.saved)
    if not a.check_only:
        require(a.output.suffix=='.mp4' and not a.output.exists(),'Choose a new MP4 output')
        pending=a.output.with_suffix('.pending.mp4')
        args=[a.ffmpeg,'-n','-nostdin','-loglevel','error','-framerate',str(FPS),'-threads','2',
              '-i',str(folder/'M%05d.png'),'-i',str(wav),'-map','0:v','-map','1:a',
              '-map_metadata','-1','-filter_threads','2','-c:v','libx264','-threads','5',
              '-preset','fast','-crf','16','-g','60','-bf','3','-pix_fmt','yuv420p',
              '-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,setsar=1',
              '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
              '-af',f'volume={gain:.4f}dB,apad=pad_dur=0.05,atrim=duration={SECONDS},afade=t=out:st={SECONDS-.65:.3f}:d=0.65',
              '-c:a','aac','-b:a','256k','-ar',str(RATE),'-movflags','+faststart',
              '-metadata','title=Past Perihelion / Zenith / Gameplay','-metadata','artist=ZKD-YXQG',str(pending)]
        subprocess.run(args,check=True)
        verify(pending,folder)
        pending.rename(a.output)
    else:verify(a.output,folder)

if __name__=='__main__':main()
