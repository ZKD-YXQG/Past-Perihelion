"""Build an offline bilingual shot viewer from a finished game film.
Example: python Art/Prologue/CutRoom.py D:/Kepler008 -o D:/Kepler008/Playtest/Review.html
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
    'assembly': ('轨道总装', 'Orbital assembly', 3172),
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
    'interrupt': ('请求接管', 'Wake request', 748),
    'sentience': ('主控接管', 'In command', 278),
    'nova': ('超新星', 'The radiation front', 391),
    'flash': ('母线过载', 'Bus surge', 161),
    'failure': ('惯导失效', 'Loss of guidance', 166),
    'disconnect': ('棱镜断联', 'Link loss', 211),
    'graze': ('左舷擦碰', 'Port-side impacts', 357),
    'corehit': ('推进舱破裂', 'Drive breach', 225),
    'coast': ('无动力滑行', 'Ballistic coast', 111),
    'bowshock': ('再入大气层', 'Atmospheric entry', 372),
    'strikeice': ('首次触冰', 'Ice impact', 318),
    'hush': ('冰原残骸', 'On the ice', 253),
    'pulse': ('触地重启', 'Ground restart', 452),
}


# Ten takes share one camera roll. Reuse the actual Blender cut boundaries,
# including the non-integer starts, without executing any scene-building code.
def assembly_cuts():
    captions=[
        ('双龙骨就位','Keel and frames',303),
        ('主机吊装','Main drives',694),
        ('反应堆与转换机','Reactor and conversion plant',1416),
        ('工质罐入座','Propellant tanks',1555),
        ('耐压舱对接','Pressure sections',2133),
        ('D07 隔离门','D07 pressure door',2434),
        ('管路锁合','Service coupling',2807),
        ('合壳前的剖面','Last open section',3172),
        ('舷侧蒙皮','Closing the shell',3550),
        ('船坞验收','Acceptance',3960)]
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

def thumbnail(ffmpeg, movie, n, poster=False):
    # Decode exactly one sample from the approved HD movie. Everything else
    # including the optional raw frame link stays on the local filesystem.
    result = subprocess.run([str(ffmpeg), '-nostdin', '-loglevel', 'error',
        '-ss', f'{n/FPS:.9f}', '-threads', '2', '-i', str(movie), '-map', '0:v:0',
        '-frames:v', '1', '-filter_threads', '1', '-vf', 'setsar=1' if poster else 'scale=320:134:flags=lanczos',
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
    if args.study:
        if args.reel or args.frames:raise ValueError('Use the complete HD preview in study mode')
        movies=[root/'Review/Asteria-HD60.mp4']
    elif not args.reel:
        movies = [root/'Deliverables'/f'Kepler-0.0.8-{q}60.mp4' for q in ('HD','4K')]
    else:
        # A single review reel is useful before assembly finishes.
        movies = [root/'Playtest'/f'Kepler-008B-{reels[0]+1:02d}-{args.reel}-{q}60.mp4'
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
        for key in shots:
            n = length[key]*FPS
            zh,en,still = LABELS[key]
            if not 1<=still<=n:
                raise ValueError(key)
            if args.frames:
                for a in (1,still,n):
                    if not (raw/key/f'{a:04d}.jpg').is_file():
                        raise ValueError(f'Incomplete source {key} / {a}')
            parts=assembly_cuts() if key=='assembly' else [(0,n,zh,en,still)]
            for first,count,title,name,hero in parts:
                small=thumbnail(args.ffmpeg,movies[0],cursor+hero-1)
                data['shots'].append([key,i+1,len(data['shots'])+1,cursor+first,count,title,name,small,first,n])
            cursor+=n
    data['frames']=cursor
    data['poster']=thumbnail(args.ffmpeg,movies[0],0,poster=True)
    assert cursor==sum(times[i] for i in reels)*FPS
    assert args.reel or (cursor==19080 and len(data['subs'])==42)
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
    p.add_argument('--study',action='store_true')
    p.add_argument('--frames',action='store_true',help='Provide direct links to local full resolution frames')
    p.add_argument('--reel',choices=[s for s,_ in segments])
    p.add_argument('--replace',action='store_true',help='Rebuild an existing generated page')
    build(p.parse_args())
