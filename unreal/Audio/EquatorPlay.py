"""Blue Terminator, live-orchestra game arrangement. Pass the same VSCO work folder as Latitude.py."""
import Latitude as orchestra
from Latitude import audio,at,env,unit,filterband,sr,Tau,sections
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d,uniform_filter1d
import json,numpy as np
out=audio/'Snow';out.mkdir(exist_ok=True)
rng=np.random.default_rng(55203)
def save(k,x,level,peak=.775,loop=False):
    x=np.copy(x).astype('f')
    if loop:
        l=round(sr*1.3)
        angle=np.linspace(0,np.pi/2,l)[:,None]
        x[:l]=x[-l:]*np.cos(angle)+x[:l]*np.sin(angle)
        x=x[:-l]
    else:
        l=min(int(sr*.024),len(x)//11)
        x[:l]*=np.linspace(0.,1,l).reshape([-1]+[1]*(x.ndim-1))
        x[-l:]*=np.linspace(1.,0,l).reshape([-1]+[1]*(x.ndim-1))
    x*=level/np.std(x)
    q=abs(x).max(axis=1) if x.ndim==2 else abs(x)
    bound=uniform_filter1d(maximum_filter1d(q,2273).clip(min=peak),1649)
    x*=peak/bound.reshape([-1]+[1]*(x.ndim-1))
    print(k,round(len(x)/sr,2),float(abs(x).max()),float(np.std(x)),flush=True)
    wavfile.write(out/(k+'.wav'),sr,np.round(x*32766).astype(np.int16))
def fx():
    # Every short UI cue is friction, pressure or contact. No oscillating alarms.
    for i,(name,d,a,level) in enumerate([
      ('Tap',.099,.009,.036),('Accept',.26,.024,.049),('Caution',.46,.031,.079),
      ('Carrier',.68,.085,.057),('Scan',.88,.39,.056),('Revive',2.32,.61,.061),
      ('Lock',.69,.019,.095),('Seal',1.42,.42,.081),('Deploy',.84,.41,.086),
      ('Reactor',2.43,.91,.104),('Finder',1.16,.34,.074),('Fault',.82,.044,.117),
      ('BeaconPulse',.82,.12,.048)]):
        t=at(d)
        def noise(lo,hi):return unit(filterband(rng.normal(size=len(t)),lo,hi))
        x=(.52*noise(106,348)+.55*noise(496,1963)+.16*noise(2404,4457))*env(t,a,d-a)
        if i in (0,1,2,6,7,8,9,11):
            for w,g in [(a,.95),(d*.47,.65),(d*.51,.44)]:
                e=np.maximum(0,t-w)
                x+=g*(1-np.exp(-e/.0013))*np.exp(-e/(.009 if i==0 else .024))*(3.1*noise(88,361)+noise(441,3274))
        if i in (3,4,5,7,10,12):
            x+=noise(874,3327)*.23*env(t,a*.65,d*.42)
        if i in (2,6,7,8,9,11):
            x+=env(t,.032,d*.7)*(noise(36,129)+.41*np.sin(Tau*(t*44-4*np.sin(7*t))))
        if i==3:x*=.55+.45*unit(np.abs(noise(3,18)))
        save(name,x,level)
    t=at(9.3)
    x=unit(filterband(rng.standard_normal(len(t)),58,378))+.32*unit(filterband(rng.normal(size=len(t)),670,740))
    x*=.69+.17*np.sin(Tau*13.5*t)+.15*np.sin(Tau*31*t)
    x+=.52*np.sin(Tau*81*t+.47*np.sin(Tau*2.1*t))+.18*np.sin(Tau*167*t+.16*np.cos(19*t))
    save('Drive',np.stack([x,x],axis=1),.085,loop=True)
    # Close, dry spalls instead of pitched glass rings in Chaos collisions.
    for i in range(3):
        t=at(.82+.16*i);x=t*0
        for k in range(24):
            w=.013+.41*rng.uniform()**2
            u=np.maximum(t-w,0)
            v=unit(filterband(rng.normal(size=len(t)),rng.uniform(71,192),rng.uniform(260,2084)))
            x+=v*(1-np.exp(-u/.0024))*np.exp(-u/rng.uniform(.011,.16))*(1-.7*w)
        save('Shatter'+str(i),x,.093)
def scoring():
    music=json.loads((audio/'BlueTerminator/BlueTerminator.json').read_text('utf-8-sig'))
    parts=[[] for _ in sections]
    def note(j,t,d,m,w,art=''):
        parts[j].append([t,d,m,w,art])
    # The weight is in the divided strings, the solo line passes to the clarinet.
    for idx,track in enumerate(music['tracks']):
        for start,length,m,v in track['notes']:
            t=start/music['ppq'];d=length/music['ppq'];g=v/116
            if t<19 and idx in (1,2,18):continue
            if idx==0:note(12,t,min(2.9,d+.32),m if m>=51 else m+12,g*.26)
            if idx==1:note(4,t,d+.31,m,g*.24)
            if idx==2 and d>.51:note(2,t,d+.11,min(74,m),g*.16)
            if idx==3:note(6,t,d+.088,m,.48*g)
            if idx==4:note(0,t,d+.22,m,.58*g)
            if idx==5:note(1,t,d+.23,m,g*.83)
            if idx==6:note(2,t,d+.34,m,g*.62)
            if idx==7:note(4,t,d+.31,m,g*.39)
            if idx==8:note(3,t,d+.23,m,g*.57)
            if idx==9:
                note(10,t,d+.13,m-12,g*.55)
                note(9,t,d+.29,m,g*.67)
            if idx==10:note(8,t,d+.35,m,g*.81)
            if idx in (11,12):note(15,t,d+.28,m,g*.28)
            if idx==13:note(14,t,d+.33,m,g*.53)
            if idx==14:note(16,t,4.93,36,g*.94,'ff')
            if idx==15:note(17,t,d+.75,m,g*.53,'hit')
            if idx==19:note(11,t,d+.29,m,g*.42)
            if idx==20:note(13,t,d+.22,m,g*.38)
    # A shared four-note figure joins the new prologue to the older EVA theme.
    for t,r,m,b in [(0,26,45,52),(4,22,41,53),(8,24,43,52),(12,26,45,50),(16,26,45,52)]:
        for ch,h,g in [(0,r,.26),(1,m,.32),(2,b,.24),(3,b+12,.137),(15,b,.088)]:
            note(ch,t+.037,4.4,h,g,'arc')
    orchestra.score=parts;orchestra.n=sr*102
    mix=np.zeros((orchestra.n,2),'f')
    small=np.zeros_like(mix)
    for j in range(18):
        if not parts[j]:continue
        orchestra.rng=np.random.default_rng(712+j)
        orchestra.stem=np.zeros_like(mix);orchestra.concert(j);orchestra.space(j)
        mix+=orchestra.stem
        if j in (0,1,2,3,4,8,11,12,13,14,15):small+=orchestra.stem
    eva=mix[round(19.82*sr):].copy()
    eva[-sr*5:]*=np.linspace(1,0,sr*5)[:,None]
    save('BT_EVA',eva,.104)
    p=small[64*sr:96*sr].copy()
    p[:sr*2]*=np.linspace(0,1,sr*2)[:,None];p[-sr*5:]*=np.linspace(1,0,sr*5)[:,None]
    save('BT_Power',p,.073)
    def cycle(takes,seconds):
        L=round((seconds+1.3)*sr);bus=np.zeros((L,2),'f')
        for when,diff,rate,level in takes:
            t=at(17.3)
            for ch in (0,1):
                y=np.interp(t*rate*sr,np.arange(19*sr),diff[:19*sr,ch])
                y*=env(t,1.05,1.6)*level
                start=int(sr*when);k=min(L-start,len(y))
                bus[start:start+k,ch]+=y[:k]
        return bus
    save('BT_Cabin',cycle([(0,mix,1,.86),(16,small,.999,.63),(32,mix,1.,.78)],48),.061,loop=True)
    cloud=filterband(small,46,778)
    save('BT_Hush',cycle([(0,cloud,1,.64),(16,cloud,1,.54),(32,cloud,1,.66)],48),.034,loop=True)
if __name__=='__main__':fx();scoring()
