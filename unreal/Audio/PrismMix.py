"""PRISM • edit existing Latitude session prints and CC0 location effects.
There is no synthesizer or note generator here. All sounds originate in the
24 recorded session stems or named, provenance-checked CC0 Ogg files.
Usage: python PrismMix.py /path/to/Latitude /path/to/Prism
"""
from pathlib import Path
import os,sys,math,warnings,functools,argparse,shutil,hashlib,json
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
import av
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d,uniform_filter1d
from scipy.signal import sosfilt,butter,resample_poly
import pyloudnorm as loudness
p=argparse.ArgumentParser()
p.add_argument('session',type=Path);p.add_argument('production',type=Path)
p.add_argument('--cache',action='store_true')
p.add_argument('--mode',choices=['all','stems','film'],default='all')
a=p.parse_args()
work=a.production;session=a.session
out=work/'Music';out.mkdir(parents=True,exist_ok=True)
source=Path(__file__).resolve().parent/'PrismSources'
game=out/'UE';game.mkdir(exist_ok=True)
library=work/'External/FX' if a.cache else source
sr=48000
def n(t):return int(round(t*sr))
def fade(x,left,right):
    up=min(len(x),max(1,n(left)));down=min(len(x),max(1,n(right)))
    x[:up]*=np.linspace(0,1,up,dtype='f')[:,None];x[-down:]*=np.linspace(1,0,down,dtype='f')[:,None]
    return x
def window(x,t0=0,t1=None):return np.ascontiguousarray(x[n(t0):n(t1) if t1 else None]).copy()
def clean(x,hi=None,lo=None):
    if lo:x=sosfilt(butter(2,lo,fs=sr,btype='highpass',output='sos'),x,axis=0).astype('f')
    if hi:x=sosfilt(butter(3,hi,fs=sr,output='sos'),x,axis=0).astype('f')
    return x
def norm(x,peak=1):
    return x*(peak/max(.000001,float(np.abs(x).max())))
def loop(x,seam):
    m=n(seam);assert len(x)>m*2
    w=np.linspace(0,math.pi/2,m,dtype='f')[:,None]
    return np.concatenate([x[m:-m],x[-m:]*np.cos(w)+x[:m]*np.sin(w)])
def pan(x,pot):
    return x*np.sqrt(np.array([1.-pot,1.+pot],dtype='f'))
def widen(x,width):
    m=(x[:,0]+x[:,1])*.5;d=(x[:,0]-x[:,1])*.5*width
    return np.stack([m+d,m-d],1)
def gain(x,dB):return x*float(10**(dB*.05))
def db(x):return float(20*np.log10(np.max(abs(x))+.0000001))
fxfiles={f.stem:f for f in library.rglob('*.ogg') if f.name.lower()!='preview.ogg'}
manifest=source/'sources.json'
expected=json.loads(manifest.read_text('utf-8-sig')) if manifest.is_file() else {}
sources={}
@functools.lru_cache(56)
def fx(name):
    path=fxfiles[name]
    pack=path.relative_to(library).parts[0]
    if 'CC0' not in (library/pack/'License.txt').read_text(encoding='utf-8-sig',errors='ignore'):
        raise ValueError('Missing CC0 license for '+name)
    entry=[pack,hashlib.sha256(path.read_bytes()).hexdigest()]
    if (not a.cache or name in expected) and expected.get(name)!=entry:
        raise ValueError('Source pack or checksum mismatch for '+name)
    if a.cache:
        target=source/pack
        target.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(path,target/path.name)
        shutil.copyfile(library/pack/'License.txt',target/'License.txt')
    sources[name]=entry
    with av.open(str(path)) as handle:
        conv=av.AudioResampler(format='fltp',layout='stereo',rate=sr)
        units=[]
        for frame in handle.decode(audio=0):
            for r in conv.resample(frame):units.append(r.to_ndarray().T)
        units.extend(r.to_ndarray().T for r in conv.resample(None))
        return np.ascontiguousarray(np.concatenate(units,axis=0),dtype='f')
