"""Native 60 fps conform and multiplex. Existing uncaptioned camera reels are copied
without transcoding. New shots keep one unique presentation timestamp per exposure."""
from pathlib import Path
from PrismReel import segments,length,times,new,flatten
from PrismCompact import compact
from FrameCut import span9,RELAY_SHOTS
from PrismReel import camera_source
import argparse,subprocess,os,hashlib,shutil,av,time
from scipy.io import wavfile
import numpy as np
p=argparse.ArgumentParser()
p.add_argument('production',type=Path)
p.add_argument('--archive',type=Path,help='Legacy archive for historical edits. The current edit is self-contained.')
p.add_argument('--ffmpeg',default='ffmpeg')
p.add_argument('--software',action='store_true')
p.add_argument('--available',action='store_true',help='Print just the rolls that have finished')
p.add_argument('--screening',action='store_true')
p.add_argument('--deploy',action='store_true',help='Install validated compact segments in Content/Movies')
p.add_argument('--sound-dir',type=Path,help='48 kHz stereo mixes from Audio/KeplerMix.py')
p.add_argument('--force-mix',action='store_true')
p.add_argument('--study',action='store_true',help='Assemble the current 1920x804 approval edit.')
p.add_argument('--reuse-hd',type=Path,help='Approved study camera clips (Work/Picture). Select only the matching 0.0.8 camera negatives.')
p.add_argument('--check',action='store_true')
a=p.parse_args()
project=Path(__file__).resolve().parents[2]
w=a.production.resolve()
daily=w/('Frames/1920_60' if a.study else 'Production/3840_60')
reels=w/('Work/Picture' if a.study else 'Reels')
if a.study and not a.archive:p.error('The HD study requires --archive pointing to the previous Reels folder.')
audio=a.sound_dir.resolve() if a.sound_dir else w/'SoundDesk/RevisionB'
prints=project/'Saved/KeplerReels'
dest=w/('Review' if a.study else 'Deliverables')
for path in (reels,prints,dest):path.mkdir(exist_ok=True,parents=True)
def run(cmd):
    subprocess.run([a.ffmpeg,'-y','-nostdin','-hide_banner','-loglevel','error','-xerror',*map(str,cmd)],check=True,cwd=str(reels))
def validate(file,small,seconds,final=True):
    width,height=(1920,804) if small else (3840,1608)
    with av.open(str(file)) as mov:
        v=mov.streams.video[0]
        assert v.codec_context.name=='h264'
        assert v.width==width and v.height==height,(file,v.width,v.height)
        assert v.frames==seconds*60 and v.average_rate==60 and v.duration*v.time_base==seconds,(file,v.frames,v.average_rate,v.time_base)
        if final:
            au=mov.streams.audio[0]
            assert (au.rate,au.channels)==(48000,2) and abs(float(au.time_base*au.duration)-seconds)<.025,(file,au.duration)
        frames=set()
        for pkt in mov.demux(video=0):
            if pkt.pts is None:continue
            at=pkt.pts*v.time_base*60
            assert at.denominator==1 and int(at) not in frames
            frames.add(int(at))
        assert frames==set(range(seconds*60)),file
    print('PTS',file.name,seconds*60,flush=True)
