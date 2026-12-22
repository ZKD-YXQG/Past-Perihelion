"""Master from full-resolution renders. Run from the Unreal folder with an FFmpeg
build supporting libass, libx264 and AAC. The movie and game are frame-synchronous."""
import subprocess as sp, os, sys
from pathlib import Path
from struct import unpack
import hashlib, json
import argparse
root=Path(__file__).resolve().parents[2]
os.chdir(root)
exec((root/'Art/Prologue/Edit.py').read_text(encoding='utf-8-sig'))
cmd=argparse.ArgumentParser()
cmd.add_argument('--ffmpeg',default='ffmpeg')
cmd.add_argument('--width',type=int,default=3840)
cmd.add_argument('--fps',type=int,choices=[24,30,48,60],default=60)
cmd.add_argument('--shot',choices=list(length))
cmd.add_argument('--mobile',action='store_true')
cmd.add_argument('--check-only',action='store_true')
cmd.add_argument('--captions-only',action='store_true')
cmd.add_argument('--interpolated',action='store_true',help='Include the low-resolution motion interpolation disclosure on the review print')
opt=cmd.parse_args()
FF=[opt.ffmpeg,'-hide_banner','-loglevel','error','-y']
work=Path('Saved/Reel')
work.mkdir(parents=True,exist_ok=True)
dst=Path('Saved/Cinema')
dst.mkdir(parents=True,exist_ok=True)
color=['-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-pix_fmt','yuv420p']
captions=r"""[Script Info]
ScriptType: v4.00+
PlayResX: 2560
PlayResY: 1072
ScaledBorderAndShadow: yes
WrapStyle: 2
[V4+ Styles]
Format: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV,Encoding
Style: Title,Microsoft YaHei Light,96,&H00F2EEEB,&H00FFFFFF,&H960D0803,&H96000000,0,0,0,0,100,100,19,0,1,0.5,0,5,0,0,0,1
Style: Latin,Bahnschrift Light,33,&H00DDBD9B,&H00FFFFFF,&H95090904,&H95000000,0,0,0,0,100,100,10,0,1,0.4,0,5,0,0,0,1
Style: Data,Bahnschrift,33,&H00E4C2A1,&H00FFFFFF,&H5E110A03,&HA0000000,0,0,0,0,100,100,6,0,1,1,1,7,0,0,0,1
Style: Field,Microsoft YaHei,45,&H00F0F0EE,&H00FFFFFF,&H6E190C04,&H96000000,0,0,0,0,100,100,4,0,1,1,2,7,0,0,0,1
Style: Line,Microsoft YaHei,44,&H00F7F5EE,&H00FFFFFF,&H5B1C120C,&H71010000,0,0,0,0,100,100,3,0,1,1.7,2,2,100,100,49,1
[Events]
Format: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text
"""
def stamp(t):
    h,r=divmod(round(100*t),360000);m,r=divmod(r,6000)
    return f'{h}:{m:02d}:{r//100:02d}.{r%100:02d}'
def cap(a,b,sty,txt,eff):
    global captions
    captions+=f'Dialogue: 0,{stamp(a)},{stamp(b)},{sty},,0,0,0,,{{{eff}}}{txt}\n'
def card(a,b,txt,sub,y=833,x=164):
    cap(a,b,'Data',sub,fr'\pos({x},{y})\fad(720,760)')
    cap(a+.27,b,'Field',txt,fr'\pos({x},{y+44})\fad(770,800)')
def line(a,b,txt):
    cap(a,b,'Line',txt,r'\fad(180,240)')
if opt.interpolated:
    if not opt.captions_only:cmd.error('Use Review.py for an interpolated print')
    cap(.5,8.4,'Line','本片头采用低分辨率渲染和光流补帧，快速运动时可能出现重影。',r'\an2\pos(1280,1002)\fs40\bord1.8\fad(360,650)')
cap(3.3,13.4,'Title','近日点之后',r'\pos(536,626)\fad(1860,1530)\fsp16\t(0,9850,\fsp24)')
cap(4.11,13.09,'Latin','PAST PERIHELION',r'\pos(523,709)\fad(1840,1530)\fsp8\t(0,8990,\fsp11)')
card(18.2,25.44,'远航移民舰   ·   星穹七号','ASTERIA     /     07',812)
card(44.2,50.64,'自动航行中','FLIGHT CONTROL',805)
card(68.2,75.17,'第七休眠区   ·   生命维持稳定','CRYOGENICS     /     07')
line(88.95,91.26,'舰载智能　　恒星亮度急剧上升')
line(92.26,94.45,'确认超新星爆发　　高能辐射抵达')
line(94.78,96.86,'主总线过载，正在切换备用电源')
line(98.38,100.46,'回波互相重叠，无法识别前方目标')
line(100.82,103.21,'星敏感器失锁　　自动导航偏离航线')
line(103.78,106.64,'偏转线圈逐组断开　　左舷暴露')
line(116.1,118.96,'碰撞警告　　左舷推进舱')
line(126.02,128.88,'推进舱失压')
line(132.38,136.95,'主推进器无响应　　轨道正在衰减')
line(142.24,146.79,'姿态控制已切至应急迫降')
card(164.15,170.61,'冰封卫星   ·   北纬 61°','IMPACT SITE     /     07',803)
line(172.41,175.59,'剩余生命信号　　03')
line(175.91,179.39,'应急电量仅够复苏一人')
(work/('flight-review.ass' if opt.interpolated else 'flight.ass')).write_bytes(captions.encode('utf-8-sig'))
if opt.captions_only:sys.exit(0)
rate=opt.fps
height=round(opt.width*804/1920/2)*2
directory=Path(os.environ.get('PP_FRAME_ROOT',root/'Saved/HFR')).resolve()/f'{opt.width}_{rate}'
sound=root/'Audio/Vigil-HFR.wav'
basename=f'Afterglow-{opt.width}x{height}-{rate}p'
timeline=[]
t0=0
inpoint=0
for label,duration,_ in cuts:
    if opt.shot is None or label==opt.shot:
        if opt.shot:
            basename+='-'+label
            inpoint=t0
        timeline.extend((label,directory/label/f'{k:04}.jpg') for k in range(1,duration*rate+1))
    t0+=duration
