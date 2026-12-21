"""Vigil, an original 180 s score for the 07 descent. Recreate with NumPy and
SciPy after running impact.py and Rift.py. All time codes are in seconds."""
import numpy as np, wave
from scipy.signal import butter,sosfilt,fftconvolve
from pathlib import Path
base=Path(__file__).resolve().parent
sr=44100;tau=np.pi*2;R=np.random.default_rng(231201)
N=sr*180;bus=np.zeros((2,N),np.float32)
def time(length):return np.arange(round(length*sr),dtype=float)/sr
def place(when,x,vol,pan=0):
    i=round(when*sr);n=min(N-i,len(x))
    if n<=0:return
    x=x[:n]
    for k,part in enumerate((1.-pan,1.+pan)):bus[k,i:i+n]+=x*(vol*np.sqrt(max(part,0.)))
def cloud(t,lo,hi):
    a=sosfilt(butter(2,[lo,hi],btype='bandpass',fs=sr,output='sos'),R.normal(size=len(t)))
    return a/(np.std(a)+1e-8)
def fade(t,a,b):
    return np.sin(np.minimum(1,t/a)*np.pi/2)**2*np.sin(np.minimum(1,(t[-1]-t)/b)*np.pi/2)**2
def tone(n):return 440.*2.**((n-69.)/12)
def bowed(when,n,span,v,pan,air=1.):
    t=time(span);freq=tone(n);vo=fade(t,span*.37,span*.51)
    for j in range(3):
        drift=R.random()*.016
        a=(freq*(t*(1.+R.normal()*.0038)+.000083*np.sin(31*t+6*R.random())+.000165*np.cos(2.64*t+drift*130))+R.random())*tau
        x=np.sin(a)+.281*np.sin(2.01*a+R.random())+.154*np.sin(3*a+1.4)+.086*np.sin(5*a+.05)+.033*np.cos(7.002*a)
        x+=cloud(t,258,1466)*.032*air
        place(when+.09*j,x*vo*(.84+.16*np.cos(t*(.6+j*.17)+j)),v*.434,pan+R.uniform(-.19,.19))
def struck(w,n,vol,dur=6.,pan=.1):
    t=time(dur);f=tone(n)
    signal=sum(np.exp(-t*(2+.261*j)/dur)*k*np.cos(tau*f*t*j+.086*np.cos(7*t)) for j,k in [(1,.681),(2.003,.3),(3.017,.15),(4.291,.071),(6.712,.024)])
    place(w,signal*fade(t,.018,dur*.55),vol,pan)
def foot(w,key,v,span=2.9):
    a=time(span);q=key*.026*(1-np.exp(-a/.021))
    low=np.sin(tau*(key*a+q+.858*(1-np.exp(-a/.118))))*.77
    x=(low+.31*cloud(a,24,104)+.19*cloud(a,203,416)*np.exp(-a*5.14))*fade(a,.011,span*.58)*np.exp(-a*2.99/span)
    place(w,x,v,.0)
def sweep(w,d,vol,rev=False,lo=66,hi=878):
    t=time(d);u=t/d
    x=(cloud(t,lo,hi)+.186*cloud(t,1030,4790))*fade(t,d*.86,d*.14)
    if rev:x=x[::-1]
    place(w,x*(1-u),vol,-.72);place(w,x*u,vol,.72)
def sound(w,name,vol,pan=0,rate=1.):
    path=base/'Rift'/(name+'.wav')
    if not path.is_file():path=base/'Prints'/(name+'.wav')
    with wave.open(str(path),'rb') as f:
        assert f.getnchannels()==1 and f.getframerate()==sr
        x=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype('f')/32768.
    if rate!=1.:x=np.interp(np.arange(0,len(x)-1,rate),np.arange(len(x)),x)
    place(w,x,vol,pan)
# Long, breathing string and glass harmonies. The same four notes survive the blackout.
chords=[(26,33,41,52,57),(22,29,38,48,57),(24,31,40,50,55),(21,28,36,43,55),
        (26,33,41,48,52),(29,36,45,52,55),(24,31,40,50,55),(22,29,38,45,53)]
for j in range(11):
    w=.06+j*7.83
    for i,n in enumerate(chords[j%8]):
        bowed(w+.32*i,n,12.31 if j<10 else 8.64,[.105,.064,.052,.041,.031][i]*(.39 if j in [0,6,7] else .67 if j>=8 else .81),[0,-.3,.45,-.46,.36][i])
    if j in (2,3,5,7,9):
        for i,n in enumerate((62,69,64,65) if j%2 else (57,60,64,62)):
            struck(w+.8+i*1.33,n,.053 if i==0 else .031,6.1,.31*np.cos(i*3.1))
