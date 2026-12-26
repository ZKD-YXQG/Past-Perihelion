"""Chapter navigation for the screening copy only, without another video encode."""
import argparse, hashlib, os, subprocess, tempfile
from pathlib import Path
from Edit import cuts

names={
    'limb':'埃吉尔 / Aegir','wake':'曙光赤道 / Eos equator','keel':'碎石环 / Ring crossing','helm':'护盾回充 / Deflector',
    'crossing':'抵达程序 / Arrival protocol','vault':'低温休眠区 / Cryostasis','glass':'待命 / Standby',
    'nova':'超新星 / Supernova','flash':'主母线跳闸 / Overload','failure':'导航中断 / Guidance lost',
    'stream':'最后的回波 / Last return','puncture':'左舷撞击 / Port impact','orbit':'制动窗口 / Missed burn',
    'fall':'穿过云层 / Atmospheric entry','plough':'冰原撞击 / Ice shelf','hush':'北纬 61 度 / 61 north','pulse':'三人 / Three life signs'
}
def metadata():
    body=[';FFMETADATA1']
    start=0
    for label,seconds,_ in cuts:
        stop=start+seconds
        body.extend(['[CHAPTER]','TIMEBASE=1/1000',f'START={start*1000}',f'END={stop*1000}',f'title={names[label]}'])
        start=stop
    if start!=180:raise ValueError('Wrong duration')
    return '\n'.join(body)+'\n'
def chapterize(path,ffmpeg):
    import av
    path=Path(path)
    with tempfile.TemporaryDirectory(dir=path.parent) as temp:
        file=Path(temp)/'chapters.ffmeta'
        copy=Path(temp)/'bookmarked.mp4'
        file.write_bytes(metadata().encode('utf8'))
        subprocess.run([str(ffmpeg),'-nostdin','-hide_banner','-loglevel','error','-xerror',
            '-i',str(path),'-f','ffmetadata','-i',str(file),'-map','0:v:0','-map','0:a:0',
            '-map_metadata','0','-map_chapters','1','-c','copy','-video_track_timescale','60000',
            '-movie_timescale','60000','-movflags','+faststart',str(copy)],check=True)
        with av.open(str(copy)) as reel:
            v=reel.streams.video[0];a=reel.streams.audio[0]
            if (v.width,v.height) not in [(1920,1080),(3840,2160)] or (v.frames,v.average_rate,v.time_base*v.duration)!=(10800,60,180):
                raise ValueError('Check screening copy')
            if a.rate!=48000 or a.channels!=2 or abs(float(a.duration*a.time_base)-180)>.025:
                raise ValueError('Check mix')
        check=subprocess.run([str(ffmpeg),'-nostdin','-loglevel','error','-i',str(copy),
            '-f','ffmetadata','-'],stdout=subprocess.PIPE,check=True).stdout.decode('utf8')
        if check.count('[CHAPTER]')!=len(cuts) or any('title='+v not in check for v in names.values()):
            raise ValueError('Check chapter titles')
        os.replace(copy,path)
    with path.open('rb') as f:
        h=hashlib.sha256()
        while chunk:=f.read(1<<20):h.update(chunk)
        digest=h.hexdigest()
    path.with_suffix('.sha256').write_bytes((digest+'  '+path.name+'\n').encode())
    print('CHAPTERS_OK',len(cuts),path.name,path.stat().st_size)
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('movie',type=Path)
    cli.add_argument('--ffmpeg',default='ffmpeg')
    params=cli.parse_args()
    chapterize(params.movie,params.ffmpeg)
