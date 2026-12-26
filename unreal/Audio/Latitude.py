"""Render the original score and hull sound design to time-aligned FL mixer tracks.
Usage: python Audio/Latitude.py SCORE_DIRECTORY. Supply VSCO-2-CE inside VSCO/.
Run Audio/Rift.py and Audio/impact.py first for the game's recorded design layers.
"""
import sys,re,math,warnings,json,hashlib
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, oaconvolve
from EquatorScore import sections,markers,arrange
warnings.filterwarnings('ignore',category=wavfile.WavFileWarning)
root=Path(sys.argv[1]);audio=Path(__file__).resolve().parent
bank=root/'VSCO';raw=root/'Pre';raw.mkdir(exist_ok=True)
sr=48000;n=180*sr;Tau=math.tau
pan=[.21,.34,-.16,-.41,.35,-.12,.29,-.42,-.27,.32,.17,.11,-.18,-.34,0,0,-.05,.29]+[0]*6
gain=[.7,1.,.94,.83,.78,.72,.9,.67,1.06,.95,.83,.88,.85,.66,.89,.83,1.95,1.12]+[1]*6
library=['Solo Contrabass/SusNV','Cello Section/susvib','Viola Section/susvib','Violin Section/susVib',
         'Violin Section/susVib','Violin Section/Trem','Cello Section/spic','Violin Section/Spic',
         'F Horn/sus','Tenor Trombone/sus','Tuba/sus','Bassoon/sus','Clarinet/susLong','Flute/susNV','Cello Section/trem']
manifest=json.loads((audio/'VSCO-manifest.json').read_text('utf8'))
files=[bank/name for name in manifest['sha256']]
if __name__=='__main__':
    for f in files:
        if not f.is_file() or hashlib.sha256(f.read_bytes()).hexdigest()!=manifest['sha256'][f.relative_to(bank).as_posix()]:
            raise ValueError(f'Install the pinned VSCO performance: {f.name}')
def key(name):
    p=re.search(r'_([A-G])(#?)(\d)_v(\d)',name)
    return 24+int(p[3])*12+'C D EF G A B'.index(p[1])+bool(p[2]),int(p[4])
tables=[[(f,*key(f.name)) for f in files if f.parent.as_posix().lower().endswith('/'+name.lower())] for name in library]
def at(d):return np.arange(round(d*sr))/sr
def filterband(x,low,high=0,order=2):
    if not high:kind='highpass';b=low
    elif not low:kind='lowpass';b=high
    else:kind='bandpass';b=[low,high]
    return sosfilt(butter(order,b,fs=sr,btype=kind,output='sos'),x,axis=0).astype('f')
def curve(t,x,y):return np.interp(t,x,y).astype('f')
def env(t,a=.06,b=.16):
    return np.sin(.5*np.pi*np.minimum(t/a,1))**2*np.sin(.5*np.pi*np.minimum((t[-1]-t)/b,1))**2
def freq(m):return 440.*2.**((m-69.)/12)
def unit(x,perc=False):
    rms=np.sqrt(np.mean(x*x))
    return (x/max(rms,np.max(abs(x))/(5.4 if perc else 7),1e-7)).astype('f')
