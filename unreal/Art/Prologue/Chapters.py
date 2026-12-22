"""Chapter navigation for the screening copy only, without another video encode."""
import argparse, hashlib, os, subprocess, tempfile
from pathlib import Path
from Edit import cuts

names={
    'limb':'晨昏线','wake':'星穹七号','keel':'沿龙骨前行','helm':'自动导航',
    'crossing':'07 号走廊','vault':'低温休眠区','glass':'平静的最后一刻',
    'nova':'超新星爆发','flash':'辐射抵达','failure':'雷达、导航与护罩失效',
    'stream':'碎石群','puncture':'推进舱破裂','orbit':'轨道衰减',
    'fall':'进入大气层','plough':'冰原迫降','hush':'余温','pulse':'三个生命信号'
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
            if (v.width,v.height,v.frames,v.average_rate,v.time_base*v.duration)!=(1920,1080,10800,60,180):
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