def study_roll(shot):
    # Every cut must have the same AVC parameters, also when it came from a
    # previously approved camera file. Do not resize the new review frames.
    seconds=length[shot]
    target=reels/(shot+'-HD.mp4')
    if a.check:
        validate(target,True,seconds,False)
        return target
    if a.reuse_hd and camera_source(shot)[0] not in RELAY_SHOTS:
        keep=a.reuse_hd.resolve()/(shot+'-HD.mp4')
        validate(keep,True,seconds,False)
        assert keep!=target
        if shot in ('failure','disconnect'):
            from Receiver import develop
            develop(keep,target,shot,seconds,a.ffmpeg)
            validate(target,True,seconds,False)
            return target
        if not target.is_file() or keep.read_bytes()!=target.read_bytes():
            shutil.copyfile(keep,target)
        return target
    roll,offset=camera_source(shot)
    if roll in span9:
        source=daily/roll
        seq=[source/('%04d.jpg'%(f+offset)) for f in range(1,seconds*60+1)]
        if not all(x.is_file() for x in seq):
            if a.available:return
            raise ValueError('Missing frames: '+shot)
        for item in seq:
            with item.open('rb') as st:
                assert st.seek(-2,2)>15000 and st.read()==b'\xff\xd9',item
        src=['-framerate',60,'-start_number',1+offset,'-i',source/'%04d.jpg']
        scale='scale=1920:804:in_range=full:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709'
    else:
        file=(a.archive/(shot+'-game.mp4')).resolve()
        validate(file,False,seconds,False)
        seq=[file];src=['-i',file]
        scale='scale=1920:804:flags=lanczos'
    if not target.exists() or target.stat().st_mtime<=max(f.stat().st_mtime for f in seq+[Path(__file__)]):
        tmp=target.with_suffix('.part.mp4')
        cmd=['-threads',4,*src,'-an','-frames:v',seconds*60,'-filter_threads',4,
             '-vf',scale+',setsar=1,format=yuv420p','-r',60,'-fps_mode','cfr']
        if a.software:
            cmd+=['-c:v','libx264','-preset','fast','-threads',4,'-crf',16,'-x264-params','open-gop=0:scenecut=0']
        else:
            cmd+=['-c:v','h264_nvenc','-preset','p5','-tune','hq','-rc','vbr','-spatial-aq',1,
                  '-aq-strength',7,'-forced-idr',1,'-zerolatency',1,'-cq',17]
        cmd+=['-b:v','7M','-maxrate','8200k','-bufsize','6M','-profile:v','high','-level:v','4.2',
              '-bf',0,'-g',60,'-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
              '-movie_timescale',60000,'-video_track_timescale',60000,tmp]
        run(cmd)
        validate(tmp,True,seconds,False)
        os.replace(tmp,target)
    else:validate(target,True,seconds,False)
    return target

def encode(shot):
    roll,offset=camera_source(shot)
    seconds=length[shot];src=daily/roll;count=seconds*60
    kind='game'
    name=shot+'-'+kind+'.mp4'
    if shot not in new:
        original=a.archive/name
        if not original.is_file():raise FileNotFoundError(original)
        return original
    target=reels/name
    if a.check:validate(target,False,seconds,False);return target
    seq=[src/('%04d.jpg'%(f+offset)) for f in range(1,count+1)]
    if not all(i.is_file() for i in seq):
        if a.available:return
        raise ValueError('Missing negative: '+shot)
    for file in seq:
        with file.open('rb') as image:
            assert image.seek(-2,2)>45000 and image.read()==b'\xff\xd9',file
    if target.is_file() and max(i.stat().st_mtime for i in seq)<target.stat().st_mtime:return target
    start=time.monotonic()
    tmp=target.with_suffix('.part.mp4')
    size='3840:1608'
    filt='scale='+size+':in_range=full:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709:flags=lanczos,format=yuv420p,setsar=1'
    cmd=['-threads',3,'-framerate',60,'-start_number',1+offset,'-i',src/'%04d.jpg','-an','-frames:v',count,
         '-filter_threads',3,'-vf',filt,'-r',60,'-fps_mode','cfr']
    if a.software:cmd+=['-c:v','libx264','-threads',4,'-preset','fast','-crf',16]
    else:cmd+=['-c:v','h264_nvenc','-preset','p5','-tune','hq','-rc','vbr','-spatial-aq',1,'-aq-strength',7,'-rc-lookahead',12,'-bf',3,'-cq',16]
    cmd+=['-b:v','39M','-maxrate','63M','-bufsize','90M',
          '-profile:v','high','-level:v','5.2','-g',120,'-pix_fmt','yuv420p','-color_primaries','bt709',
          '-color_trc','bt709','-colorspace','bt709','-movie_timescale',60000,'-video_track_timescale',60000,tmp]
    run(cmd);validate(tmp,False,seconds,False);os.replace(tmp,target)
    print('NEW',shot,kind,'%.2f s'%(time.monotonic()-start),flush=True)
    return target
def putList(title,items):
    listing=reels/(title+'.ffconcat')
    listing.write_text("ffconcat version 1.0\n"+''.join("file '%s'\nduration %d.000\n"%(Path(src).resolve().as_posix().replace("'","'\\''"),span) for src,span in items),encoding='utf-8')
    return ['-f','concat','-safe',0,'-i',listing]