def pcm(f,rate=1.,d=None):
    hz,x=wavfile.read(f)
    x=x.astype('f')
    if x.ndim>1:x=x.mean(1)
    step=rate*hz/sr
    dur=math.ceil(len(x)/step)
    if d and dur<round(sr*d):
        # Extend only the stable portion of the held bow with an equal-power overlap.
        fade=min(round(hz*.296),len(x)//9);ramp=np.linspace(0.,np.pi/2,fade)
        e=int(len(x)*.71);s=int(len(x)*.31)
        chunk=x[s+fade:e-fade]
        transition=x[e-fade:e]*np.cos(ramp)+x[s:s+fade]*np.sin(ramp)
        ext=np.tile(np.r_[transition,chunk],math.ceil((sr*d*step-e)/(e-s-fade))+1)
        x=np.r_[x[:e-fade],ext].astype('f')
    stop=min(len(x)-1,round(sr*d)*step if d else len(x))
    y=np.interp(np.arange(0,stop,step),np.arange(len(x)),x).astype('f')
    return y[:round(sr*d)] if d else y
def sample(j,m,v,d,art):
    if j==16:
        f=next(f for f in files if f.name=='bdrum_'+art+'_1.wav')
        return unit(pcm(f,rng.uniform(.84,1.00))[:round(sr*d)],True)
    if j==17:
        pat=('Timpani1_Roll_v3' if art=='roll' else 'Timpani2_Hit_v4')
        f=next(f for f in files if f.name.startswith(pat))
        return unit(pcm(f,2**((m-(42 if art=='roll' else 47))/12))[:round(d*sr)],True)
    k=14 if art=='low' else j
    layer=3 if v>.66 else 2 if v>.34 else 1
    f,m0,vel=min(tables[k],key=lambda q:abs(m-q[1])+.89*abs(q[2]-layer)+rng.uniform(0,.32))
    x=pcm(f,2.**((m-m0+rng.uniform(-.046,.046))/12),d if j not in (6,7) else None)[:round(d*sr)]
    x=filterband(x,max(22,min(195,freq(m)*.56)),min(15000,5700+v*7400))
    return unit(x)
def synth(j,m,d):
    t=at(d);f=freq(m)
    if j==14:
        return unit(sum(g*np.sin(Tau*f*i*t+rng.uniform(0,6.25)) for i,g in [(1,.77),(2,1),(3,.27),(4,.43),(6,.061),(8,.094)]))
    # Breath choir is a formant bed below the live winds; no intelligible voices.
    y=t*0
    for i in range(4):
        phase=Tau*f*rng.uniform(.991,1.009)*t+.23*np.sin(Tau*rng.uniform(4.4,5.1)*t+i*1.66)
        y+=sum(np.sin(phase*h)/h**1.44 for h in range(1,15))
    return unit(.17*y+filterband(y,454,747)+.44*filterband(y,980,1260)+.18*filterband(y,2290,2610))
def place(when,x,g,p=0):
    t0=round(when*sr);end=min(t0+len(x),n)
    if end<=t0:return
    for j,c in enumerate([-1,1]):
        delay=int(17*max(0,-c*p))
        if t0+delay>=n:continue
        L=min(end-t0,n-t0-delay)
        stem[t0+delay:t0+delay+L,j]+=x[:L]*(g*math.sqrt(1+c*p))
def concert(j):
    for w,d,m,g,art in score[j]:
        y=synth(j,m,d) if j in (14,15) else sample(j,m,g,d,art)
        t=np.arange(len(y))/sr
        use_bow=j not in (6,7,16,17)
        if use_bow:
            a=min(d*.35,rng.uniform(.26,.71) if art=='arc' or j in (14,15) else rng.uniform(.085,.266))
            y*=env(t,a,min(.49,d*.39))
            y*=curve(t/d,[0,.47,.83,1],[.65 if art=='arc' else .91,1.,rng.uniform(.69,1.05),.76])
        else:
            y*=env(t,.002,min(d*.29,.089 if j<10 else .58))
            if art=='roll':y*=curve(t/d,[0,.59,1],[.02,.44,1.12])
        place(w,y,g*gain[j],pan[j]+rng.uniform(-.084,.084))
def wind(w,d,g,low,hi,p0,p1,shape=None):
    t=at(d)
    for i in [-1,1]:
        x=unit(filterband(rng.standard_normal(len(t)),low,hi))
        amp=curve(t/d,*shape) if shape else env(t,d*.62,d*.38)
        amp*=1+.13*np.sin(t*Tau*.81+i)+.077*np.cos(13.8*t+i)
        p=np.clip(p0+(p1-p0)*t/d,-1,1)
        k=round(sr*w);L=min(n-k,len(t))
        stem[k:k+L,int(i>0)]+=(x*amp*np.sqrt(1+p*i)*g)[:L]
def throb(w,d,g,f0,f1,r=.35,p=0):
    t=at(d)
    phase=Tau*(t*f1+r*(f0-f1)*(1-np.exp(-t/r)))
    x=np.sin(phase)+.49*np.sin(2*phase+.18)+.16*np.sin(3*phase-.43)
    place(w,x*env(t,.023,d*.66)*np.exp(-1.69*t/d),g,p)
def take(w,label,g,p=0,speed=1.0):
    f=audio/'Rift'/(label+'.wav')
    if not f.is_file():f=audio/'Prints'/(label+'.wav')
    x=pcm(f,speed)
    x=unit(filterband(x,30,710 if label in ('Breach','Skid','Ground') else 5800),True)
    place(w,x*env(np.arange(len(x))/sr,.004,min(.22,len(x)/sr*.22)),g,p)
def splinters(t,d,count):
    # A collapsing sheet of ice: a short chalky attack over stress travelling in the plate.
    for i in range(count):
        when=t+d*rng.random()**1.43
        end=rng.uniform(.12,.48);u=at(end)
        hiss=filterband(rng.standard_normal(len(u)),rng.uniform(252,548),rng.uniform(882,3391))
        core=filterband(rng.standard_normal(len(u)),81,rng.uniform(145,319))
        body=.73*unit(core)+.34*unit(hiss)*np.exp(-u*19)
        place(when,body*env(u,.003,end*.74)*np.exp(-u*6),rng.uniform(.17,.61)*(1-.54*(when-t)/d),rng.uniform(-.93,.94))
def design(j):
    if j==18:
        # Thrust is coupled into the hull, then partly isolated by the window glass.
        for t in (0,16,31):
            wind(t,21,.197,27,141,-.4,.26)
            wind(t+.71,17.2,.066,157,734,.41,-.72)
        wind(30.17,6.16,.57,50,464,-.51,.87,([0,.52,.956,1],[0,.24,1.13,0]))
        throb(33.1,4.21,.75,39,111,2.9)
        throb(36.14,4.12,2.31,122,37,.16)
        take(36.19,'Strike',.54,.32,.63)
        wind(36.14,2.94,.55,121,3281,.8,-.74,([0,.024,.29,1],[0,1,.23,0]))
        wind(40.27,2.29,.24,41,850,-.3,.51)
        throb(42,1.67,.34,82,40,.24)
        for i,t in enumerate([108.37,111.43,115.73,119.63,121.43]):
            wind(t,1.11,.105+i*.05,47,227+i*94,(-1)**i,-(-1)**i)
    if j==19:
        wind(42,45,.103,67,348,-.11,.12,([0,.017,.41,.69,1],[0,1,.81,.52,0]))
        for i,t in enumerate([43.12,56.83,69.2,78.61]):
            take(t,'Fan',.079,.28*(-1)**i,.78)
        for t,p in [(52.36,-.6),(58.91,.69),(64.15,-.24),(72.41,.37),(82.2,-.46)]:
            take(t,'Leak',.065,p,.83)
        take(54.05,'KeelResonance',.112,.15,.68)
        wind(64,3.4,.136,83,1038,.65,-.27)
        take(75.35,'BeamCreak',.054,-.56,.56)
        for i,t in enumerate([80.02,83.44,86.31]):
            wind(t,1.67,.082,292,2912,.37,-.13)
            throb(t,.65,.106,93,59,.17)
    if j==20:
        wind(86.6,6.92,.41,31,406,-.22,.39,([0,.51,.94,1],[0,.28,1.44,0]))
        wind(89.5,4.11,.27,450,5920,-.63,.75,([0,.3,.96,1],[0,.14,1.2,0]))
        throb(94,4.2,2.74,93,29,.341)
        take(94.01,'BeamCreak',.59,.09,.72)
        wind(94,2.53,.56,109,2647,.85,-.76,([0,.04,.28,1],[0,.98,.31,0]))
        for i,t in enumerate([97.61,100.55,103.26,105.28]):
            wind(t,.47+i*.29,.36,46,1823,.51,-.54)
            throb(t+.11,2.21,.76,92-i*9,39-i*2,.43)
            for k in range(7):
                wind(t+rng.uniform(.02,.47),rng.uniform(.018,.078),rng.uniform(.083,.224),486,6673,-.66,.76)
        take(104.02,'Fan',.104,.22,.59)
    if j==21:
        throb(122.43,4.93,3.7,111,28,.133)
        take(122.43,'Breach',1.61,-.38,.96)
        take(122.46,'Strike',1.13,-.14,.71)
        take(123.26,'BeamCreak',.96,.13,.66)
        wind(122.52,8.15,.62,37,199,-.49,.43,([0,.014,.41,1],[0,1,.38,0]))
        splinters(122.49,6.93,38)
        wind(122.6,4.6,.32,107,947,.58,-.56)
        take(124.48,'BeamCreak',.27,.51,.48)
        for t in [124.83,127.36,131.65,135.72]:take(t,'VentBurst',.27,-.56,.74)
        wind(128.2,9.8,.19,106,737,.48,-.72)
    if j==22:
        wind(136.5,17.1,.53,31,223,-.41,.34,([0,.32,.91,1],[0,.37,.91,0]))
        wind(138.3,15.4,.32,177,1327,.33,-.43)
        wind(143.2,10.17,.179,357,2925,-.73,.58)
        take(139.1,'Plunge',.41,.23,.81)
        for i in range(11):
            wind(143.4+i*.77,1.21,.17,81,638,rng.uniform(-1,.87),rng.uniform(-.94,.98))
        throb(153.32,6.1,3.9,131,31,.106)
        take(153.32,'Skid',.57,.16,.78)
        take(153.36,'Ground',1.36,-.24,.61)
        wind(153.38,8.35,.88,54,452,.2,-.27,([0,.028,.31,.62,1],[0,.84,.83,.47,0]))
        splinters(153.37,7.14,136)
        wind(153.55,6.2,.47,123,1482,-.65,.24)
        wind(154.92,6.5,.34,49,179,.41,-.32)
        for t,g in [(154.23,1.6),(156.58,1.29),(158.04,1.04)]:throb(t,2.95,g,77,29,.26)
    if j==23:
        take(160.81,'Aeolian',.219,-.41,.79)
        take(163.94,'Aeolian',.136,.43,.99)
        take(166.42,'BeamCreak',.134,.27,.59)
        wind(161.,12.21,.112,85,1478,-.83,.61)
        wind(171.52,2.26,.144,73,836,.54,-.25)
        take(172.04,'KeelResonance',.121,-.17,.78)
        take(175.64,'Breath',.131,-.04,.89)
        throb(174.52,3.5,.18,41,64,.86)
def space(j):
    # Two different initial reflection patterns lead into a shared diffuse tail.
    # Applied before stem printing, so soloing a mixer insert in FL is honest.
    t=at(5.74 if j<18 else 2.44)
    mono=stem.mean(1)
    for ch in [0,1]:
        room=np.random.default_rng(291+ch+int(j>=18)*7)
        decay=np.exp(-6.91*t/(5.22 if j<18 else 1.76))
        air=(env(t,.132,.47)*decay*room.normal(size=len(t))).astype('f')
        ir=filterband(air,181,4821)
        ir*=.58/np.linalg.norm(ir)
        for ms,a in [(23,.156),(37,.124),(56,-.094),(67,.077),(89,.046)]:
            ir[round((ms+room.uniform(-2,3))*sr*.001)]+=a
        active=np.flatnonzero(abs(mono)>1.e-6)
        i=max(active[0]-7,0);end=active[-1]+1
        wet=oaconvolve(mono[i:end],ir)[:n-i]
        dry=stem[i:end,ch]
        scale=.66 if j in [0,10,14,16,17] else .39 if j>=18 else 1.
        stem[i:i+len(wet),ch]+=wet*scale
def bounce():
    for j,name in enumerate(sections):
        if len(sys.argv)>2 and str(j) not in sys.argv[2:]:continue
        global stem,rng
        rng=np.random.default_rng(14552+j)
        stem=np.zeros((n,2),'f')
        if j<18:concert(j)
        else:design(j)
        space(j)
        stem[-sr*2:]*=np.linspace(1.,0,sr*2)[:,None]
        stem[:sr]*=np.linspace(0.,1,sr)[:,None]
        assert np.isfinite(stem).all() and abs(stem).max()>.005
        np.save(raw/('%02d'%j),stem)
        print(j,name,len(score[j]),round(float(np.std(stem)),3),round(float(abs(stem).max()),3),flush=True)
score=arrange()
if __name__=='__main__':
    json.dump(score,open(root/'events.json','w'))
    bounce()