for w in (2.,14.61,31.11,41.973,65.04):foot(w,36.73,.134 if w>14 else .061,5.86)
sweep(12.9,5.2,.04);sweep(23.,7.926,.083);sweep(31.,8.83,.067,True)
for i in range(5):
    sound(15+i*5.72,'KeelResonance',.205,(-1)**i*.317,1.13)
    sound(41.81+i*8.4,'Fan',.104,(-1)**i*.37,.856)
for j in range(4):sound(54+j*3.2,'Leak',.061,-.43+j*.28)
for w in [45.21,63.62,70.46,79.59,85.12]:sound(w,'Finder',.154,-.28,1.16 if w<77 else .77)
for w in np.arange(79.36,91.,1.061):
    foot(w,57.,.094,.41);foot(w+.164,45.,.052,.31)
# A precursor builds in near-silence. All the faults correspond to visible events.
for n,p in [(35,-.45),(36,.39),(54,-.6),(65,.67)]:bowed(83.,n,12.6,.043,p)
sweep(86.,6.04,.146,False,85,1060);foot(92.02,38.,.439,5.71)
sweep(92.079,3.46,.139,True,121,4720)
sound(92.14,'BeamCreak',.66);sound(94.2,'Induction',.198)
for j,w in enumerate([98.14,100.68,103.24]):
    sound(w,'Fault',.503,(-1)**j*.33,.93+j*.06);foot(w+.07,47-3*j,.28,1.71)
for j,w in enumerate(np.arange(101.57,121.77,1.1)):
    foot(w,36.71,.089+j*.009,1.62)
    if j%2==1:struck(w+.581,49+(j%3)*5,.066,1.93,.3)
for j in range(10):
    for k,n in enumerate([(26,33,40),(27,34,45),(22,29,40),(21,26,37)][j%4]):
        bowed(101.44+j*4.743+k*.27,n,7.97,.067 if k==0 else .056,.38*(k-1))
for w in (108.02,110.31,112.97,117.71,120.84):sweep(w,.94,.082,True,54,581)
sweep(114.392,8.04,.171,False,39,366)
sound(122.43,'Breach',.731);sound(122.52,'Strike',.561,.14,.74)
foot(122.46,30.86,.381,4.716)
sound(124.6,'BeamCreak',.491,-.327,.741)
for i in range(21):sound(122.53+R.uniform(0,8.31),'Shatter'+str(i%3),R.uniform(.036,.241),R.uniform(-.9,.88),R.uniform(.6,1.51))
for w in [125.77,129,134.839]:sound(w,'VentBurst',.243,.37,.6)
sweep(132.,7.,.121,False,66,412);sound(139.,'Plunge',.61)
for n in [21,28,33,38,49,52]:bowed(139.17,n,14.16,.057,R.uniform(-.547,.547))
sweep(139.4,13.859,.243,False,27,266)
for i in range(4):foot(147+i*1.936,36.,.236)
sound(153.32,'Skid',.98);sound(153.42,'Ground',.58,0.,.76)
for i in range(39):sound(153.48+R.uniform(0,7.),'Shatter'+str(i%3),R.uniform(.058,.273),R.uniform(-.9,.9),R.uniform(.516,1.21))
for w in (154.11,156.87,158.67):foot(w,32.,.421,3.82)
sweep(153.3,8.01,.21,True,31,358)
sound(160.4,'Aeolian',.324,-.42,.655);sound(163.8,'Aeolian',.266,.57,.978)
sound(166.21,'BeamCreak',.216,.11,.712);sound(171.88,'KeelResonance',.234)
for i,n in enumerate([50,57,52,53]):struck(164.61+i*1.86,n,.081,7.753,.42*np.sin(i*2.33))
for w in (174.33,175.63,176.88,178.05):
    foot(w,54.,.154,.61);foot(w+.184,43.,.087,.34)
sound(174.62,'Finder',.263,0.,.78)
# A short machine room and the long glass vault have distinct early reflections.
dry=bus.copy()
for i in range(2):
    t=time(5.51);tail=(cloud(t,115,640)+.231*cloud(t,765,4200))*np.exp(-t*1.641)
    tail*=.264/np.sqrt(np.sum(tail*tail))
    for tap in [.046,.092,.156,.19,.331,.44,.502,.724]:
        tail[round((tap+R.random()*.012)*sr)]+=R.uniform(.047,.156)
    bus[i]+=fftconvolve(.74*dry[1-i]+.26*dry[i],tail,mode='full')[:N]
out=np.tanh(bus*1.48)*.917
out*=fade(time(180),1.2,1.15)
assert np.isfinite(out).all()
with wave.open(str(base/'Vigil-Master.wav'),'wb') as wav:
    wav.setparams((2,2,sr,0,'NONE','NONE'));wav.writeframes(np.round(out.T*32768).astype('<i2').tobytes())
print('VIGIL MIX',N,'peak',abs(out).max(),'stereo',np.std(out[0]-out[1]),flush=True)
