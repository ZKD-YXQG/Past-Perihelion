"""Lay the new 180 s crew mix under the conserved archive picture.
Use --install only on the working copy. The existing project video is the
source. A successfully verified pass is safe to repeat.
"""
from pathlib import Path
import argparse
import hashlib
import os
import subprocess
import wave
import av

def picture(path):
    fingerprint=hashlib.sha256()
    with av.open(str(path)) as reader:
        assert len(reader.streams.video)==1
        stream=reader.streams.video[0]
        assert stream.frames==10800 and stream.average_rate==60
        assert float(stream.time_base*stream.duration)==180.
        frames=set()
        for pkt in reader.demux(video=0):
            if pkt.pts is None:continue
            fingerprint.update(pkt)
            frames.add(pkt.pts*stream.time_base*60)
        assert frames==set(range(10800))
    return fingerprint.digest()

def main():
    p=argparse.ArgumentParser()
    p.add_argument('mix',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--install',action='store_true')
    a=p.parse_args()
    original=Path(__file__).resolve().parents[1]/'Content/Movies/Vigil.mp4'
    mix=a.mix/'Vigil.wav'
    with wave.open(str(mix)) as sound:
        assert sound.getnframes()==180*48000 and sound.getframerate()==48000 and sound.getnchannels()==2
    expected=picture(original)
    temp=a.mix/'Vigil.new.mp4'
    header=[a.ffmpeg,'-hide_banner','-nostdin','-xerror','-v','error']
    subprocess.run(header+['-y','-i',str(original),'-i',str(mix),'-map','0:v:0','-map','1:a:0',
                    '-map_metadata','-1','-map_chapters','-1','-c:v','copy','-ar','48000','-ac','2',
                    '-c:a','aac','-b:a','192k','-movflags','+faststart',str(temp)],check=True)
    assert temp.stat().st_size<99000000
    assert picture(temp)==expected
    with av.open(str(temp)) as reader:
        stream=reader.streams.audio[0]
        assert stream.rate==48000 and stream.channels==2 and abs(180-float(stream.time_base*stream.duration))<.005
    subprocess.run(header+['-threads','3','-i',str(temp),'-f','null','-'],check=True)
    if a.install:
        # Make the final rename on the same volume as the destination.
        import shutil
        ready=original.with_suffix('.verified')
        shutil.copyfile(temp,ready)
        assert picture(ready)==expected
        os.replace(ready,original)
    print('ARCHIVE_MIX_OK',180,expected.hex()[:16],temp.stat().st_size)

if __name__=='__main__':main()
