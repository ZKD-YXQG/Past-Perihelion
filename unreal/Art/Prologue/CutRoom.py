"""Build an offline bilingual shot viewer from a finished game film.
Example: python Art/Prologue/CutRoom.py D:/Relay010 -o D:/Relay010/Playtest/Review.html
"""
# SPDX-License-Identifier: MIT
import argparse
import ast
import base64
import json
import os
from pathlib import Path
import subprocess
from urllib.parse import quote

from PrismReel import segments, length, times, flatten

HERE = Path(__file__).resolve().parent
FPS = 60
# A representative exposure for the thumbnail. Opening a shot starts on its
# first frame, not the thumbnail. Keys are also used as the folder names.
LABELS = {
    'assembly': ('轨道总装', 'Orbital assembly', 1520),
    'join': ('三号推进器', 'Seam weld', 121),
    'bootstrap': ('总线自检', 'Bus diagnostics', 253),
    'genesis': ('六路回声', 'First light', 331),
    'post': ('主控上线', 'On the bridge', 203),
    'burn': ('离港点火', 'Departure burn', 401),
    'crossing': ('清洁车请求通行', 'K-04 requests entry', 486),
    'vault': ('休眠区', 'Stasis ward', 298),
    'stasis': ('最后的值班员', 'Last watch', 475),
    'limb': ('埃吉尔与曙光', 'Aegir and Eos', 852),
    'wake': ('穿越环面', 'The ring plane', 561),
    'shield': ('偏转护盾', 'Deflection', 313),
    'interrupt': ('冲击越限', 'Impact threshold', 365),
    'sentience': ('棱镜唤醒', 'Wake pulse', 255),
    'answer': ('驾驶舱接管', 'Bridge takeover', 253),
    'nova': ('超新星', 'The radiation front', 391),
    'flash': ('母线过载', 'Bus surge', 161),
    'failure': ('惯导失效', 'Loss of guidance', 166),
    'disconnect': ('棱镜断联', 'Link loss', 211),
    'graze': ('左舷擦碰', 'Port-side impacts', 357),
    'corehit': ('推进舱破裂', 'Drive breach', 225),
    'coast': ('掠过晨昏线', 'Limb crossing', 451),
    'bowshock': ('再入大气层', 'Atmospheric entry', 372),
    'strikeice': ('首次触冰', 'Ice impact', 318),
    'hush': ('冰原残骸', 'On the ice', 253),
    'pulse': ('触地重启', 'Ground restart', 452),
}


# Twelve takes share one camera roll. Reuse the actual Blender cut boundaries,
# including the non-integer starts, without executing any scene-building code.
def assembly_cuts():
    captions=[
        ('龙骨焊车','Keel weld',96),
        ('主机轴承座','Bearing race',247),
        ('六机归位','Engine cradles',558),
        ('耐压段下放','Pressure train',669),
        ('舱段轴向收紧','Collar preload',856),
        ('反应堆与工质罐','Power and propellant',1002),
        ('CP-171 锁环','Bayonet coupling',1215),
        ('D07 隔离门','First passage',1404),
        ('合壳前的剖面','Last open section',1520),
        ('舷侧蒙皮','Shell closure',1740),
        ('散热翼展开','Radiator deployment',1951),
        ('船坞移交','Hand-over',2089)]
    tree=ast.parse((HERE/'Shipwright.py').read_text('utf-8-sig'))
    assignment,=[s for s in tree.body if isinstance(s,ast.Assign) and isinstance(s.targets[0],ast.Name)
                 and s.targets[0].id=='shots10']
    intervals=ast.literal_eval(assignment.value)
    assert len(captions)==len(intervals)
    pos=0
    for (a,b,*_),(zh,en,hero) in zip(intervals,captions):
        first,last=round(a*FPS),round(b*FPS)
        assert first==pos and first<hero<=last
        yield first,last-first,zh,en,hero
        pos=last
    assert pos==length['assembly']*FPS