def processed(name,rate=1.,lp=16500,hp=26.,span=None):
    x=fx(name)
    if span:x=window(x,*span)
    if rate!=1.:
        x=resample_poly(x,100,round(rate*100),axis=0).astype('f')
    x=clean(x,lp,hp)
    return fade(norm(x),.00061,min(.112,.19*len(x)/sr))
def printstem(j):
    path=next(session.glob('%02d *.wav'%j))
    with warnings.catch_warnings():
        warnings.simplefilter('ignore',wavfile.WavFileWarning)
        hz,x=wavfile.read(path,mmap=True)
    assert hz==sr and x.shape==(sr*180,2) and x.dtype==np.float32
    return x
def segment(start,end,route,rides=None):
    printout=np.zeros((n(end)-n(start),2),np.float32)
    for j in route:
        stem=printstem(j)[n(start):n(end)]
        printout+=gain(stem,rides.get(j,0) if rides else 0)
    return printout
def write(path,x,peak=-1.9,target=None,soft=False,looped=False):
    x=np.ascontiguousarray(x,dtype='f')
    meter=loudness.Meter(sr)
    integrated=None
    assert np.isfinite(x).all() and db(x)>-90
    if target and len(x)>sr*.4:
        integrated=meter.integrated_loudness(x)
        assert np.isfinite(integrated)
        x=gain(x,target-integrated)
    if soft:
        # Linked look-ahead gain; identical gain on both channels preserves pan.
        width=n(.047)
        envelope=maximum_filter1d(np.max(abs(x),axis=1),width)
        limiter=1./np.maximum(1.,envelope/(10**(peak*.05)))
        limiter=uniform_filter1d(limiter,n(.026))
        x*=limiter[:,None]
    if db(x)>peak or not target:x=gain(x,peak-db(x))
    if target and len(x)>sr*.4:integrated=meter.integrated_loudness(x)
    if path.parent==game:wavfile.write(path,sr,np.rint(np.clip(x,-1,1)*32767).astype('<i2'))
    else:wavfile.write(path,sr,x.astype('<f4'))
    print(path.stem,len(x)//48,'ms','peak %.1f'%db(x),'%.1f LUFS'%integrated if integrated else '',flush=True)
class Bus:
    def __init__(self,duration):self.y=np.zeros((n(duration),2),'f')
    def place(self,t,x,level,panpos=0):
        begin=n(t);at=max(0,begin);skip=max(-begin,0);count=min(len(self.y)-at,len(x)-skip)
        if count>0:self.y[at:at+count]+=pan(gain(x[skip:skip+count],level),panpos)
    def effect(self,t,name,level=0,panpos=0,speed=1,lp=15200,hp=23,span=None):
        self.place(t,processed(name,speed,lp,hp,span),level,panpos)
    def wash(self,t,name,length,level,panpos=0,speed=1,lp=1330,edges=(.437,.618)):
        x=processed(name,speed,lp,25)
        x=loop(x,min(.413,len(x)*.29/sr))
        count=n(length)
        y=fade(np.tile(x,(1+count//len(x),1))[:count],*edges)
        self.place(t,y,level,panpos)
def interfaces():
    def f(key,seconds,peak,clips,closing=.096):
        b=Bus(seconds)
        for item in clips:b.effect(*item)
        write(game/('P7_'+key+'.wav'),fade(b.y,.0006,closing),peak)
    f('Tick',.082,-18,[(0,'tick_001',0,0,.79,3740,166)])
    f('Click',.164,-11,[(0,'switch_002',0,0,.82,5940,120),(.021,'impactSoft_medium_001',-7,0,.96,2730)])
    f('Lock',.446,-9,[(0,'switch_005',0,0,.86,4810),(.076,'impactMetal_light_001',-6,.22,.71,3216),(.09,'impactSoft_heavy_000',-3,-.16,.85,1440)])
    f('Deny',.385,-10,[(0,'impactPlate_light_001',0,0,.64,1460),(.008,'scratch_003',-9,0,.71,3270,81)])
    f('Scan',.741,-12,[(0,'doorOpen_001',-4,.16,1.09,2200),(.103,'glitch_001',-9,-.28,.87,1630,241)])
    f('Pulse',1.039,-5,[(0,'forceField_002',-5,.06,.82,4161),(.02,'impactMetal_heavy_002',0,-.09,.654,1731),(.106,'lowFrequency_explosion_000',-8,.16,1.2,147)])
    f('Turn',.344,-12,[(0,'switch_001',0,.08,.79,2523),(.031,'impactMetal_light_003',-7,-.14,.67,2171)])
    f('Link',1.382,-8,[(0,'doorClose_001',0,.17,.86,2422),(.177,'forceField_001',-8,-.14,.81,1630),(.093,'impactPlate_medium_002',-4,0,.73,1300)])
    f('Way',.87,-11,[(0,'doorOpen_000',0,.1,.84,1930),(.03,'forceField_004',-9,-.15,.9,1220)])
    f('Awake',2.19,-8,[(0,'doorOpen_001',-5,-.31,.62,4610),(.54,'forceField_001',-9,.13,.718,2380),(.122,'impactMetal_light_000',-7,.35,.69,1440)])
    f('Cut',1.812,-6,[(0,'impactMetal_heavy_001',-1,.11,.67,3023),(.016,'lowFrequency_explosion_001',-6,0,.83,207),(.18,'doorClose_000',-8,-.3,.49,921)])
    f('Alert',.92,-9,[(0,'impactMetal_medium_002',0,-.32,.671,2200),(.167,'impactMetal_medium_003',-3,.33,.721,3511)])
    f('Storm',2.19,-10,[(0,'impactPlate_heavy_003',0,-.14,.57,2160),(.1,'lowFrequency_explosion_001',-3,.22,.691,429)],.54)
    f('Thrust',2.71,-8,[(0,'spaceEngineSmall_001',-9,.21,1.19,4700),(.023,'impactMetal_light_001',-6,-.22,.89,2200),(.051,'thrusterFire_001',-3,-.2,1.32,3814)],.87)
    for key,effects in [('Drive',[('spaceEngineLarge_001',-6,-.31,.67),('spaceEngineLow_002',-3,.03,.81),('thrusterFire_002',-6,.54,.63)]),
                        ('Load',[('spaceEngineSmall_002',-1,-.3,.62),('computerNoise_000',-9,.38,.49)]),
                        ('Mind',[('spaceEngine_003',-4,.42,.74),('computerNoise_002',-11,-.12,.7)])]:
        layer=Bus(13.5)
        for name,g,bal,rate in effects:layer.wash(0,name,13.5,g,bal,rate,1570,(.03,.03))
        write(game/('P7_'+key+'.wav'),loop(layer.y,1.5),-5.5,-23,True)
    wind=segment(139.7,175.7,[24,20],{20:-15})
    write(game/'P7_Outside.wav',loop(wind,4),-5.5,-22,True)
def underscore():
    # Stems remain in their original key and time. Compound layers share start,
    # loop point and phase. No new score is generated by this edit.
    for label,beg,stop,join,tracks in [
        ('Orbit',.1,31.1,3,range(1,19)),
        ('Navigation',1.,33.,4,[1,2,3,4,5,8,9,11,12,14,15]),
        ('Glass',55,87,4,[1,2,3,4,5,13,14,15,16]),
        ('Snow',.0,87.,7,[1,2,3,4,5,6,12,13,14,15]),
        ('Cold',.0,87.,7,[7,8,9,10,11,16,17,18]),
        ('Fail',96.,125.,5,range(1,19)),
        ('Home',159.,180.,5,range(1,19))]:
        raw=widen(segment(beg,stop,tracks),1.096)
        master=loop(raw,join)
        write(game/('P7_Music'+label+'.wav'),master,-3.7,-20.7,True)
if a.mode!='film':
    interfaces();underscore()


def cinema():
    under={1:.8,2:.7,3:.32,8:-.35,9:.562,11:.66,15:.4,16:.6,17:1.5,18:1.3}
    def music(b,where,start,stop,level,edges=(.74,1.64),members=range(1,19)):
        x=segment(start,stop,members,under)
        b.place(where,fade(widen(x,1.142),*edges),level)
    def env(b,t,start,end,streams,level,pan7=0):
        b.place(t,fade(segment(start,end,streams),.32,.69),level,pan7)
    def store(label,b):
        x=clean(fade(b.y,.081,.231),None,24)
        write(out/(label+'.wav'),x,-2.11,-18.9,True)
    # 01. The viewer hears through the frame; distant shipyard activity is not
    # audible through vacuum. Scrapes and short arcs only enter in the close-up.
    b=Bus(21)
    music(b,.0,1.,22.,1.8,(1.7,1.77),[1,2,3,4,5,6,9,10,12,13,14,15,16])
    b.wash(1.8,'spaceEngineLow_002',17.,-27,.013,.72,144,(1.91,2.58))
    for t,pot in [(4.73,-.45),(8.31,.26),(9.93,.08),(11.33,-.37)]:
        b.effect(t,'impactMetal_heavy_002',-20,pot,.493,761)
    b.wash(11.55,'engineCircular_001',8.64,-27,.51,.89,1422)
    b.effect(12.52,'doorOpen_000',-23,.44,.581,3911)
    b.effect(13.1,'switch_003',-25,-.29,.74,2962)
    b.wash(13.25,'thrusterFire_001',6.28,-26,-.33,1.21,6200)
    # Non-tonal contact crackle from a physical impact library + interface static.
    for j in range(28):
        t=13.232+((j+.56*math.sin(2.216*j))/28)*6.16
        b.effect(t,'glitch_00'+str(1+j%4),-28-(j%4),-.24+.33*math.sin(j*1.12),.869+.07*(j%6),5900,1480,(0,.123))
        if j%5==0:b.effect(t+.07,'impactPlate_light_001',-27,.17,.74,6124,780)
    b.effect(19.59,'doorClose_002',-19,.29,.88,2104)
    b.effect(19.739,'impactPlate_heavy_001',-12,.17,.52,1025)
    store('Yard',b)
    # 02. The burn and transfer gallery lead into the last three beds.
    b=Bus(47)
    music(b,0,15.,25.,1.8,(.97,1.76))
    music(b,8.27,48.27,87.,.45,(2.1,2.63))
    b.wash(.21,'spaceEngineLow_002',9.,-17,.0,.72,460,(2.47,1.016))
    for j,t in enumerate([1.37,1.683,2.16,2.58,3.18,3.51]):
        b.effect(t,'impactPlate_heavy_00'+str(j%4),-19.+.881*j,(-.451,.476,0,0,-.18,.21)[j],.65,1040)
        b.wash(t,'thrusterFire_00'+str(j%4),8.924-t,-23.+.521*j,.295*math.cos(3*j),.73+.118*(j%3),1282,(.812,2.25))
    env(b,8.6,51.6,87.,[20],.813)
    b.wash(9.64,'computerNoise_001',36.56,-44,-.32,.485,2001)
    for j,t in enumerate([37.231,40.221,43.237]):
        side=.67-.59*j
        b.effect(t,'doorOpen_002',-22,side,.526,2570)
        b.effect(t+1.789,'doorClose_000',-18,side,.73,2310)
        b.effect(t+2.102,'impactSoft_heavy_002',-16.7,side,.71,1723)
        b.effect(t+2.281,'switch_003',-24,side,.89,2770)
    store('Berth',b)
    b=Bus(60)
    music(b,0.,0.,60.,.37,(1.736,2.46))
    env(b,0.,0.,52.,[19],.7)
    env(b,39.1,39.1,54.,[20],-.72)
    for i,t in enumerate([36.138,38.483,39.86,42.41,45.37,46.91]):
        b.effect(t,'forceField_00'+str(i%4),-16+i*.31,.43*math.sin(i*2.8),.63+.04*i,4634)
        b.effect(t+.056,'impactMetal_medium_00'+str(i%4),-15,.41*math.cos(i*1.477),.72,3681)
        b.effect(t+.067,'lowFrequency_explosion_001',-12-i,.0,.87,263)
    b.wash(50.85,'spaceEngine_003',8.93,-25,.0,.397,1283,(.77,1.91))
    b.effect(51.722,'doorOpen_000',-24,.3,.36,2111)
    store('Approach',b)
    b=Bus(26)
    music(b,0,87.,107.,.37,(.382,1.15))
    env(b,0.,87.,107.,[19,20,21],.861)
    music(b,19.56,127.,133.44,-4.214,(1.201,2.15),[1,2,3,5,6,11,15,16])
    for t,pan7,lv in [(6.999,.0,-5.19),(8.251,.19,-16.),(12.863,-.42,-18.),(17.52,.44,-16.),(21.459,.012,-5.42)]:
        b.effect(t,'lowFrequency_explosion_000',lv,pan7,.79,1539)
        b.effect(t+.07,'explosionCrunch_002',lv-6,.42-pan7,.683,5940)
        for j in range(4):
            b.effect(t+.143+j*.106,'glitch_00'+str(j+1),lv-18-j,-pan7,.75+.081*j,5611,211)
    for i in range(5):
        b.effect(21.88+i*.293,'impactGlass_heavy_00'+str(i%4),-18-i*.49,(i-2)*.34,.47+i*.066,7841)
        b.effect(21.737+i*.292,'impactPlate_medium_001',-17.3-i,(2-i)*.24,.537,1480)
    store('Front',b)
    b=Bus(22)
    music(b,0,107.,129.,.1,(.87,1.71))
    env(b,0.,107.,129.,[19,21,22],.44)
    b.wash(3.6,'engineCircular_000',11.8,-26,.12,.673,732,(1.7,.9))
    # Camera-side strike at original session time 122.43 s, exactly 15.43 s here.
    b.effect(15.421,'lowFrequency_explosion_001',-3.8,.01,.616,602)
    b.effect(15.482,'explosionCrunch_000',-7.11,-.49,.531,7401)
    b.effect(15.621,'explosionCrunch_003',-11.42,.51,.444,6524)
    for i in range(9):
        b.effect(15.76+.323*i,'impactMetal_heavy_00'+str(i%4),-14.4-i,.459*math.sin(i*4),.413+.047*i,2740)
        b.effect(15.81+.317*i,'impactGlass_light_00'+str(i%3),-21.7-i,-.72+.16*i,.58,5830,186)
    store('Strike',b)
    b=Bus(51)
    music(b,0,129.,180.,.3,(1.421,2.81))
    env(b,0,129.,180.,[20,22,23,24],.85)
    b.wash(9.82,'thrusterFire_001',12.31,-18,.0,.44,1347,(2.14,.83))
    for i,t in enumerate([24.318,25.267,26.153,26.49,28.713,31.793]):
        b.effect(t,'lowFrequency_explosion_00'+str(i%2),-5.1-i*2,0,.721,482)
        b.effect(t+.054,'impactMining_00'+str(i%4),-8.-i*1.339,.43*math.cos(i*3.32),.439,2350)
        b.effect(t+.092,'impactGlass_heavy_00'+str(i%4),-11.-i*2,.13*math.sin(i*2.5),.31,3904)
    b.effect(43.55,'switch_005',-19,.27,.917,4173)
    b.wash(43.55,'computerNoise_002',7.16,-29,-.17,.41,3031)
    b.effect(48.21,'impactMetal_light_000',-21,-.147,.66,2871)
    store('Land',b)
if a.mode!='stems':cinema()
if a.cache:
    m=source/'sources.json';snapshot=json.loads(m.read_text('utf-8')) if m.is_file() else {}
    snapshot.update(sources);m.write_text(json.dumps(snapshot,indent=2,sort_keys=True)+'\n',encoding='utf-8')