assert t0==180
seconds=len(timeline)//rate
assert len(timeline)==seconds*rate
missing=[str(f) for key,f in timeline if not f.is_file()]
if missing:raise SystemExit(f'Missing {len(missing)} native frames, first {missing[0]}')
if not sound.exists():raise SystemExit('Run Audio/InstrumentPass.py before mastering')
def scan(data):
    # Read the native SOF marker, never silently upscale a preview.
    if data[:2]!=b'\xff\xd8' or data[-2:]!=b'\xff\xd9':return None
    i=2
    while i+10<len(data) and data[i]==255:
        if data[i+1] in (192,193,194):return unpack('>HH',data[i+5:i+9])
        i+=2+int.from_bytes(data[i+2:i+4],'big')
    return None
def encode(high):
    profile='5.2' if high else '5.1'
    name=basename if high else basename+'-mobile'
    out=dst/(name+'.mp4');temp=dst/(name+'.part.mp4')
    args=FF+['-xerror','-threads','3','-f','image2pipe','-framerate',str(rate),'-vcodec','mjpeg','-i','pipe:0',
             '-ss',str(inpoint),'-i',str(sound),'-map','0:v','-map','1:a','-filter_threads','4']
    size=f'{opt.width}:{height}' if high else '2560:1072'
    filters=f'scale={size}:in_range=full:out_range=tv:out_color_matrix=bt709:flags=lanczos,format=yuv420p,setsar=1'
    # The master retains one output frame per native render. No temporal synthesis.
    filters+=f',setpts=PTS+{inpoint}/TB,ass=Saved/Reel/flight.ass,fade=t=in:st=0:d=2.6,fade=t=out:st=178.5:d=1.5,setpts=PTS-STARTPTS'
    args+=['-vf',filters,'-threads','8','-c:v','libx264','-profile:v','high','-level:v',profile,
           '-preset','fast','-crf','16.3' if high else '18','-maxrate','74M' if high else '22M','-bufsize','80M' if high else '30M',
           '-g',str(rate*2),'-fps_mode','passthrough','-video_track_timescale',str(rate*1000)]+color
    args+=['-c:a','aac','-b:a','320k' if high else '224k','-ar','48000','-t',str(seconds),
           '-metadata','title=近日点之后 · 余温','-movflags','+faststart',str(temp)]
    pipe=None if opt.check_only else sp.Popen(args,stdin=sp.PIPE)
    digest=hashlib.sha256();prev=None
    try:
        for i,(key,f) in enumerate(timeline):
            buf=f.read_bytes()
            if scan(buf)!=(height,opt.width):raise ValueError('Invalid frame '+str(f))
            checksum=hashlib.sha256(buf).digest()
            if prev==checksum:raise ValueError('Unexpected repeated render '+str(f))
            prev=checksum;digest.update(checksum)
            if pipe:pipe.stdin.write(buf)
            if not i%(rate*5):print(name,i,key,flush=True)
    except BaseException:
        if pipe:
            pipe.terminate();pipe.wait()
        raise
    if pipe:
        pipe.stdin.close()
        if pipe.wait():raise RuntimeError('Encoder failed')
        # Write the MP4 movie header on the same integer clock as the video.
        # A second mux avoids the last-sample truncation in some libav builds.
        index=dst/(name+'.index.mp4')
        sp.run(FF+['-xerror','-i',str(temp),'-c','copy','-video_track_timescale',str(rate*1000),
                   '-movie_timescale',str(rate*1000),'-movflags','+faststart',str(index)],check=True)
        os.replace(index,out)
        temp.unlink()
    report={'frames':len(timeline),'source_dimensions':[opt.width,height],'frame_rate':rate,
            'seconds':seconds,'start':inpoint,'render_digest':digest.hexdigest()}
    (dst/(name+'.json')).write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
    print('SOURCE_FRAMES_OK',report,flush=True)
encode(True)
if opt.mobile and not opt.check_only:encode(False)
