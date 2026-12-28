"""Build an offline bilingual shot viewer from a finished game film.
Example: python Art/Prologue/CutRoom.py D:/Echo009 -o D:/Echo009/Playtest/Review.html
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
        ('龙骨焊车','Keel weld',96),
        ('主机轴承座','Bearing race',247),
        ('六机归位','Engine cradles',558),
        ('耐压段下放','Pressure train',669),
        ('舱段轴向收紧','Collar preload',856),
        ('反应堆与工质罐','Power and propellant',1002),
        ('CP-171 管路','Service coupling',1215),
        ('D07 隔离门','First passage',1404),
        ('合壳前的剖面','Last open section',1520),
        ('舷侧蒙皮','Shell closure',1740),
        ('散热翼基座','Radiator shoes',1932),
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
    if args.preview:
        if args.reel or args.frames or args.study:raise ValueError('Use a single preview mode')
        movies=[root/'Echo-0.0.9-HD60.mp4']
    elif args.study:
        if args.reel or args.frames:raise ValueError('Use the complete HD preview in study mode')
        movies=[root/'Review/Asteria-HD60.mp4']
    elif not args.reel:
        movies = [root/'Deliverables'/f'Echo-0.0.9-{q}60.mp4' for q in ('HD','4K')]
    else:
        # A single review reel is useful before assembly finishes.
        movies = [root/'Playtest'/f'Echo-009-{reels[0]+1:02d}-{args.reel}-{q}60.mp4'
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
    assert args.reel or (cursor==17160 and len(data['subs'])==42)
    if args.preview:
        play=root/'Echo-0.0.9-Gameplay60.mp4'
        groups=[['感知系统','Perception'],['最后一次变轨','Last burn'],['降级重启','Cold restart'],['局部接通','Local feeds']]
        # These are 60 Hz simulation ticks in Tests/EchoWitness.inl.
        cues=[
            (0,1,97,'测距脉冲','Ranging pulse'),(165,1,233,'舰体蓝图','Hull reconstruction'),
            (326,1,424,'光学接入','Optics'),(527,1,637,'检查三路读数','Commissioning'),
            (720,1,818,'舰背镜头','Dorsal lens'),(909,1,1004,'测距重建','Fused range view'),
            (1080,2,1150,'第一次撞击','First strike'),(1373,2,1457,'推力通道失效','Drive cascade'),
            (1613,2,1704,'干扰加剧','Loss of signal'),(1788,2,1873,'遥测中断','Last returns'),
            (1950,2,2136,'关机前的指令','Shutdown conditions'),(2202,3,2554,'触地自检','Contact diagnostics'),
            (2670,3,2766,'复苏一人','First survivor'),(2870,3,2920,'派员合闸','Send breaker crew'),
            (3067,4,3170,'维修机勘察','Rover survey'),(3195,4,3328,'维修机镜头','Rover feed'),
            (3331,4,3392,'旧记录与实况','Stored and live feeds'),
            (3570,4,3750,'启用发电机','Generator online'),(3802,4,4030,'棱镜供电','Power link'),
            (4232,4,4454,'信号稳定','Feeds restored')]
        demo=dict(sources=[url(play)],tracks=groups,frames=4500,raw='',shots=[],poster=thumbnail(args.ffmpeg,play,102,True),
            subs=[[.22,2.79,'感知系统正在启动。','Initializing perception systems.'],
                  [3.72,5.88,'舰体几何结构已载入。','Hull geometry loaded.'],
                  [6.8,8.65,'光学信号已接通。','Optical feeds online.'],
                  [22.16,24.63,'多台发动机故障。','Multiple engine failures.'],
                  [40.27,42.91,'检测到三组生命体征。','Three vital signs detected.'],
                  [71.07,74.04,'备用电源稳定。','Auxiliary power stable.']])
        for i,(start,group,hero,zh,en) in enumerate(cues):
            end=cues[i+1][0] if i+1<len(cues) else demo['frames']
            assert start<=hero<end
            demo['shots'].append(['ue',group,i+1,start,end-start,zh,en,thumbnail(args.ffmpeg,play,hero),start,demo['frames']])
        data['demo']=demo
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
    p.add_argument('--preview',action='store_true',help='Review the two local Echo films side by side in the supplied directory')
    p.add_argument('--study',action='store_true')
    p.add_argument('--frames',action='store_true',help='Provide direct links to local full resolution frames')
    p.add_argument('--reel',choices=[s for s,_ in segments])
    p.add_argument('--replace',action='store_true',help='Rebuild an existing generated page')
    build(p.parse_args())
