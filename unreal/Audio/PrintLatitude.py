"""Mix from 24 dry/wet prints. Linked envelope is printed into each stem for an additive FLP."""
from pathlib import Path
from scipy.io.wavfile import write
from scipy.ndimage import maximum_filter1d,uniform_filter1d
from scipy.signal import butter,sosfilt
from EquatorScore import sections,markers,arrange
import numpy as np,sys,struct
sr=48000
work=Path(sys.argv[1]);mix=work/'Latitude';mix.mkdir(exist_ok=True)
n=180*sr
def read(j):
    x=np.load(work/'Pre'/('%02d.npy'%j),mmap_mode='r')
    return sosfilt(butter(2,24,fs=sr,btype='highpass',output='sos'),x,axis=0).astype('f')
def master():
    y=np.zeros((n,2),'f')
    for i in range(24):y+=read(i)
    t=np.arange(n,dtype='f')/sr
    ride=np.interp(t,[0,9,15,36,42,55,65,80,86,92,93.63,94,97,103,107,119,122.37,122.43,126,135,150,153.27,153.32,160,162,169,179],
           [1.17,1.06,.98,.94,1,1.19,1.14,1.28,1.2,1.,.24,.89,1.28,1.02,.98,.93,.85,.91,.97,.96,.87,.85,.88,1.04,1.36,1.72,1.41]).astype('f')
    ride*=np.interp(t,[0,93.47,93.65,93.98,94.,122.18,122.38,122.428,122.43,179.981],[1,1,.04,.04,1,1,.15,.15,1,1]).astype('f')
    base=np.sqrt(uniform_filter1d((y*y).mean(1),round(sr*.43)).clip(.000001))
    ride*=(1./np.maximum(.92,base))**.26
    ride*=float(sys.argv[2]) if len(sys.argv)>2 else .085
    ceiling=maximum_filter1d(np.max(np.abs(y),axis=1)*ride,round(sr*.052))
    ceiling=uniform_filter1d(np.maximum(.867,ceiling),round(sr*.039))
    ride*=.867/ceiling
    y*=ride[:,None]
    print('Peak',np.max(np.abs(y)),'rms dB',20*np.log10(np.std(y)),'correlation',np.corrcoef(y.T)[0,1])
    print('5-s dB',np.around(20*np.log10(np.std(y.reshape(36,-1),1))).astype(int))
    write(work/'Latitude.wav',sr,y)
    np.save(work/'ride.npy',ride)
    if 'print' not in sys.argv:return
    check=np.zeros_like(y)
    for j,name in enumerate(sections):
        z=read(j)*ride[:,None];check+=z
        write(mix/('%02d %s.wav'%(j+1,name)),sr,z)
    print('recombination',np.max(abs(y-check)))
    assert np.max(abs(y-check))<1.e-5
def midi():
    def var(n):
        vals=[n&127];n>>=7
        while n:vals.append(128|n&127);n>>=7
        return bytes(vals[::-1])
    def meta(code,s):
        s=s.encode();return bytes([255,code])+var(len(s))+s
    def tr(seq):
        last=0;r=b''
        for tick,x in sorted(seq,key=lambda e:e[0]):
            r+=var(tick-last)+x;last=tick
        r+=var(max(0,180*960-last))+bytes.fromhex('ff2f00')
        return b'MTrk'+struct.pack('>I',len(r))+r
    tracks=[tr([(0,meta(3,'Latitude / 60 BPM')),(0,bytes.fromhex('ff51030f4240'))]+[(round(t*960),meta(6,m)) for t,m in markers])]
    for idx,notes in enumerate(arrange()[:18]):
        # Keep simultaneous parts separate when the receiving DAW honors MIDI ports.
        events=[(0,meta(3,sections[idx])),(0,bytes([255,33,1,idx//15]))]
        channel=9 if idx==16 else idx%15+(idx%15>=9)
        programs=[43,42,41,40,40,44,42,40,60,57,58,70,71,73,19,52,0,47]
        events.append((0,bytes([192+channel,programs[idx]])))
        for t,d,m,g,art in notes:
            events+=[(round(960*t),bytes([144+channel,m,min(124,round(25+g*99))])),(round(960*min(t+d,180)),bytes([128+channel,m,0]))]
        tracks.append(tr(events))
    (mix/'Latitude - conductor.mid').write_bytes(b'MThd'+struct.pack('>IHHH',6,1,len(tracks),960)+b''.join(tracks))
if __name__=='__main__':
    if '--midi' not in sys.argv:master()
    midi()
