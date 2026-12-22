"""Non-destructive 60 Hz story screening. Use actual high-rate footage where already complete.
Short frame gaps in the low-sample review print are estimated with two-way motion fields.
Never cross a cut or re-time the score. Keep this output separate from the native master."""
import subprocess as sp, sys,os,time,json,threading,collections,argparse,uuid
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import cv2 as c
import av, numpy as np
c.setNumThreads(1)
arts=Path(__file__).resolve().parent
os.chdir(arts.parents[1])
from Edit import cuts
steps=dict(wake=6,keel=6,helm=6,crossing=6,vault=8,glass=8,nova=4,flash=6,failure=6,
           stream=5,puncture=5,orbit=6,fall=6,plough=6,hush=8,pulse=8,limb=6)
parser=argparse.ArgumentParser(description="Render a fast story preview with per-shot revisions. Requires NVENC.")
parser.add_argument('--cache',type=Path,default=Path('Saved/Review'))
parser.add_argument('--native',type=Path,help='Optional matching 3840_60 directory. Never use with old scenes.')
parser.add_argument('--redo',nargs='+',choices=list(steps),default=[],help='Only render these shots again')
parser.add_argument('--blender',default='blender')
parser.add_argument('--ffmpeg',default='ffmpeg')
parser.add_argument('--check-only',action='store_true',help='Evaluate the cut list without rendering or encoding')
parser.add_argument('--assemble-only',action='store_true',help='Fail instead of rendering missing shots')
args=parser.parse_args()
base=args.cache.resolve()
fast=base/'1280_60'
source=args.native.resolve() if args.native else None
ff=args.ffmpeg
revision=uuid.uuid4().hex[:12]
index=base/'selection.json'
saved=json.loads(index.read_text('utf8')) if index.exists() else {}
screen=Path('Saved/Cinema')/('Review-'+revision+'-1920x1080-60p.mp4')
ue=Path('Saved/Cinema')/('Review-'+revision+'-1920x804-60p.mp4')
fns=[ue,screen]
temps=[p.with_suffix('.part.mp4') for p in fns]
h,w=536,1280
grid=np.empty((h,w,2),np.float32)
grid[:,:,0]=np.arange(w,dtype=np.float32)
grid[:,:,1]=np.arange(h,dtype=np.float32)[:,None]
tls=threading.local()
def still(p):
    pic=c.imread(str(p),c.IMREAD_COLOR)
    if pic is None:raise ValueError('Missing or incomplete picture '+str(p))
    return pic if pic.shape[:2]==(h,w) else c.resize(pic,(w,h),interpolation=c.INTER_AREA)
def flow(a,b):
    def gray(img):
        return c.resize(c.cvtColor(img,c.COLOR_BGR2GRAY),(640,268),interpolation=c.INTER_AREA)
    if not hasattr(tls,'dis'):
        tls.dis=c.DISOpticalFlow_create(c.DISOPTICAL_FLOW_PRESET_MEDIUM)
        tls.dis.setPatchSize(8);tls.dis.setPatchStride(3);tls.dis.setVariationalRefinementIterations(2);tls.dis.setGradientDescentIterations(14)
    l,r=gray(a),gray(b)
    def field(x,y):
        m=tls.dis.calc(x,y,None)
        # Use both directions to support objects that move against the camera.
        m=c.GaussianBlur(m,(5,5),1.15)
        return c.resize(m,(w,h),interpolation=c.INTER_LINEAR)*2.
    return field(l,r),field(r,l)
def interval(a,b,gap):
    i=still(a);batch=[i]
    if gap==1:return batch
    j=still(b)
    forwards,backwards=flow(i,j)
    for k in range(1,gap):
        t=k/gap;other=1.-t
        d=c.addWeighted(forwards,other,backwards,-t,0.)
        start=c.remap(i,c.scaleAdd(d,-t,grid),None,c.INTER_LINEAR,borderMode=c.BORDER_REFLECT_101)
        end=c.remap(j,c.scaleAdd(d,other,grid),None,c.INTER_LINEAR,borderMode=c.BORDER_REFLECT_101)
        wt=t*t/(t*t+other*other)
        batch.append(c.addWeighted(start,1.-wt,end,wt,0.))
    return batch
fx=('[0:v]scale=1920:804:in_range=full:out_range=tv:out_color_matrix=bt709:flags=lanczos,format=yuv420p,setsar=1,'
    'ass=Saved/Reel/flight-review.ass,fade=t=in:st=0:d=2.6,fade=t=out:st=178.5:d=1.5,split=2[cinema][matte];'
    '[matte]pad=1920:1080:0:138:black[wide]')
