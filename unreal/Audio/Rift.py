"""Original sound design. Mono point sources and a sample-accurate stereo cut,
synthesised from damped resonators, filtered noise and inharmonic strings.
No external sample, plug-in, or MIDI dependency. Python, NumPy, 44100 Hz.
"""
from pathlib import Path
import numpy as np, wave
base=Path(__file__).resolve().parent
folder=base/'Rift'
folder.mkdir(exist_ok=True)
rate=44100
rng=np.random.default_rng(551928)
tau=np.pi*2
def wavefile(path,x):
    chans=x.shape[0] if x.ndim==2 else 1
    assert np.isfinite(x).all() and abs(x).max()<=1
    with wave.open(str(path),'wb') as w:
        w.setparams((chans,2,rate,0,'NONE','NONE'))
        w.writeframes(np.round(x.T*32750).astype('<i2').tobytes())
    print(path.stem,chans,round(x.shape[-1]/rate,2),'s',round(20*np.log10(np.std(x)),1),'dBFS',flush=True)
def seconds(s):return np.arange(round(s*rate))/rate
def band(t,fc,width):
    freq=np.fft.rfftfreq(len(t),1./rate)
    spec=np.exp(-.5*((freq-fc)/width)**2)*np.minimum(freq/66,1)**2
    src=np.fft.irfft((rng.normal(size=len(freq))+1j*rng.normal(size=len(freq)))*spec,n=len(t))
    return src/(src.std()+1e-12)
def peak(x,a):return x*(a/abs(x).max())
def env(t,delay,attack,release):
    u=np.maximum(0,t-delay)
    return np.exp(-u/release)*(1-np.exp(-u/attack))
def gate(t,ll,up,down):
    return np.sin(np.pi*.5*np.clip(t/up,0,1))**2*np.sin(np.pi*.5*np.clip((ll-t)/down,0,1))**2
def mono(name,x,gain,loop=False):
    x=x-x.mean()
    if loop:
        # Wind, steam and motor do not share a period. Equal-power splice
        # into their own start. No tail silence in the looping assets.
        cross=round(.48*rate)
        a=np.linspace(0,np.pi/2,cross)
        x[-cross:]=x[-cross:]*np.cos(a)+x[:cross]*np.sin(a)
        x=x[cross:]
    else:
        x[:90]*=np.linspace(0,1,90);x[-1220:]*=np.linspace(1,0,1220)
    wavefile(folder/(name+'.wav'),peak(x,gain))
def clink(t,at,hz,size,tone=.09):
    u=np.maximum(t-at,0)
    return size*np.sin(tau*(hz*u+np.cos(128*u)*.13))*env(t,at,.00052,tone)
def ping(t,at,hz,duration):
    return (.67*np.sin(tau*hz*t)+.26*np.sin(tau*hz*2.009*t)+.18*np.sin(tau*hz*.5*t))*env(t,at,.006,duration)
t=seconds(6.67)
x=band(t,113,45)*.14+band(t,538,263)*.14+band(t,3280,2110)*.16
x+=np.sin(tau*619*t+.38*np.sin(tau*1.13*t))*.029
x*=(.48+.38*np.sin(tau*t*.44+.9*np.sin(t*2.6))+.092*np.sin(44*t)+.3*env(t,3.8,.03,.94))
mono('Leak',x,.68,True)
t=seconds(9.13)
spin=44*t+.33*np.sin(2.7*t)
x=band(t,160,77)*.39+band(t,841,520)*.14
for n in (2,3,5,7,11):x+=np.sin(tau*n*spin+.097*np.sin(25*t))*1.02/n
x*=.59+.11*np.sin(2*np.pi*8.8*t)+.053*np.sin(4.4*t)
mono('Fan',x,.54,True)
t=seconds(7.53)
x=band(t,86,32)*.31+band(t,420,110)*.164
z=tau*(54.5*t+.052*np.sin(5.7*t)+.39*np.sin(.77*t))
for n in (1,2,4,6,12):x+=.66/np.sqrt(n)*np.sin(z*n+.15*np.sin(t*53))
for a in (.68,2.31,4.19,4.23,6.13):
    x+=(.44*band(t,1494,652)+.9*band(t,235,148))*env(t,a,.001,.051)
