"""Print the revised flight-deck stems over Afterglow.py's full stereo mix.
All source oscillators and impulse responses below are generated in memory.
Run after Audio/Afterglow.py. Does not change the 0.0.4 master.
"""
from pathlib import Path
import os, wave
import numpy as np
from scipy.signal import butter,sosfilt
folder=Path(__file__).resolve().parent
src=folder/'Vigil-Master.wav'
target=folder/'Vigil-HFR.wav'
with wave.open(str(src),'rb') as a:
    sr=a.getframerate()
    assert (a.getnchannels(),a.getsampwidth(),a.getnframes())==(2,2,sr*180)
    mix=np.frombuffer(a.readframes(a.getnframes()),dtype='<i2').astype('f').reshape(-1,2)/32768
rng=np.random.default_rng(27028)
tau=2*np.pi
def phase(sig): return np.sin(tau*np.cumsum(sig)/sr)
def clock(seconds):return np.arange(round(sr*seconds),dtype='f')/sr
def wind(t,lo,hi):
    white=rng.standard_normal(t.shape,dtype='f')
    w=sosfilt(butter(3,[lo,hi],'bandpass',fs=sr,output='sos'),white)
    return w/max(1e-8,w.std())
def env(t,attack,tail):
    return np.minimum(1,t/attack)**2*np.minimum(1,(t[-1]-t)/tail)**2
def print_sound(at,sound,level,pan,room=.14):
    # Early double reflection of the metal deck, small interaural delays.
    for delay,volume,x in [(0,1,pan),(.033,room,-pan*.68),(.073,room*.68,pan*.4),(.138,room*.24,-.11)]:
        for i,side in enumerate([-1,1]):
            j=round(sr*(at+delay+max(0,-side*x)*.00053))
            mix[j:j+len(sound),i]+=sound*(volume*level*np.sqrt(1+side*x))
def quiet(a,b,attack,release,floor):
    start=round(a*sr)
    t=clock(b-a)
    mix[start:start+len(t)]*=(1.-(1.-floor)*env(t,attack,release))[:,None]
# The event reaches the viewer in the vibrations of the hull, not as sound in space.
quiet(91.24,92.225,.289,.199,.165)
t=clock(4.45)
hull=phase(36+52*np.exp(-t*3.3))+wind(t,33,171)*.35
print_sound(91.947,hull*env(t,.025,.85)*np.exp(-.85*t),.127,.06,.31)
for i in range(3):
    t=clock(1.694)
    crack=(np.exp(-2.9*t)*wind(t,215+i*92,1760)+.48*phase(241+i*143+4*np.cos(t*58)))*env(t,.033,.95)
    print_sound(94.438+i*.129,crack,.028,[-.78,.49,-.22][i])
# Return at 334 degrees. The aerial coasts, measurements decohere.
for i,w in enumerate((97.21,97.674,98.145,98.646,99.235)):
    t=clock(.241)
    carrier=phase(941+311*np.exp(-t*29)+i*18+31*np.sin(69*t))
    sig=carrier*np.exp(-t*19)*env(t,.003,.079)
    print_sound(w,sig,.058*(1-i/5),-.5)
t=clock(2.95)
sweep=phase(1329-302*t+41*np.sin(19*t)+9.14*np.sin(1071*t))
chatter=(.41*wind(t,1730,5220)+.56*sweep)*(.24+.76*np.sin(23*t+4*np.sin(11*t))**10)
print_sound(97.827,chatter*env(t,.571,1.09),.064,-.59)
# Beat frequency splits as the reference stars slip.
t=clock(3.09)
for sign in [-1,1]:
    note=phase(346+sign*(.83+5*t*t)+.92*np.sin(6*t))
    print_sound(100.26,note*env(t,.637,.693),.026,sign*.38)
# Six independent disconnectors and their low mechanical after-rings.
for i in range(6):
    t=clock(.95)
    tone=phase(82.-i*6.+162.*np.exp(-t*41.))
    thud=(tone*np.exp(-t*6.8)+wind(t,999,4892)*np.exp(-t*66.)*.54)
    print_sound(102.93+.44*i,thud*env(t,.002,.09),.097,.46-i*.056)
quiet(105.819,107.28,.25,.522,.53)
# The 07 interlock starts with a pressure valve. Two pairs of dogs release,
# the carriage rolls into its side pockets and the enclosure opens at 63.3 s.
t=clock(1.56)
print_sound(58.51,(wind(t,330,2760)+.19*wind(t,3610,6700))*env(t,.115,.94),.019,-.19,.26)
for i,f in enumerate([978.,1304.]):
    t=clock(.41)
    print_sound(59.82+.091*i,np.sin(tau*f*t)*env(t,.009,.303)*np.exp(-5.3*t),.017,.32)
for t0,side,f in [(60.19,-.45,197.),(60.32,.42,171.),(60.546,.04,91.),(62.654,-.66,82.),(62.699,.65,79.)]:
    t=clock(.73)
    hammer=phase(f+91*np.exp(-86*t))*np.exp(-14*t)+.37*phase(f*3.21+91*np.exp(-100*t))*np.exp(-16*t)
    hammer+=wind(t,670,5700)*np.exp(-68*t)*.59+wind(t,49,176)*np.exp(-7*t)*.37
    print_sound(t0,hammer*env(t,.002,.17),.084,side,.326)
for side in (-1,1):
    t=clock(2.15);p=t/2.15
    speed=16.*p**2*(1-p)**2
    v=phase(43.+side*.8+86*speed)
    whine=phase(173.+.9*side+451*speed+.62*np.sin(57*t))
    print_sound(60.57,(v+.159*whine+.53*wind(t,98,730)+.13*wind(t,1220,4230))*speed,.029,.61*side,.23)
t=clock(2.99)
print_sound(61.72,wind(t,74,610)*env(t,1.1,1.1),.013,-.05,.17)
peak=np.abs(mix).max()
if peak>.981:mix*=.981/peak
assert np.isfinite(mix).all()
tmp=target.with_suffix('.part')
with wave.open(str(tmp),'wb') as out:
    out.setparams((2,2,sr,0,'NONE','NONE'))
    out.writeframes(np.rint(mix*32767).astype('<i2').tobytes())
os.replace(tmp,target)
print('DECK_MIX_OK',sr,'Hz, peak',round(float(abs(mix).max()),4))