cmd=[ff,'-y','-nostdin','-hide_banner','-loglevel','error','-xerror','-f','rawvideo','-pix_fmt','bgr24','-video_size','1280x536','-framerate','60','-i','pipe:0','-i','Audio/Vigil-HFR.wav','-filter_complex_threads','3','-filter_complex',fx]
for label,out in zip(('cinema','wide'),temps):
    cmd+=['-map','['+label+']','-map','1:a:0','-c:v','h264_nvenc','-preset','p4','-tune','hq','-profile:v','high','-level:v','4.2','-rc','vbr','-cq','16','-b:v','13M','-maxrate','26M','-bufsize','42M','-bf','3','-g','120','-fps_mode','passthrough','-pix_fmt','yuv420p','-video_track_timescale','60000','-movie_timescale','60000','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:a','aac','-b:a','256k','-ar','48000','-t','180','-metadata','title=近日点之后 · 冷启动 - 片头审看版','-movflags','+faststart',str(out)]
def say(*args):print(time.strftime('%H:%M:%S'),*args,flush=True)
def files(label):
    # Re-rendering a shot must invalidate old samples, including any early native frames.
    sub=base/'revisions'/saved[label]/'1280_60'/label if label in saved else fast/label
    res={int(p.stem):p for p in sub.glob('????.jpg') if p.stem.isdigit() and p.stat().st_size}
    if source and label not in saved:
        for p in (source/label).glob('????.jpg'):
            if p.stem.isdigit() and p.stat().st_size:res[int(p.stem)]=p
    return res

def valid(label,take,n):
    order=sorted(take)
    return (len(order)>1 and order[0]==1 and order[-1]==n and
            max(b-a for a,b in zip(order,order[1:]))<=steps[label])

def present(label,n):
    take=files(label)
    if label not in args.redo and valid(label,take,n):return take
    if args.check_only or args.assemble_only:raise SystemExit('Missing shot: '+label)
    directory=base/'revisions'/revision
    env=dict(os.environ,PP_FRAME_ROOT=str(directory),PP_RATE='60',VIGIL_SAVE='0')
    sp.run([args.blender,'-b','--factory-startup','-t','6','--python-exit-code','1',
            '-P',str(arts/'Camera.py'),'--',label,'1280','2','draft='+str(steps[label])],check=True,env=env)
    saved[label]=revision
    take=files(label)
    if not valid(label,take,n):raise RuntimeError('Incomplete revision '+label)
    # Point to the new shot only when its frame range is complete.
    part=index.with_suffix('.'+revision+'.part')
    part.write_text(json.dumps(saved,sort_keys=True,indent=2)+'\n',encoding='utf8')
    part.replace(index)
    return take

if args.check_only:
    total=sum(len(present(k,n*60)) for k,n,_ in cuts)
    print('PROOF_CACHE_OK',len(cuts),total,'source frames')
    sys.exit(0)
if not Path('Audio/Vigil-HFR.wav').is_file():raise SystemExit('Prepare the instrument mix with Photograph.ps1 -PrepareOnly')
sp.run([sys.executable,str(arts/'Finish.py'),'--captions-only','--interpolated'],check=True)
p=sp.Popen(cmd,stdin=sp.PIPE)
count=0; originals=0; realhi=0
try:
  with ThreadPoolExecutor(max_workers=4) as ex:
    for label,length,_ in cuts:
        n=length*60
        say('REEL_WAIT',label)
        res=present(label,n)
        seq=sorted(res);assert seq[0]==1 and seq[-1]==n
        originals+=len(seq);realhi+=sum(source is not None and source in path.parents for path in res.values())
        jobs=collections.deque()
        def send(job):
            global count
            for pic in job.result():
                p.stdin.write(memoryview(pic));count+=1
        for a,b in zip(seq,seq[1:]):
            jobs.append(ex.submit(interval,res[a],res[b],b-a))
            if len(jobs)>=9:send(jobs.popleft())
        while jobs:send(jobs.popleft())
        p.stdin.write(memoryview(still(res[n])));count+=1
        say('PRINT',label,'sources',len(seq),'frames',count)
  assert count==10800
  p.stdin.close()
  if p.wait()!=0:raise ValueError('Encoding')
except BaseException:
  p.terminate();p.wait()
  raise
for target,tmp,dims in zip(fns,temps,[(1920,804),(1920,1080)]):
    with av.open(str(tmp)) as z:
        v=z.streams.video[0];a=z.streams.audio[0]
        say('STREAM',v.width,v.height,v.average_rate,v.frames,v.duration*v.time_base,a.rate,a.channels,round(float(a.duration*a.time_base),3))
        assert (v.width,v.height)==dims and v.frames==10800 and v.average_rate==60 and v.duration*v.time_base==180
        assert a.channels==2 and a.rate==48000 and abs(float(a.duration*a.time_base)-180)<.025
    os.replace(tmp,target)
    say('READY',target.name,target.stat().st_size)
from Chapters import chapterize
chapterize(screen,ff)
say('REVIEW_OK',len(cuts),count,originals,realhi)