mono('Induction',x,.54,True)
t=seconds(12.31)
x=band(t,119,66)+.31*band(t,485,217)+.15*band(t,1987,1421)
x+=.52*band(t,651,12)*(.44+.34*np.sin(.84*t))+.14*band(t,1139,37)
x*=.56+.25*np.sin(1.55*t)+.13*np.cos(3.3*t)+.07*np.cos(6.1*t)
mono('Aeolian',x,.77,True)
t=seconds(7.71)
x=band(t,69,27)*.56+band(t,117,52)*.31+band(t,353,153)*.16
x+=.28*np.sin(2*np.pi*34*t+.52*np.cos(t*2.5))+.14*np.sin(2*np.pi*69*t)
x*=.51+.17*np.sin(1.7*t)+.088*np.sin(13.4*t)
mono('KeelResonance',x,.58,True)
t=seconds(1.32)
x=.77*ping(t,.012,718,.064)+.62*ping(t,.11,1077,.093)+.24*ping(t,.46,718,.136)+.051*band(t,3660,1712)*env(t,0,.005,.175)
mono('Finder',x,.36)
t=seconds(3.71)
x=(band(t,205,110)+.61*band(t,846,310)+.23*band(t,2710,1370))*(.49*env(t,.06,.28,.4)+env(t,1.36,.24,.89))
x+=.039*np.sin(2*np.pi*(223*t+.24*np.sin(8*t)))*env(t,1.6,.4,1.1)
mono('Breath',x,.27)
for j in range(3):
    t=seconds(1.56+j*.13)
    x=(.52*band(t,129+j*41,85)+.39*band(t,1374,727)+.17*band(t,3697,2680))*env(t,0,.0011,.039)
    for k in range(32):
        a=.032+1.19*rng.random()**2
        x+=clink(t,a,rng.uniform(543,3792),rng.uniform(.026,.18)*np.exp(-a*2.03),rng.uniform(.029,.17))
    mono('Shatter'+str(j),x,.65)
t=seconds(3.16)
x=band(t,113,42)*env(t,.013,.037,.42)+.39*band(t,340,90)*env(t,.058,.12,.57)
for hz in (61.5,96,214,232,379,1136):
    x+=.34*np.sin(tau*(hz*t+1.8*np.sin(5.9*t)+.19*np.sin(t*23)))*env(t,.08,.27,.74)
for i in range(12):x+=clink(t,rng.uniform(.1,1.75),rng.uniform(222,762),.12,.21)
mono('BeamCreak',x,.6)
t=seconds(1.65)
x=band(t,185,116)*env(t,0,.002,.097)+band(t,1394,808)*.32*env(t,.03,.004,.034)
x+=.7*band(t,380,190)*env(t,.58,.004,.139)+band(t,2180,1150)*.21*env(t,.56,.005,.071)
for n in range(22):x+=clink(t,rng.uniform(.02,.82),rng.uniform(273,3281),.041,.13)
mono('VentBurst',x,.65)

# Sensor failure, a fractured bulkhead and an ice strike all have different
# transients. The alarm occupies a gap in the orchestra at 880 Hz.
t=seconds(.69)
x=ping(t,.006,882,.083)+.82*ping(t,.225,661.5,.099)
x+=.054*band(t,1380,390)*(env(t,0,.002,.08)+env(t,.223,.002,.041))
mono('Fault',x,.54)
def grains(x,time,count,rate0,rate1,kick):
    for i in range(count):
        n=round(rng.uniform(.021,.132)*rate);u=np.arange(n)/rate
        at=round(rng.random()**1.6*time*rate)
        hz=rng.uniform(rate0,rate1)
        gain=kick*rng.uniform(.2,1.)
        x[at:at+n]+=gain*env(u,0,.00038,rng.uniform(.007,.031))*(np.sin(tau*hz*u)+.57*np.sin(tau*hz*2.52*u)+rng.normal(0,.53,n))
t=seconds(3.74)
x=band(t,83,47)*env(t,.024,.005,.46)+.81*band(t,374,173)*env(t,.002,.001,.16)
x+=(1.32*band(t,3141,2198)+.76*band(t,8403,3410))*env(t,.001,.001,.022)
x+=.52*band(t,1360,814)*env(t,.056,.011,.18)+.61*band(t,99,32)*env(t,.21,.044,.67)
for h,d in [(370,.06),(516,.044),(927,.09),(1552,.19)]:
    x+=.23*np.sin(tau*(h*t-15*t*t)+.8*np.sin(113*t))*env(t,d,.013,.27)
