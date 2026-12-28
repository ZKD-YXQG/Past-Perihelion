"""Build one decoder configuration per HD reel from the validated 60 Hz master.

Short closed GOPs and zero B frames keep the last decoded sample available
until the end of the reel on readers that do not accept changing SPS/PPS.
"""
from pathlib import Path
import subprocess
import argparse
import hashlib
import os
import av
from PrismReel import segments,times

def compact(master,out,seconds,ffmpeg='ffmpeg',software=False,verify_only=False):
    # The cache key covers only picture packets. A sound revision must not
    # introduce another video generation or invalidate identical picture.
    h=hashlib.sha256(b'Prism compact v2 / 1920 804 / 60 Hz')
    with av.open(str(master)) as m:
        video=m.streams.video[0]
        assert (video.width,video.height,video.frames)==(3840,1608,seconds*60)
        for pkt in m.demux(video=0):
            if pkt.pts is not None:h.update(pkt)
    tag=out.with_suffix('.picture')
    fingerprint=h.hexdigest()
    fresh=tag.exists() and tag.read_text(encoding='ascii')==fingerprint and out.exists()
    if not fresh:
        if verify_only:raise ValueError('Rebuild '+out.name)
        tmp=out.with_suffix('.part.mp4')
        cmd=[ffmpeg,'-nostdin','-hide_banner','-loglevel','error','-xerror','-y',
            '-threads','5','-i',str(master),'-map','0:v:0','-map_metadata','-1','-map_chapters','-1',
            '-filter_threads','4','-vf','scale=1920:804:flags=lanczos,setsar=1,format=yuv420p',
            '-frames:v',str(60*seconds),'-fps_mode','passthrough']
        if software:
            cmd+=['-c:v','libx264','-preset','fast','-threads','5','-crf','16','-x264-params','open-gop=0:scenecut=0']
        else:
            cmd+=['-c:v','h264_nvenc','-preset','p5','-tune','hq','-rc','vbr','-spatial-aq','1',
                  '-aq-strength','7','-forced-idr','1','-zerolatency','1','-cq','17']
        cmd+=['-b:v','7M','-maxrate','8200k','-bufsize','6M','-profile:v','high','-level:v','4.2','-bf','0',
              '-g','60','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
              '-movie_timescale','60000','-video_track_timescale','60000',str(tmp)]
        subprocess.run(cmd,check=True)
    candidate=out if fresh else tmp
    with av.open(str(candidate)) as m:
        v=m.streams.video[0]
        assert v.average_rate==60 and v.frames==60*seconds and v.width==1920 and v.height==804
        index=0;last=-60
        for packet in m.demux(video=0):
            if packet.pts is None:continue
            assert packet.pts==packet.dts and packet.pts*v.time_base*60==index
            if packet.is_keyframe:last=index
            assert index-last<60
            index+=1
        assert index==60*seconds and candidate.stat().st_size<96_000_000
    if not fresh:
        os.replace(tmp,out)
        tag.write_text(fingerprint,encoding='ascii')
    print('HD_VIDEO_OK',out.name,seconds,flush=True)
    return out

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('production',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--software',action='store_true')
    opts=p.parse_args()
    cache=opts.production/'Reels'
    cache.mkdir(parents=True,exist_ok=True)
    base=Path(__file__).resolve().parents[2]/'Saved/KeplerReels'
    for (name,shots),duration in zip(segments,times):
        compact(base/(name+'_4K.mp4'),cache/(name+'-linear.mp4'),duration,opts.ffmpeg,opts.software)
