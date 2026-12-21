"""Master from full-resolution renders. Run from the Unreal folder with an FFmpeg
build supporting libass, libx264 and AAC. The movie and game are frame-synchronous."""
import subprocess as sp, os, sys
from pathlib import Path
from struct import unpack
import argparse
root=Path(__file__).resolve().parents[2]
os.chdir(root)
exec((root/'Art/Prologue/Edit.py').read_text(encoding='utf-8-sig'))
cmd=argparse.ArgumentParser()
cmd.add_argument('--ffmpeg',default='ffmpeg')
cmd.add_argument('--stage',choices=['picture','sound','all'],default='all')
opt=cmd.parse_args()
FF=[opt.ffmpeg,'-hide_banner','-loglevel','error','-y']
work=Path('Saved/Reel')
work.mkdir(parents=True,exist_ok=True)
dst=Path('Content/Movies')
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
cap(3.3,13.4,'Title','近日点之后',r'\pos(536,626)\fad(1860,1530)\fsp16\t(0,9850,\fsp24)')
cap(4.11,13.09,'Latin','PAST PERIHELION',r'\pos(523,709)\fad(1840,1530)\fsp8\t(0,8990,\fsp11)')
card(18.2,25.44,'远航移民舰   ·   星穹七号','ASTERIA     /     07',812)
card(44.2,50.64,'自动航行中','FLIGHT CONTROL',805)
card(68.2,75.17,'第七休眠区   ·   生命维持稳定','CRYOGENICS     /     07')
line(89.75,93.88,'舰载智能　　检测到超新星辐射脉冲')
line(94.14,96.85,'主总线过载，切换至备用电源')
line(98.28,100.48,'避让雷达失去回波')
line(100.89,103.22,'自动导航失去姿态基准')
line(103.51,106.75,'偏转护罩离线')
line(116.1,118.96,'碰撞警告　　左舷推进舱')
line(126.02,128.88,'推进舱失压')
line(132.38,136.95,'主推进器无响应　　轨道正在衰减')
line(142.24,146.79,'姿态控制已切至应急迫降')
card(164.15,170.61,'冰封卫星   ·   北纬 61°','IMPACT SITE     /     07',803)
line(172.41,175.59,'剩余生命信号　　03')
line(175.91,179.39,'应急电量仅够复苏一人')
(work/'type.ass').write_bytes(captions.encode('utf-8-sig'))
hq=work/'Print.mp4';rt=work/'Exhibit.mp4'
if opt.stage!='sound':
    src=[(label,root/'Saved/Frames'/label/f'{k:04}.jpg') for label,duration,_ in cuts for k in range(1,1+duration*24)]
    assert len(src)==4320 and all(f.is_file() for key,f in src)
    filters='scale=2560:1072:in_range=full:out_range=tv:out_color_matrix=bt709:flags=lanczos,format=yuv420p,hqdn3d=1.05:0.85:2.6:2.3,ass=Saved/Reel/type.ass,fade=t=in:st=0:d=2.6,fade=t=out:st=178.5:d=1.5'
    p=sp.Popen(FF+['-threads','4','-f','image2pipe','-framerate','24','-vcodec','mjpeg','-i','pipe:0','-vf',filters,
          '-filter_threads','4','-threads','7','-c:v','libx264','-preset','medium','-crf','15.7','-g','48']+color+['-movflags','+faststart',str(hq)],stdin=sp.PIPE)
    try:
        for i,(label,f) in enumerate(src):
            blob=f.read_bytes()
            assert blob[:2]==b'\xff\xd8' and blob[-2:]==b'\xff\xd9',f
            p.stdin.write(blob)
            if not i%96:print('Dailies',label,i,flush=True)
    finally:p.stdin.close()
    assert p.wait()==0
    for turn in [1,2]:
        opts=FF+['-threads','4','-i',str(hq),'-filter_threads','4','-vf','scale=1920:804:flags=lanczos','-threads','7','-c:v','libx264','-b:v','4140k','-preset','medium','-profile:v','high','-level:v','4.1','-g','48','-pass',str(turn),'-passlogfile',str(work/'two')]+color
        sp.run(opts+(['-f','null',os.devnull] if turn==1 else [str(rt)]),check=True)
        print('Picture pass',turn,hq.stat().st_size,flush=True)
if opt.stage!='picture':
    for source,target in [(hq,'PastPerihelion-0.0.4-Opening.mp4'),(rt,'Content/Movies/Vigil.mp4')]:
        sp.run(FF+['-i',str(source),'-i','Audio/Vigil-Master.wav','-map','0:v','-map','1:a','-c:v','copy','-c:a','aac','-b:a','256k','-ar','48000','-movflags','+faststart','-t','180','-metadata','title=近日点之后 · 余温',target],check=True)
        print(target,Path(target).stat().st_size)
    assert (dst/'Vigil.mp4').stat().st_size<100*1024**2