for i in range(11):
    a=.12+.073*i+.017*rng.random()
    x+=.41*env(t,a,.003,.061)*band(t,rng.uniform(110,771),183)
grains(x,1.65,268,735,3257,.094)
mono('Breach',np.tanh(x*.83),.95)
t=seconds(6.47)
def dip(a,e,d):
    return np.sin(tau*(31*t-.68*np.exp(-47*t)))*env(t,a,e,d)
x=1.33*dip(.002,.007,.82)+.85*band(t,77,35)*env(t,.014,.025,1.37)
x+=.47*band(t,172,110)*env(t,.035,.044,.82)
slide=gate(t,5.23,.15,1.85)*(.48+.31*np.sin(9*t+np.sin(4.8*t))+.14*np.sin(t*42))
x+=slide*(.32*band(t,330,191)+.17*band(t,1755,1060)+.063*band(t,6677,2170))
for i in range(20):
    a=rng.uniform(.047,3.77)
    x+=(.2*band(t,221,163)+.45*band(t,84,35))*env(t,a,.02,.185)
for hz in (122,257,291,544):
    x+=.18*slide*np.sin(tau*(hz*t+2.2*np.sin(4.3*t)+.54*np.sin(t*13.5)))
grains(x,4.22,440,497,4479,.101)
mono('Skid',np.tanh(x*.74),.94)
# "Fall line"  — bowed metal harmonics arc from F to a detuned C pedal,
# a motor pulse breaks off at first contact, then the escape pod is left alone.
duration=34
t=seconds(duration)
bus=np.zeros((2,len(t)))
def pan(at,v,pos):
    start=round(rate*at)
    n=min(len(v),len(t)-start)
    if n<1:return
    angle=(pos+1)*np.pi/4
    bus[0,start:start+n]+=np.cos(angle)*v[:n]
    bus[1,start:start+n]+=np.sin(angle)*v[:n]
def glass(at,sec,hz,gain,pos,kind=0):
    # Bank of long inharmonic partials with a different slow beating phase on each voice.
    u=seconds(sec)
    phi=rng.uniform(0,tau)
    mod=.034*np.sin(u*3.04+phi)+.022*np.sin(u*.69+phi*.42)
    a=tau*(u*hz+mod)
    v=np.zeros(len(u))
    for n,ratio in enumerate(((1,2.002,3.001,4.03,5.018,6.08,8.05),(1,1.0013,2.006,2.991,4.012,5.02,6.01,7.05),(1,1.502,2.001,3.813,6.732))[kind]):
        v+=np.sin(a*ratio+rng.uniform(0,tau))*(.83+.17*np.sin(u*(1.02+n*.66)+phi))/(n+1)**(1.31 if kind!=1 else .86)
    if kind==2:v*=env(u,0,.019,sec*.33)
    else:v*=gate(u,sec,sec*.39,sec*.41)
    pan(at,v*gain,pos)
def choir(at,sec,hz,v):
    for i,m in enumerate((.9981,1.,1.0024)):
        glass(at+i*.061,sec-i*.078,hz*m,v*.51,(-.85,.0,.86)[i],1)
def hit(at,d,f,gain,p):
    u=seconds(d)
    x=.45*band(u,f,.48*f)+.32*band(u,2.15*f,.63*f)+.09*band(u,1363,908)
    x+=np.sin(tau*(u*f*.69-2.9*np.exp(-19*u)))
    pan(at,x*env(u,0,.008,d*.22)*gain,p)
def climb(at,d,g):
    u=seconds(d)
    mt=gate(u,d,d*.81,d*.08)
    for voice in range(3):
        air=band(u,190+voice*500,81+voice*246)*(.42/(1+voice))
        pan(at,g*mt*(air+.046*np.sin(tau*(75+31*voice)*u**1.73)),(voice-1)*.78)
for k in range(2):
    bed=band(t,62,28)*.25+band(t,214,62)*.073+band(t,1010,671)*.011
    v=(.64+.21*np.sin(t*1.07+.83*k))*(1-.87*np.exp(-.5*((t-13.9)/1.32)**2))
    pan(0,bed*gate(t,34,1.1,5.9)*v,(k*2-1)*.71)
for hz,g in ((43.654,.27),(87.307,.16),(130.81,.14),(207.65,.09),(261.626,.069),(391.995,.047)):
    choir(0,8.34,hz,g)
