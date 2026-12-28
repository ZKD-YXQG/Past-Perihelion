"""Procedural avionics for the forward console. RGB light, no captured screen art.
Generate the flight and emergency reels once before launching Cycles."""
from pathlib import Path
from functools import lru_cache
from math import sin,cos,pi,tau,atan2,hypot,exp
import os, argparse
import cv2 as cv
import numpy as np
from PIL import Image,ImageFont,ImageDraw
cache=Path(__file__).resolve().parents[2]/'Saved/Reel'
W,H=2400,960
AA=cv.LINE_AA
C=(135,231,247);B=(48,132,163);D=(22,61,81);WHT=(211,240,248)
ICE=(92,245,196);HOT=(255,161,63);OFF=(245,79,45);FG=(121,164,190)
face=os.getenv('PP_TYPEFACE','C:/Windows/Fonts/bahnschrift.ttf')
if not Path(face).exists():face='DejaVuSans.ttf'
def step(t,a,b):
    v=min(1,max(0,(t-a)/(b-a)))
    return v*v*(3-2*v)
def dim(c,t):return tuple(int(min(255,max(0,v*t))) for v in c)
def point(p):return (round(p[0]),round(p[1]))
def line(p,q,c,w=2):cv.line(frame,point(p),point(q),c,w,AA)
def arc(o,r,a,b,c,w=2):cv.ellipse(frame,point(o),(round(r),round(r)),0,a,b,c,w,AA)
def ring(o,r,c,w=2):cv.circle(frame,point(o),round(r),c,w,AA)
def plot(points,c,w=2,fill=False):
    data=[np.rint(points).astype('i')]
    if fill:cv.fillPoly(frame,data,c,AA)
    else:cv.polylines(frame,data,False,c,w,AA)
@lru_cache(40)
def font(sz):return ImageFont.truetype(face,sz)
@lru_cache(400)
def bitmap(text,sz):
    f=font(sz); b=f.getbbox(text)
    im=Image.new('L',(b[2]+4,round(sz*1.31)))
    ImageDraw.Draw(im).text((1,0),text,font=f,fill=255)
    return np.asarray(im,np.float32)[:,:,None]/255
def text(x,y,txt,sz=25,c=FG,anchor=0):
    alpha=bitmap(str(txt),sz)
    h,w=alpha.shape[:2];x=round(x-anchor*w);y=round(y)
    if x<0 or x+w>W or y<0 or y+h>H:return
    dst=frame[y:y+h,x:x+w]
    dst[:]=dst*(1-alpha)+np.asarray(c,np.float32)*alpha
def polar(o,r,d):
    a=d*pi/180
    return (o[0]+r*cos(a),o[1]+r*sin(a))
def cross(o,r,c,w=2):
    x,y=o
    for dx,dy in [(1,0),(0,1)]:line((x-r*dx,y-r*dy),(x+r*dx,y+r*dy),c,w)
def focus(o,r,c,w=3):
    x,y=o
    for i in [-1,1]:
        for j in [-1,1]:
            plot([(x+i*r,y+j*r*.39),(x+i*r,y+j*r),(x+i*r*.46,y+j*r)],c,w)
def label(x,title,sub,c):
    line((x,114),(x,140),c,7)
    text(x+24,106,title,34,WHT)
    text(x+22,151,sub,21,c)
def gauge(x,y,w,v,c):
    for i in range(31):
        left=x+i*w/31
        line((left,y),(left+w/31-5,y),c if i<round(v*31) else D,12)
