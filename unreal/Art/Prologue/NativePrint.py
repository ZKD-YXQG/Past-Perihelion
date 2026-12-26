"""Assemble contiguous native 60 Hz negatives. One frame in, one frame out.
The in-game master contains no burned-in titles. The screening editions have
localized titles and subtitles in the lower letterbox, plus seekable chapters.
"""
import argparse, hashlib, os, subprocess, time
from pathlib import Path
from struct import unpack
import av
from Edit import cuts,length
from FlightLog import cues,subs
from Chapters import metadata,names

parser=argparse.ArgumentParser()
parser.add_argument('workspace',type=Path)
parser.add_argument('--ffmpeg',default='ffmpeg')
parser.add_argument('--shot',choices=length)
parser.add_argument('--editions',default='game,zh,en')
parser.add_argument('--watch',action='store_true')
parser.add_argument('--assemble',action='store_true')
parser.add_argument('--audio',type=Path)
parser.add_argument('--software',action='store_true')
args=parser.parse_args()
root=args.workspace.resolve()
film=root/'Deliverables';film.mkdir(exist_ok=True,parents=True)
source=root/'Negative/3840_60';reels=root/'Reels';reels.mkdir(exist_ok=True)
mix=(args.audio or root/'Score/Latitude.wav').resolve()
kinds=args.editions.split(',')
assert all(k in ('game','zh','en','compact') for k in kinds)
duration={};sec=0
for k,d,_ in cuts:duration[k]=sec;sec+=d
def ass(lang):
    doc=r"""[Script Info]
ScriptType: v4.00+
PlayResX: 3840
PlayResY: 2160
ScaledBorderAndShadow: yes
WrapStyle: 2
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV,Encoding
Style: Name,Microsoft YaHei Light,137,&H00F9F8F0,&H00FFFFFF,&H970E0804,&H98040000,0,0,0,0,100,100,9,0,1,1,3,5,0,0,0,1
Style: Sky,Bahnschrift Light,47,&H00E6CF97,&H00FFFFFF,&H80070201,&H98040000,0,0,0,0,100,100,9,0,1,0,1,5,0,0,0,1
Style: Track,Bahnschrift,44,&H00ECD691,&H00FFFFFF,&H88000000,&H96000000,0,0,0,0,100,100,6,0,1,0,0,7,0,0,0,1
Style: Log,Microsoft YaHei,66,&H00F4F5F1,&H00FFFFFF,&H96000000,&H96000000,0,0,0,0,100,100,2,0,1,0,0,7,0,0,0,1
[Events]
Format: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text
"""
    if lang=='en':
        doc=doc.replace('Microsoft YaHei Light,137','Bahnschrift Light,115').replace('Microsoft YaHei,66','Bahnschrift,62')
    def stamp(t):return '0:%02d:%02d.%02d'%(t//60,int(t)%60,round(t*100)%100)
    for i,(a,b,tag,zh,en) in enumerate(cues):
        def line(style,x,y,txt,fade):
            return 'Dialogue: 0,%s,%s,%s,,0,0,0,,{\\pos(%d,%d)\\fad(%d,%d)}%s\n'%(stamp(a),stamp(b),style,x,y,fade,fade,txt)
        title=zh if lang=='zh' else en
        if i==0:
            doc+=line('Name',1920,1412,title,1330)
            doc+=line('Sky',1920,1563,tag,1500)
        else:
            doc+=line('Track',230,1931,tag,203)
            doc+=line('Log',226,1994,title,280)
    (reels/(lang+'.ass')).write_bytes(doc.encode())
def checknegative(key):
    directory=source/key
    count=length[key]*60
    if not directory.is_dir() or len(list(directory.glob('????.jpg')))!=count:return None
    fingerprints=hashlib.sha256();previous=None;repeats=0
    for i in range(1,count+1):
        f=directory/('%04d.jpg'%i)
        with open(f,'rb') as fp:
            head=fp.read(8192);fp.seek(-2,2);tail=fp.read(2)
        assert head[:2]==b'\xff\xd8' and tail==b'\xff\xd9',f
        offset=2
        while head[offset:offset+1]==b'\xff':
            if head[offset+1] in (192,193,194):
                assert unpack('>HH',head[offset+5:offset+9])==(1608,3840),f
                break
            offset+=2+int.from_bytes(head[offset+2:offset+4],'big')
        else:raise ValueError(f)
        size=f.stat().st_size
        fingerprints.update(('%d/%d '%(size,f.stat().st_mtime_ns)).encode())
        if size==previous and (directory/('%04d.jpg'%(i-1))).read_bytes()==f.read_bytes():repeats+=1
        previous=size
    print('NEGATIVE',key,count,'adjacent identical',repeats,flush=True)
    if repeats>=3:raise ValueError('unexpected still frames '+key)
    return fingerprints.hexdigest()
def size(kind):
    return (1920,804) if kind=='compact' else (3840,1608 if kind=='game' else 2160)
def validate(movie,kind,seconds,final=False):
    with av.open(str(movie)) as clip:
        v=clip.streams.video[0]
        assert (v.width,v.height)==size(kind) and v.frames==60*seconds and v.duration*v.time_base==seconds and v.average_rate==60, (movie,v.width,v.height,v.frames,v.average_rate,v.duration*v.time_base)
        if final:
            a=clip.streams.audio[0]
            assert a.channels==2 and a.rate==48000 and abs(float(a.duration*a.time_base)-seconds)<.025, a.duration
        assert v.codec_context.name=='h264'
        scale=v.time_base*60;seen=set()
        for pkt in clip.demux(video=0):
            if pkt.pts is None:continue
            stamp=pkt.pts*scale
            assert int(stamp)==stamp and stamp not in seen
            seen.add(int(stamp))
        assert seen==set(range(seconds*60)),movie
def ff(opts):
    subprocess.run([args.ffmpeg,'-hide_banner','-nostdin','-y','-loglevel','error','-xerror',*map(str,opts)],cwd=reels,check=True)
def one(key,kind,identity):
    stamp=reels/(key+'-'+kind+'.stamp')
    dst=reels/(key+'-'+kind+'.mp4')
    signed=identity+'-60p02-'+kind+str(args.software)
    if kind in ('zh','en'):signed+=hashlib.sha256((reels/(kind+'.ass')).read_bytes()).hexdigest()
    if dst.exists() and stamp.exists() and stamp.read_text()==signed:return
    t=time.monotonic();w,h=size(kind);d=length[key]
    filt=f'scale={w}:{804 if kind=="compact" else 1608}:in_range=full:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709:flags=lanczos,format=yuv420p,setsar=1'
    if kind in ('zh','en'):
        filt+=f',pad=3840:2160:0:276:color=black,settb=1/60,setpts=N+{duration[key]*60},ass={kind}.ass,setpts=N'
    part=dst.with_suffix('.part.mp4')
    base=['-threads',3,'-framerate',60,'-start_number',1,'-i',source/key/'%04d.jpg','-an','-frames:v',60*d,'-filter_threads',3,'-vf',filt,'-r',60,'-fps_mode','cfr']
    if args.software:
        tune=['-c:v','libx264','-threads',5,'-preset','fast','-crf',16]
    else:
        tune=['-c:v','h264_nvenc','-preset','p5','-tune','hq','-rc','vbr','-spatial-aq',1,'-aq-strength',7,'-rc-lookahead',12,'-bf',3,'-cq',16]
    if kind=='compact':tune+=['-b:v','3630k','-maxrate','3950k','-bufsize','6300k']
    else:tune+=['-b:v','38M','-maxrate','63M','-bufsize','90M']
    ff(base+tune+['-profile:v','high','-level:v','4.2' if kind=='compact' else '5.2','-g',120,'-pix_fmt','yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-movie_timescale',60000,'-video_track_timescale',60000,part])
    validate(part,kind,d)
    os.replace(part,dst);stamp.write_text(signed)
    print('PRINT',key,kind,dst.stat().st_size,'%.2fs'%(time.monotonic()-t),flush=True)
def assemble(kind):
    private=kind in ('game','compact')
    name={'game':'Equator-3840x1608-60p','zh':'Equator-4K60-zh','en':'Equator-4K60-en','compact':'Equator-1920x804-60p'}[kind]
    dst=(root if private else film)/(name+'.mp4')
    listing=reels/(kind+'.txt')
    listing.write_text(''.join("file '%s-%s.mp4'\nduration %d.000\n"%(k,kind,d) for k,d,_ in cuts),encoding='utf8')
    part=dst.with_suffix('.part.mp4')
    ch=reels/'chapters.ffmeta'
    ch.write_bytes(metadata().encode('utf8'))
    inp=['-f','concat','-safe',1,'-i',listing,'-i',mix]
    if not private:inp+=['-f','ffmetadata','-i',ch]
    ff(inp+['-map','0:v:0','-map','1:a:0','-map_metadata','-1' if private else '0','-map_chapters',-1 if private else 2,
            '-metadata','title=Past Perihelion  |  Equator','-metadata','artist=ZKD-YXQG','-c:v','copy','-c:a','aac',
            '-b:a','192k' if kind=='compact' else '320k','-ar',48000,'-ac',2,'-af','aresample=48000,atrim=end_sample=8640000,asetpts=PTS-STARTPTS','-t',180,
            '-movie_timescale',60000,'-video_track_timescale',60000,'-movflags','+faststart',part])
    validate(part,kind,180,True)
    if not private:
        with av.open(str(part)) as check:
            chapters=check.chapters()
            expected=[names[key] for key,_,_ in cuts]
            if [c['metadata'].get('title') for c in chapters]!=expected:
                raise ValueError('Missing chapter labels')
            if any(c['start']*c['time_base']!=duration[k] for c,(k,_,_) in zip(chapters,cuts)):
                raise ValueError('Chapter timing')
    if kind=='compact':assert part.stat().st_size<100000000
    os.replace(part,dst)
    print('ASSEMBLED',dst,dst.stat().st_size,flush=True)
for lng in ['zh','en']:ass(lng)
subs(film)
remaining=[args.shot] if args.shot else list(length)
if not args.assemble:
    while remaining:
        for k in list(remaining):
            if args.watch and not (source/k/('%04d.jpg'%(length[k]*60))).exists():continue
            fingerprint=checknegative(k)
            if not fingerprint:continue
            for kind in kinds:one(k,kind,fingerprint)
            remaining.remove(k)
        if not args.watch:break
        if remaining:
            if (root/'STOP_PRINT').exists():raise SystemExit('paused')
            time.sleep(18)
    if remaining:raise ValueError(remaining)
if not args.shot:
    for kind in kinds:assemble(kind)