for at,f,p in [(.27,523,.61),(1.29,392,-.42),(3.09,329,.03),(5.2,311,-.6),(7.57,311.2,.52),(8.86,155.6,-.53)]:
    glass(at,4.9,f,.13,p,2)
for i in range(11):
    a=3.84+.587*i
    hit(a,.54,91,.117+.017*i,(-1)**i*.19)
    if i>3:hit(a+.29,.32,183,.093,-.49)
climb(3.61,6.85,.62)
for n in (36.71,49.,130.81,146.83,195.99,207.65):choir(3.72,6.77,n,.078)
hit(10.391,3.33,58,.93,0)
hit(10.64,1.91,111,.37,-.58)
for k in (-1,1):
    a=seconds(3.67)
    pan(10.41,(band(a,114,71)*.19+band(a,767,483)*.048)*env(a,.014,.064,.72),k*.78)
    for n in (431,765,1136,1301):
        glass(10.53+rng.uniform(0,.21),5.33,n*(1+k*.001),.048,k*.76,2)
glass(11.27,5.59,2370,.019,0)
for n in (32.703,65.405,98.,155.563,261.63,392.):choir(13.38,8.47,n,.144 if n<80 else .079)
for n in (30.86,61.74,92.5,185.,220.,277.18):choir(18.91,5.91,n,.112)
for j in range(15):
    hit(16.3+j*.55,.84,110-j*1.44,.115+.014*j,.23*(-1)**j)
    if j>8:hit(16.52+j*.55,.46,145,.13,.41*(-1)**j)
climb(17.86,6.79,.64)
for j in range(14):
    hit(24.58+rng.random()**1.8*3.89,rng.uniform(.3,1.14),rng.uniform(74,210),rng.uniform(.11,.31),rng.uniform(-.71,.68))
hit(24.59,4.13,55,.82,0)
for k in (-1,1):
    u=seconds(5.45)
    pan(24.68,(band(u,74,41)*.37+band(u,449,134)*.18+band(u,2004,902)*.072)*gate(u,5.45,.24,2.35),k*.83)
    glass(28.84,4.77,698.45+k*.56,.093,k*.7,2)
for n in (65.41,98.,174.61,261.63):choir(28.93,4.84,n,.036)
for i in range(3):pan(30.28+i*.93,ping(seconds(.73),.018,879,.079)*.193,0)
# Different early reflections on each wall, plus a diffuse tail whose high
# frequencies die out faster. Source files remain dry for runtime spatialisation.
refl=np.zeros_like(bus)
for i in (0,1):
    ir_t=seconds(2.27)
    ir=(band(ir_t,442,383)*env(ir_t,.067,.06,.54)+.4*band(ir_t,2015,1202)*env(ir_t,.039,.04,.22))
    ir=ir*.071/np.linalg.norm(ir)
    for delay,g in [(33,.168),(54,.124),(73,.113),(86,.081),(118,.059),(174,.051)]:
        ir[round((delay+rng.uniform(0,9))*rate*.001)]+=g
    size=1<<int(np.ceil(np.log2(len(t)+len(ir))))
    source=.62*bus[i]+.38*bus[1-i]
    refl[i]=np.fft.irfft(np.fft.rfft(source,size)*np.fft.rfft(ir,size),size)[:len(t)]
master=np.tanh((bus+refl)*1.08)*gate(t,34,.12,.66)
master=peak(master,.66)
wavefile(folder/'Descent.wav',master)
# Reference film has exactly the same sound cue times and gains as PPImpact.
for name,at,g in [('Fault',n,.64) for n in (3.6,5.2,6.96,8.44)]+[('Breach',10.4,1.),('Plunge',16.1,.72),('Skid',24.6,1.)]:
    with wave.open(str((folder if name!='Plunge' else base/'Prints')/(name+'.wav')),'rb') as w:
        assert w.getframerate()==rate and w.getnchannels()==1
        signal=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768
        j=round(at*rate)
        master[:,j:j+len(signal)]+=signal*g*.69
# Common bus trim leaves headroom for AAC encoding. No dynamic changes to the theme.
master*=.70
wavefile(base/'Descent-mix.wav',master)
print('film peak',abs(master).max(),'side ratio',np.std(master[0]-master[1])/np.std(master.sum(axis=0)),flush=True)