def scene(t,emergency=True):
    global frame
    f=t if emergency else -55+t
    frame=np.zeros((H,W,3),np.uint8);frame[:]=(4,12,19)
    rng=np.random.default_rng(1121+int(round(t*60)))
    jam=step(f,.78,2.64); lost=step(f,2.39,3.93); drift=step(f,3.38,6.76)
    loss=step(f,5.42,8.77); strike=step(f,7.28,9.97)
    for x in (24,1004,1770,2375):line((x,85),(x,875),D,2)
    for y in (84,876):line((24,y),(2375,y),B)
    for j in range(12):
        x=39+14*j;line((x,51),(x+11,28),C if j<8 else B,7)
    text(242,24,'ASTERIA    /    07',32,WHT)
    text(641,25,'EOS     /     EQUATOR     +     INSERTION',28,FG)
    text(1824,28,'BUS  A' if f<5.46 else 'RESERVE',24,ICE if f<5.46 else HOT)
    text(2356,22,'MET    128 : %02d : %05.2f'%(42+int((25+f)//60),(25+f)%60),32,C,1)
    label(53,'VOLUMETRIC RADAR  /  3D','A E G I R     •     RING PLANE      /      40 KM',ICE if jam<.39 else HOT)
    # Relative-motion plot, rotating azimuth and elevation.
    o=(422,516)
    view=t*.118+(.11 if not emergency else 1.263)
    if lost:view-=max(0,f-2.18)*.118
    def scope(x,y,z):
        u=x*cos(view)-y*sin(view);v=y*cos(view)+x*sin(view)
        return (o[0]+u*306,o[1]+v*123-245*z)
    def latitude(r,z,alpha,c):
        pp=[scope(r*cos(h),r*sin(h),z) for h in np.linspace(0,tau,122)]
        plot(pp[:62],dim(c,alpha),2);plot(pp[61:],dim(c,alpha*.62),1)
    for layer in (-.69,-.40,.0,.4,.69):latitude((1-layer**2)**.5,layer,1. if not layer else .53,B)
    for rad in [.21,.47,.75]:latitude(rad,0,.72,B)
    for a in np.linspace(0,pi,7)[:-1]:
        plot([scope(cos(q)*cos(a),cos(q)*sin(a),sin(q)) for q in np.linspace(0,tau,91)],dim(B,.45),1)
    for i in range(120):
        x=cos(i*tau/120);y=sin(i*tau/120)
        ext=1.07 if i%10==0 else 1.033
        line(scope(x,y,0),scope(x*ext,y*ext,0),FG if i%10==0 else B,2)
    for j,txt in enumerate(('000','090','180','270')):
        x,y=scope(1.14*cos(j*pi/2),1.14*sin(j*pi/2),0);text(x,y-11,txt,18,FG,.5)
    rotor=min(f,2.39)+.46*(1-exp(-max(0,f-2.39)/.46))
    theta=2.07*rotor-.6
    for i in range(32):
        ray=theta-i*.017
        line(o,scope(cos(ray),sin(ray),0),dim((19,94,93),(.05+.47*(1-i/32))*(1-lost)),5)
    line(o,scope(cos(theta),sin(theta),0),dim(ICE,1-lost),3)
    contacts=[(.11,.68,.4),(-.44,.57,-.34),(.69,.13,.29),(-.48,-.13,.24),(.16,-.67,.38),
              (.41,-.38,-.29),(.66,-.32,.24),(-.62,.26,-.19),(.22,.14,.52)]
    for k,(x,y,z) in enumerate(contacts):
        move=step(t,.27,9.6) if not emergency else 1+step(f,0,2.43)*.32
        x+=.19*(1-move);y-=.24*(1-move)
        col=ICE if k!=5 else (250,171,82)
        q=scope(x,y,z)
        flick=(1.-lost)*(.93 if jam<.02 else (.54+.35*sin(33*t+k)))
        line(scope(x,y,0),q,dim(col,.47*flick),2)
        ring(scope(x,y,0),4,dim(C,.55*flick),1)
        ring(q,6,dim(col,flick),-1); ring(q,11,dim(col,.48*flick),2)
        line(q,scope(x+.075,y-.094,z),dim(col,.78*flick),2)
        if k==5 and lost<.48:
            focus(q,21,dim(col,flick),3)
            text(q[0]+27,q[1]-17,'K-12',23,col)
            for i in range(1,19,2):
                line(scope(x*i/18,y*i/18,z*i/18),scope(x*(i+1)/18,y*(i+1)/18,z*(i+1)/18),dim(col,.62*flick),2)
    for i in range(6):
        v=step(t,.07+i*.29,1.1+i*.29) if not emergency else 1-lost
        a=i*tau/6
        plot([scope(.18*cos(x),.23*sin(x),0.) for x in np.linspace(a+.064,a+.94,18)],dim(ICE,.99*v),4)
    plot([(422,501),(435,526),(422,521),(410,526)],WHT,1,True)
    if jam:
        for i in range(round((jam-.94*lost)*167)):
            a,d=rng.uniform(0,tau),rng.uniform(.06,.96)
            q=scope(d*cos(a),d*sin(a),rng.normal(0,.24))
            line(q,(q[0]+rng.uniform(3,36),q[1]),dim(ICE,rng.random()*.77),2)
        for j in range(int(31*jam)):
            y=int(rng.integers(196,830));ht=int(rng.integers(1,14))
            stripe=frame[y:y+ht,75:783]
            stripe[:]=np.roll(stripe,round(rng.normal()*54*jam),axis=1)
            if j%3==1:stripe[:]=np.maximum(stripe,rng.integers(4,101,(ht,708,1),dtype='B'))
        if lost>.35:
            frame[463:567,203:655]=(8,14,20)
            line((203,463),(654,463),HOT,3);line((203,566),(654,566),HOT,3)
            text(425,478,'TRACK  /  LOST',49,HOT,.5)
    else:
        text(48,840,'ECHO CLUSTER      /      K - 12     •     RELATIVE VELOCITY',21,FG)

    text(814,248,'CONTACTS',20)
    text(814,279,'09' if jam<.3 else '%02d'%rng.integers(12,99) if lost<.4 else '--',62,HOT if jam>.3 else WHT)
    text(814,394,'S / N     dB',20)
    text(814,426,'%04.1f'%max(0,46.2-jam*46.1),43,ICE if jam<.41 else HOT)
    for j in range(9):
        h=(.28+.72*abs(cos(j*.55+t*.41)))*(1.-jam)*110.
        line((823+14*j,624),(823+14*j,510),D,6);line((823+14*j,624),(823+14*j,624-h),HOT if jam>.45 else C,6)
    text(814,687,'RANGE RATE',19);text(814,719,'- 1.02' if lost<.4 else '---',31,WHT);text(814,761,'KM / SEC',19)
    label(1038,'INERTIAL SOLUTION','STELLAR FIX     /     PITCH   +   ROLL',ICE if drift<.14 else HOT)
    centre=(1385,481)
    # Star-tracker fiducials remain fixed as the measured attitude slips.
    for y in range(240,739,50):line((1071,y),(1698,y),D,1)
    for x in range(1085,1701,50):line((x,219),(x,756),D,1)
    for r in (86,157,242):ring(centre,r,D)
    for j in range(61):
        a=210+2*j;line(polar(centre,252,a),polar(centre,269 if j%5==0 else 259,a),B,2)
    for i,(x,y) in enumerate([(-161,-74),(67,-142),(-87,186),(129,93),(-211,45),(196,-52)]):
        p=(1385+x,481+y);focus(p,15,dim(B,1-drift*.78),2)
        cross((p[0]+drift*(37-i*4)+sin(t)*3,p[1]-drift*(27+i*2)+cos(t)*3),7,dim(WHT,1-.45*drift))
    # Frozen command solution, independent inertial drift and a growing error vector.
    center=(1385+drift*117,481+drift*85)
    rot=180-27*drift+.7*sin(t*1.31)
    for sign in (-1,1):
        a=0 if sign==1 else 180
        line(polar(centre,35,a),polar(centre,282,a),B,2)
        line(polar(center,46,a+rot),polar(center,192,a+rot),HOT if drift>.1 else ICE,4)
    for j in range(-3,4):
        if j==0:continue
        p=polar(center,45*j,rot+90)
        line(polar(p,38,rot),polar(p,-38,rot),C,2)
    focus(centre,33,C,3);cross(centre,10,WHT,4)
    if drift>.02:line(centre,center,OFF,3)
    ring(center,20,HOT if drift>.1 else ICE,4)
    text(1089,789,'ROLL   %+.2f'%(-27*drift+.7*sin(t*1.31)),28,HOT if drift>.1 else C)
    text(1688,789,'FIX    %d  /  6'%round(6*(1.-drift)),28,HOT if drift>.1 else C,1)
    label(1806,'DEFLECTOR','MAGNETIC ENVELOPE    /    06 COILS',ICE if loss<.08 else HOT)
    # Hull plan with six independent shield sectors failing from the port side.
    ox,oy=2074,468
    for r in [142,178,206]:ring((ox,oy),r,D)
    for i in range(6):
        level=(1-step(f,5.43+.44*i,6.64+.437*i)) if emergency else .25+.75*step(t,.14+i*.3,1.68+i*.3)
        a=154+60*i
        for j in range(6):arc((ox,oy),159+10*j,a+1,a+54,dim(ICE if level>.44 else HOT,.24+.76*level) if j<6*level else D,5)
        if emergency and level<.92:arc((ox,oy),211,a+1,a+54,OFF,3)
    trace=[(0,-118),(22,-76),(22,23),(59,64),(60,90),(17,66),(20,102),(0,99)]
    for side in (-1,1):
        plot([(ox+side*x,oy+y) for x,y in trace],WHT,3)
        for j in range(8):line((ox+side*4,oy-60+j*16),(ox+side*15,oy-60+j*16),B,2)
    loss=loss if emergency else .74*(1-step(t,.24,3.32))
    charge=(1-loss) if emergency else .25+.75*step(t,.21,3.18)
    text(1819,714,'CAPACITY',22);text(2321,695,'%03.0f %%'%(100*charge),56,ICE if loss<.12 else OFF,1)
    gauge(1822,806,495,charge,ICE if loss<.28 else HOT)
    # Acquisition history shows the noise floor rising through real signal peaks.
    hx=np.arange(0,732);q=f-(731-hx)*.003
    noise=np.clip((q-.63)/2.,0,1)*np.clip((4.7-q)*.72,.1,1)*rng.uniform(.2,1.,len(q))
    levels=(np.power(np.maximum(0,np.cos(q*13.)),28)*21+3)*np.clip((2.74-q)*.53,0,1)+noise*43
    plot(list(zip(47+hx,938-levels)),HOT if jam>.16 else C,2)
    text(854,900,'NAV  /  07',23,B)
    text(1042,898,'VECTOR LOCKED' if drift<.14 else 'DEAD RECKONING' if drift<.99 else 'ATTITUDE UNBOUND',26,HOT if drift>.14 else ICE)
    text(2356,895,('FIELD ONLINE' if t>3.3 else 'RECHARGING') if not emergency else ('PROXIMITY WATCH' if not strike else 'PORT   /   IMPACT   T - %.1f'%(25.43-f)),30,OFF if strike else FG,1)
    return frame
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--refresh',action='store_true')
    ap.add_argument('--failure-only',action='store_true')
    ap.add_argument('--fps',type=int,default=60);ap.add_argument('--sample',action='store_true')
    a=ap.parse_args();cv.setNumThreads(1)
    for shot in (('failure',) if a.failure_only else ('failure','helm')):
        folder=cache/(('kepler%d' if shot=='failure' else 'altimeter%d')%a.fps)/shot;folder.mkdir(parents=True,exist_ok=True)
        for i in ([0,126,277,529] if a.sample else range(a.fps*10)):
            dest=folder/f'{i+1:04}.jpg'
            if dest.exists() and not (a.sample or a.refresh):continue
            arr=scene(i/a.fps,shot=='failure')
            tmp=dest.with_name('next_'+dest.name)
            assert cv.imwrite(str(tmp),arr[:,:,::-1],[cv.IMWRITE_JPEG_QUALITY,99])
            os.replace(tmp,dest)
            if i%120==0:print(shot,i+1,flush=True)
    print('CONSOLE_READY',flush=True)
