"""Original motion-picture conform. 1920 x 804 native image, progressive 60 Hz.
Input: the unlettered Prism negatives, including any archived short camera roll
that exists only as the HD intermediate, and Blender renders from Expose.py.
The six audio stems are conformed separately by Audio/MeridianMix.py.
Run with --edge-sheet first to compare both photographed sides of each splice.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import argparse,hashlib,json,subprocess,sys,math
import numpy as np
import av,cv2
sys.dont_write_bytecode=True
from Splice import REELS,NEW,NATIVE,segments

W,H,RATE=1920,804,60
def parse():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('negative',type=Path,help='Prism study containing Frames/1920_60 and Work/Picture')
    p.add_argument('masters',type=Path,help='Root containing IrisC, Departure and Holdover')
    p.add_argument('out',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--reels',choices=REELS,nargs='+',default=list(REELS))
    p.add_argument('--edge-sheet',action='store_true')
    p.add_argument('--threads',default=5,type=int)
    return p.parse_args()
def check(ok,where):
    if not ok:raise ValueError(str(where))
def inputs(a,take,start,count):
    name=take.roll
    if name in NEW:
        root=a.masters/name
        log=json.loads((root/'exposure.json').read_text('utf-8'))
        check(log['scale']==100 and log['fps']==60 and log['frames']==NEW[name],root)
    else:
        root=a.negative/'Frames'/'1920_60'/('interrupt' if name=='answer' else name)
        if name=='answer':start+=480
    native=name in NEW or (root.is_dir() and name in NATIVE)
    if native:
        for k in range(start,start+count):
            path=root/f'{k:04}.jpg'
            raw=path.read_bytes()
            check(raw[:2]==b'\xff\xd8' and raw[-2:]==b'\xff\xd9',path)
            pix=cv2.imdecode(np.frombuffer(raw,np.uint8),cv2.IMREAD_COLOR)
            check(pix is not None and pix.shape==(H,W,3),path)
            yield pix
        return
    intermediate=a.negative/'Work/Picture'/(name+'-HD.mp4')
    if name=='answer':start-=480
    with av.open(str(intermediate)) as g:
        v=g.streams.video[0]
        check(v.average_rate==RATE and (v.width,v.height)==(W,H),intermediate)
        v.thread_count=3
        reformatter=av.video.reformatter.VideoReformatter()
        left=count
        for number,frame in enumerate(g.decode(v),1):
            if number<start:continue
            image=reformatter.reformat(frame,format='bgr24',src_colorspace=1)
            yield image.to_ndarray()
            left-=1
            if not left:break
        check(not left,intermediate)
def sample(developed,frame):
    # Finite shutter interpolation between two adjacent real exposures.
    # Confined to the two overlapping handles. No held frames, synthetic
    # travel, or rate changes in a running shot or a synced impact.
    j=int(frame)
    w=frame-j
    return developed[j] if w<1.e-5 else cv2.addWeighted(developed[j],1.-w,developed[j+1],w,0.)
def smooth(v):return np.clip(v,0.,1.)**2*(3.-2.*np.clip(v,0.,1.))
gY,gX=np.mgrid[:201,:480].astype('f')
gY=(gY+.5)/201.;gX=(gX+.5)/480.
r=np.sqrt(((gX-.5)*1.73)**2+(gY-.5)**2)
def point(x,y):
    return ((gX-x)*1.91)**2+(gY-y)**2
def blurred(pic,sigma):
    if sigma<.45:return pic
    low=cv2.resize(pic,(W//3,H//3),interpolation=cv2.INTER_AREA)
    g=cv2.GaussianBlur(low,(0,0),max(.51,.47*sigma),sigmaY=max(.51,.263*sigma))
    return cv2.addWeighted(pic,max(0.,1.-sigma*.37),cv2.resize(g,(W,H)),min(1.,sigma*.37),0.)
def optical(left,right,key):
    n=len(left);check(n==len(right)>0,key)
    head=point(.395,.596)
    lampBlue=np.array((1.,.839,.659),np.float32)
    lampGold=np.array((.503,.769,1.),np.float32)
    for i in range(2*n):
        t=i/(2*n-1);env=math.sin(math.pi*t)**2
        # At either boundary the corresponding projector is at 1x, so
        # motion is continuous even on the long changeovers.
        a=sample(left,(n-1)*(2.-t)*t)
        b=sample(right,(n-1)*t*t)
        coverage=t;gain=1.;add=0.;pull=0.
        linear=lambda p:cv2.resize(cv2.cvtColor(p,cv2.COLOR_BGR2GRAY),(480,201),interpolation=cv2.INTER_AREA).astype('f')*(1/255.)
        pivot=linear(b)-linear(a)
        if key in ('pupil','hours','echo','tunnel','beam'):
            d=r if key!='echo' else np.sqrt(point(.503,.478))
            amt={'pupil':.477,'hours':.238,'tunnel':.344,'echo':.241,'beam':.363}[key]
            coverage=t+env*(amt*(.486-d)+pivot*.183)
            if key in ('pupil','beam'):
                gain=1.-env*.192
                add=lampBlue*np.expand_dims(env*(.107*np.exp(-d*d*32.)+.071*np.exp(-64.*(d-.69*t)**2)),2)
            elif key=='tunnel':gain=1.-env*(.513+.381*smooth((d-.22)*2.66))
            else:
                gain=1.-.141*env
                pull=1.8
        elif key in ('spark','nova','glare','trail','bloom'):
            if key=='spark':
                work=head;x=.395;y=.596;k=.434
            elif key=='nova':
                work=point(.394,.307);x=.394;y=.307;k=.694
            elif key=='trail':
                work=point(.788,.517);x=.788;y=.517;k=.203
            elif key=='glare':
                work=point(.573,.323);x=.573;y=.323;k=.247
            else:work=point(.521,.516);x=.521;y=.516;k=.177
            lobe=np.exp(-work*(2.3 if key=='nova' else 4.8)/(.19+.67*env))
            streak=np.exp(-((gY-y)*26.)**2-((gX-x)*1.94)**2)
            coverage=t+env*((lobe-.14)*.183+pivot*.281)
            gain=1.+.047*env
            add=(lampGold if key in ('spark','glare') else lampBlue)*(
                k*env**1.63*(.64*lobe+.199*streak+.661*np.exp(-work*38.)))[...,None]
            pull=1.33
        elif key in ('crane','shade','bus','seam'):
            # Dark foreground passing close to the gate. A moving black
            # shoulder carries two differently lit camera rolls across.
            u=gX if key=='crane' else gY+.32*gX-.16 if key=='shade' else gX-.118*gY+.06
            if key=='seam':u=np.abs(gX-.51)*2.02
            h=u-(t*1.43-.215)
            coverage=t+env*(.691*(.5-u)+.147*pivot)
            gain=1.-env*(.785 if key in ('crane','shade') else .462)*(.27+.73*np.exp(-h*h*11.))
            pull=3.14 if key!='seam' else 1.1
        elif key in ('burnout','night','fade'):
            gain=1.-env*(.881 if key=='night' else .694 if key=='fade' else .557)
            coverage=t+env*(.273*pivot+.174*(gY-.5))
            pull=2.38 if key!='burnout' else .071
        elif key in ('focus','copper','rack'):
            pull={'focus':4.6,'rack':8.53,'copper':1.92}[key]
            coverage=t+env*(.132*pivot+.217*(gX-.5))
            gain=1.-.128*env
            if key=='copper':add=(lampGold*.078*env)*np.exp(-point(.372,.291)*7.)[...,None]
        elif key in ('impact','powder'):
            # Back-scattered ice light, never a cut to a white frame.
            coverage=t+env*(.173*pivot+.31*(gY-.5))
            pull=3.37 if key=='powder' else .817
            add=lampBlue*env*(.07 if key=='impact' else .138)
        else:raise ValueError(key)
        a=blurred(a,pull*(env**.5)*float(smooth(t*2.)))
        b=blurred(b,pull*(env**.5)*float(smooth((1.-t)*2.)))
        weight=smooth(np.asarray(coverage,dtype='f')+gX*0.)
        full=cv2.resize(weight,(W,H))
        if np.ndim(gain)==0:
            if abs(gain-1.)<1e-6:mixed=cv2.blendLinear(a,b,1.-full,full)
            else:mixed=cv2.convertScaleAbs(cv2.blendLinear(a,b,1.-full,full),alpha=gain)
        else:
            mixed=cv2.multiply(cv2.blendLinear(a,b,1.-full,full),
                   cv2.cvtColor(cv2.resize(gain.astype('f'),(W,H)),cv2.COLOR_GRAY2BGR),dtype=cv2.CV_8U)
        if np.ndim(add):
            # Screen in the lens contribution, preserving the brightest lamps.
            veil=np.broadcast_to(add,(201,480,3))
            veil=cv2.resize(np.clip(veil*255.,0,255).astype('uint8'),(W,H))
            mixed=cv2.add(mixed,cv2.multiply(cv2.bitwise_not(mixed),veil,scale=1./255.))
        yield mixed

def video(a,name):
    queue=[]
    group=REELS[name]
    for j,(index,count,shot) in enumerate(segments(name)):
        before=shot.handle
        after=0 if j+1==len(group) else group[j+1].handle
        print('ROLL',name,index,shot.roll,shot.src,count,shot.method,flush=True)
        frames=inputs(a,shot,shot.src,count)
        if before:
            first=[next(frames) for _ in range(before)]
            yield from optical(queue,first,shot.method)
            del first
        queue=[]
        for k in range(count-before-after):yield next(frames)
        if after:queue=[next(frames) for _ in range(after)]
        check(next(frames,None) is None,shot)
    check(not queue,name)

def inspect(a,name):
    # Includes motivated straight cuts and matched axes. The photographs
    # surrounding each blend are supplied for editorial review at a glance.
    rows=[]
    def small(v):return cv2.resize(v,(304,127),interpolation=cv2.INTER_AREA)
    for j,(index,count,shot) in enumerate(segments(name)):
        if not j:continue
        last=REELS[name][j-1]
        n=max(1,shot.handle)
        start=0 if j==1 else REELS[name][j-2].out
        a1=last.src+index-start-n
        if shot.handle:
            left=list(inputs(a,last,a1,n))
            right=list(inputs(a,shot,shot.src,n))
            roll=list(map(small,optical(left,right,shot.method)))
            parts=[roll[round(i*(len(roll)-1)/4)] for i in range(5)]
        else:
            parts=list(map(small,inputs(a,last,a1-4,5)))[::4]+list(map(small,inputs(a,shot,shot.src,9)))[::4]
        row=np.zeros((149,1520,3),np.uint8)
        row[:127]=np.concatenate(parts,axis=1)
        cv2.putText(row,'%s   %04d    %s    %s'%(name,index,shot.method,shot.en),(9,144),cv2.FONT_HERSHEY_DUPLEX,.48,(182,196,205),1,cv2.LINE_AA)
        rows.append(row)
        print('DISSOLVE_OK',name,index,shot.method,flush=True)
    cv2.imwrite(str(a.out/(name+'_edits.jpg')),np.vstack(rows),[cv2.IMWRITE_JPEG_QUALITY,95])
def encode(a,name):
    target=a.out/(name+'_HD.mp4')
    temp=target.with_suffix('.part.mp4')
    count=REELS[name][-1].out
    cmd=[a.ffmpeg,'-nostdin','-loglevel','error','-xerror','-hide_banner','-y',
         '-f','rawvideo','-pixel_format','bgr24','-video_size','1920x804','-framerate','60','-i','pipe:0',
         '-filter_threads','2','-vf','scale=in_range=pc:out_range=tv:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p,setsar=1',
         '-an','-c:v','libx264','-threads',str(a.threads),'-preset','fast','-crf','15.6','-profile:v','high','-level:v','4.2',
         '-g','120','-maxrate','11400k','-bufsize','12700k','-pix_fmt','yuv420p',
         '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',
         '-fps_mode','passthrough','-video_track_timescale','60000','-movie_timescale','60000','-movflags','+faststart',str(temp)]
    pipe=subprocess.Popen(cmd,stdin=subprocess.PIPE)
    written=0
    try:
        for k,px in enumerate(video(a,name)):
            if k<25 or k>=count-28:
                tail=1.-float(smooth(min(k/24.,(count-1-k)/27.)))
                retreat=.963 if (name=='Land' and k>=count-28) else .47
                px=cv2.convertScaleAbs(px,alpha=1.-tail*retreat)
            pipe.stdin.write(memoryview(px))
            written+=1
    finally:
        pipe.stdin.close();rc=pipe.wait()
    check(rc==0 and written==count,(rc,written,count))
    with av.open(str(temp)) as clip:
        v=clip.streams.video[0]
        check(v.frames==count and v.average_rate==60 and v.duration*v.time_base==count//60,temp)
        check(v.codec_context.colorspace==1 and not clip.streams.audio and temp.stat().st_size<97_000_000,temp)
    temp.replace(target)
    with target.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
    info=dict(name=name,sha256=digest,frames=count,fps=RATE,cuts=[dict(start=idx,**take._asdict()) for idx,size,take in segments(name)])
    target.with_suffix('.json').write_text(json.dumps(info,indent=2,ensure_ascii=False)+'\n','utf8')
    print('PRINT_READY',name,written,target.stat().st_size,digest[:12],flush=True)
if __name__=='__main__':
    options=parse()
    options.out.mkdir(parents=True,exist_ok=True)
    cv2.setNumThreads(2)
    for reel in options.reels:(inspect if options.edge_sheet else encode)(options,reel)