def thumbnail(ffmpeg, movie, n, poster=False, gameplay=False):
    # Decode exactly one sample from the approved HD movie. Everything else
    # including the optional raw frame link stays on the local filesystem.
    result = subprocess.run([str(ffmpeg), '-nostdin', '-loglevel', 'error',
        '-ss', f'{n/FPS:.9f}', '-threads', '2', '-i', str(movie), '-map', '0:v:0',
        '-frames:v', '1', '-filter_threads', '1', '-vf', 'setsar=1' if poster else ('scale=320:180:flags=lanczos' if gameplay else 'scale=320:134:flags=lanczos'),
        '-an', '-c:v', 'mjpeg', '-q:v', '2' if poster else '4', '-threads', '1', '-f', 'image2pipe', '-'],
        check=True, stdout=subprocess.PIPE)
    if not result.stdout.startswith(b'\xff\xd8') or not result.stdout.endswith(b'\xff\xd9'):
        raise ValueError(f'Frame {n} unavailable')
    return 'data:image/jpeg;base64,' + base64.b64encode(result.stdout).decode('ascii')


def build(args):
    root = args.root.resolve()
    target = args.output.resolve()
    if target.suffix.lower() != '.html' or not target.parent.is_relative_to(root):
        raise ValueError('Choose an HTML output within the screening directory')
    if target.exists() and (not args.replace or
        'name="pp-cut-room"' not in target.read_text('utf-8')[:1024]):
        raise FileExistsError('Use a new name or explicitly replace an earlier generated view')
    target.parent.mkdir(parents=True, exist_ok=True)
    def url(p):
        return quote(Path(os.path.relpath(p, target.parent)).as_posix(),safe='/.-_')

    reels = [n for n,(key,_) in enumerate(segments) if not args.reel or args.reel==key]
    if args.preview:
        if args.reel or args.frames or args.study:raise ValueError('Use a single preview mode')
        movies=[root/'Zenith-0.1.2-HD60.mp4']
    elif args.study:
        if args.reel or args.frames:raise ValueError('Use the complete HD preview in study mode')
        movies=[root/'Review/Asteria-HD60.mp4']
    elif not args.reel:
        movies = [root/'Deliverables'/f'Relay-0.1.0-{q}60.mp4' for q in ('HD','4K')]
    else:
        # A single review reel is useful before assembly finishes.
        movies = [root/'Playtest'/f'Relay-010-{reels[0]+1:02d}-{args.reel}-{q}60.mp4'
                  for q in ('HD','4K')]
    for p in movies:
        if not p.is_file() or p.stat().st_size < 100000:
            raise FileNotFoundError(p.name)
    keys = [k for _,shots in segments for k in shots]
    if list(LABELS)!=keys:
        raise ValueError('Update the viewer names for this cut')
    raw = root/'Production/3840_60'
    data = {'fps':FPS, 'sources':[url(p) for p in movies], 'shots':[],
            'raw':url(raw)+'/' if args.frames else '', 'subs':[]}
    cursor = 0
    for i in reels:
        _, shots = segments[i]
        for group,start,end,_,zh,en in flatten():
            if group==i:
                data['subs'].append([cursor/FPS+start, cursor/FPS+end, zh, en])
        if args.preview:
            import sys
            sys.path.insert(0,str(HERE.parent/'Zenith'))
            import Splice
            data.setdefault("optics",[])
            for first,count,item in Splice.segments(segments[i][0]):
                small=thumbnail(args.ffmpeg,movies[0],cursor+item.still)
                n=Splice.NEW[item.roll] if item.roll in Splice.NEW else length[item.roll]*FPS
                if item.handle:
                    data['optics'].append([cursor,item.handle,item.method])
                data['shots'].append([item.roll,i+1,len(data['shots'])+1,cursor,count,item.cn,item.en,small,item.src-1,n])
                cursor+=count
            continue
        for key in shots:
            n = length[key]*FPS
            zh,en,still = LABELS[key]
            if not 1<=still<=n:
                raise ValueError(key)
            if args.frames:
                for a in (1,still,n):
                    from PrismReel import camera_source
                    roll,shift=camera_source(key)
                    if not (raw/roll/f'{a+shift:04d}.jpg').is_file():
                        raise ValueError(f'Incomplete source {key} / {a}')
            parts=assembly_cuts() if key=='assembly' else [(0,n,zh,en,still)]
            for first,count,title,name,hero in parts:
                small=thumbnail(args.ffmpeg,movies[0],cursor+hero-1)
                data['shots'].append([key,i+1,len(data['shots'])+1,cursor+first,count,title,name,small,first,n])
            cursor+=n
    data['frames']=cursor
    data['poster']=thumbnail(args.ffmpeg,movies[0],0,poster=True)
    assert cursor==sum(times[i] for i in reels)*FPS
    assert args.reel or (cursor==17160 and len(data['subs'])==42)
    if args.preview:
        from MeridianCues import GROUPS, CUES, FRAMES, GUIDE
        play=root/'Zenith-0.1.2-Gameplay60.mp4'
        cues=CUES
        demo=dict(sources=[url(play)],tracks=GROUPS,frames=FRAMES,raw='',shots=[],
            poster=thumbnail(args.ffmpeg,play,4434,True),subs=GUIDE)
        for i,(start,group,hero,zh,en) in enumerate(cues):
            end=cues[i+1][0] if i+1<len(cues) else demo['frames']
            assert start<=hero<end
            demo['shots'].append(['ue',group,i+1,start,end-start,zh,en,thumbnail(args.ffmpeg,play,hero,gameplay=True),start,demo['frames']])
        data['demo']=demo
        import TrialCues
        startFile=root/'Zenith-0.1.2-Flight60.mp4'
        trial=dict(sources=[url(startFile)],tracks=TrialCues.GROUPS,frames=TrialCues.FRAMES,raw='',shots=[],
            poster=thumbnail(args.ffmpeg,startFile,2168,True),subs=TrialCues.GUIDE)
        for i,(start,group,hero,zh,en) in enumerate(TrialCues.CUES):
            end=TrialCues.CUES[i+1][0] if i+1<len(TrialCues.CUES) else trial['frames']
            assert start<=hero<end
            trial['shots'].append(['trial',group,i+1,start,end-start,zh,en,
                thumbnail(args.ffmpeg,startFile,hero,gameplay=True),start,trial['frames']])
        data['trial']=trial
        # Keep shortcuts, active segments and review links on the same frame
        # addresses as the cut list, even if the assembly is edited again.
        data['highlights']=[]
        def highlight(slug,stream,first,final,zh,en):
            shots=stream['shots']
            i,=[k for k,s in enumerate(shots) if s[5]==first]
            j,=[k for k,s in enumerate(shots) if s[5]==final]
            assert i<=j
            data['highlights'].append([slug,2 if stream is trial else int(stream is demo),shots[i][3],
                                       shots[j][3]+shots[j][4],zh,en])
        highlight('yard',data,'船坞的眼睛','拖船撤离','船坞','Shipyard')
        highlight('voice',data,'六路回声','六路回声','注入','First light')
        highlight('time',data,'远航守时','远航守时','舰钟','Clock')
        highlight('wake',data,'冲击越限','驾驶舱接管','唤醒','Wake pulse')
        highlight('entry',data,'掠过晨昏线','首次触冰','迫降','Entry')
        highlight('blue',trial,'舰背光学镜','独立环视','大气','Earth')
        highlight('burn',trial,'主机全开','余热排放','推力','Thrust')
        highlight('call',demo,'第十七次广播','拖船挂索','回电','The call')
        highlight('hop',demo,'垂直离地','停机坪','越极飞行','Suborbital hop')
        highlight('handshake',demo,'送达舰钟','行星临时互联网','首次联网','Uplink')
        highlight('flight',demo,'白鹭起飞','高空扫描','白鹭','Heron')
        highlight('sea',demo,'海燕离港','潮位浮标','海燕','Petrel')
        highlight('helm',demo,'接入复航镜头','探地雷达','复航接管','Ride along')
        highlight('chart',demo,'海图定位','海图定位','海图','Chart')
    template=(HERE/'CutRoom.html').read_text('utf-8')
    if template.count('/*CUT_DATA*/null')!=1:
        raise ValueError('Unknown layout')
    encoded=json.dumps(data, ensure_ascii=False, separators=(',',':')).replace('<',r'\u003c')
    body=template.replace('/*CUT_DATA*/null',encoded)
    pending=target.with_suffix('.html.pending')
    with pending.open('x',encoding='utf-8',newline='\n') as out:
        out.write(body)
    pending.replace(target)
    print('CUT_ROOM_OK',len(data['shots']),'shots',cursor,'frames',len(data['subs']),'cues')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('-o','--output',type=Path,required=True)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--preview',action='store_true',help='Review the three local Zenith films side by side in the supplied directory')
    p.add_argument('--study',action='store_true')
    p.add_argument('--frames',action='store_true',help='Provide direct links to local full resolution frames')
    p.add_argument('--reel',choices=[s for s,_ in segments])
    p.add_argument('--replace',action='store_true',help='Rebuild an existing generated page')
    build(p.parse_args())