def mux(target,small,items,score,additional=(),showcase=False):
    seconds=sum(sec for _,sec in items)
    tmp=target.with_suffix('.part.mp4')
    hz,raw=wavfile.read(score,mmap=True)
    assert hz==48000 and raw.shape==(seconds*hz,2),score
    args=putList(target.stem,items)+['-i',score,*additional,'-map','0:v:0','-map','1:a:0']
    if showcase:
        args+=['-map','2:0','-map','3:0','-c:s','mov_text','-metadata:s:s:0','language=zho','-metadata:s:s:1','language=eng',
            '-disposition:s:0','0','-disposition:s:1','0','-map_metadata','0','-map_chapters','4']
    else:args+=['-map_metadata','-1','-map_chapters','-1']
    args+=['-metadata','title=Past Perihelion  /  Relay','-metadata','artist=ZKD-YXQG',
           '-c:v','copy','-c:a','aac','-b:a','192k' if small else '320k','-ar',48000,'-ac',2,
           '-af',f'atrim=end_sample={seconds*48000},asetpts=PTS-STARTPTS','-t',seconds,
           '-movie_timescale',60000,'-video_track_timescale',60000,'-movflags','+faststart',tmp]
    run(args)
    if showcase:
        from OptionalCC import initial_off
        initial_off(tmp)
    validate(tmp,small,seconds);os.replace(tmp,target)
    print('ASSEMBLED',target,target.stat().st_size,flush=True)
def subtitles():
    def time7(t):
        v=round(t*1000)
        return '%02d:%02d:%02d,%03d'%(v//3600000,(v//60000)%60,(v//1000)%60,v%1000)
    offsets=np.cumsum([0]+times)
    files=[]
    for i,lang in enumerate(['zh','en']):
        lines=[]
        for j,(seg,beg,end,tag,*word) in enumerate(flatten()):
            offset=int(offsets[seg])
            lines.extend([str(j+1),time7(offset+beg)+' --> '+time7(offset+end),word[i],''])
        text_dir=dest/'Captions' if a.study else dest
        text_dir.mkdir(exist_ok=True)
        src=text_dir/(('Asteria-HD60.' if a.study else 'Relay-0.1.0.')+lang+'.srt')
        src.write_text('\n'.join(lines),encoding='utf-8');files.extend(['-i',src])
    titles=['地球同步轨道  /  Kepler Yard','入眠  /  Last watch','埃吉尔  /  Aegir','断联  /  The front','最后航向  /  Last burn','曙光  /  Ground contact']
    meta=reels/'Prism.ffmeta'
    meta.write_text(';FFMETADATA1\n'+''.join('[CHAPTER]\nTIMEBASE=1/1000\nSTART=%d\nEND=%d\ntitle=%s\n'%(1000*offsets[i],1000*offsets[i+1],t) for i,t in enumerate(titles)),encoding='utf-8')
    return files+['-f','ffmetadata','-i',meta]
complete=True
finished=set()
for small in ((True,) if a.study else (False,True)):
    series=[];cutOK=True
    for seg,(label,shots) in enumerate(segments):
        clip=prints/(label+('_HD.mp4' if small else '_4K.mp4'))
        if a.study:
            items=[(study_roll(shot),length[shot]) for shot in shots]
        elif small:
            if label not in finished:
                complete=False;cutOK=False;continue
            master=prints/(label+'_4K.mp4')
            video=compact(master,reels/(label+'-linear.mp4'),times[seg],a.ffmpeg,a.software,a.check)
            items=[(video,times[seg])]
        else:
            items=[(encode(shot),length[shot]) for shot in shots]
        if any(not v for v,_ in items):
            complete=False;cutOK=False;continue
        score=audio/(label+'.wav')
        if not score.is_file() and a.available:
            complete=False;cutOK=False;continue
        if not a.check and (a.force_mix or not clip.exists() or max(f.stat().st_mtime for f in [score]+[v for v,_ in items])>clip.stat().st_mtime):
            mux(clip,small,items,score)
        validate(clip,small,times[seg]);series.extend(items)
        if not small:finished.add(label)
        if small and a.deploy:
            target=project/'Content'/'Movies'/clip.name
            assert clip.stat().st_size<99_000_000
            if not target.is_file() or hashlib.sha256(target.read_bytes()).digest()!=hashlib.sha256(clip.read_bytes()).digest():shutil.copyfile(clip,target)
    if cutOK and a.screening:
        target=dest/('Asteria-HD60.mp4' if a.study else 'Relay-0.1.0-'+('HD60' if small else '4K60')+'.mp4')
        full=audio/'Prism.wav'
        if not a.check:
            if a.study or not small or not full.is_file():
                wavfile.write(full,48000,np.concatenate([wavfile.read(audio/(name+'.wav'),mmap=True)[1] for name,_ in segments]))
            mux(target,small,series,full,subtitles(),True)
        validate(target,small,sum(times))
        with av.open(str(target)) as show:
            assert len(show.streams.subtitles)==2
            ch=show.chapters() if callable(show.chapters) else show.chapters
            assert len(ch)==6 and 'title' in ch[0]['metadata']
print('PRISM_ALL_REELS_OK' if complete else 'PRISM_AVAILABLE_ONLY',flush=True)
