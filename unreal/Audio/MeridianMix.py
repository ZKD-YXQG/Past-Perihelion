"""Meridian. Rebuild the 286-second print and game stems without re-encoding a video frame.
The video player's one audio track carries sample-locked dialogue, ambience and FX.
The separately adjustable UE orchestra follows the first presented frame of each reel.
"""
# SPDX-License-Identifier: MIT
import argparse, json, os, sys, subprocess
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.ndimage import gaussian_filter1d, maximum_filter1d, uniform_filter1d
from KeplerMix import Screening, EDIT, DURATIONS, REEL_TRIM
from PrismStage import Desk, METER, SR, band, cut, db, fade, normalize, seam, peak, sha, value, width, write
from PrismReel import flatten
from OptionalCC import initial_off

HERE=Path(__file__).resolve().parent
UE=HERE.parent
NAME='Meridian-0.1.1'
def run(ff,*args):
    subprocess.run([str(ff),'-nostdin','-v','error','-xerror','-y',*map(str,args)],check=True)
def source(ff,name,duration):
    p=HERE/'Meridian'/(name+'.flac')
    data=subprocess.check_output([ff,'-nostdin','-v','error','-xerror','-i',str(p),'-f','s16le','-'])
    result=np.frombuffer(data,dtype='<i2').reshape(-1,2).astype('f')/32768.
    assert len(result)==SR*duration and np.isfinite(result).all()
    return result

def gain(x,knots):
    """One slow trim rides both channels. Interpolate the gain in dB."""
    axis,values=zip(*knots)
    for i in range(0,len(x),SR):
        seg=x[i:i+SR]
        t=(np.arange(len(seg))+i)/SR
        seg*=np.power(10.,np.interp(t,axis,values)*.05).astype('f')[:,None]
    return x
def protect(x,dbfs):
    envelope=maximum_filter1d(abs(x).max(1),size=int(.082*SR)+1)
    mask=np.minimum(1.,db(dbfs)/np.maximum(.000001,envelope))
    x*=uniform_filter1d(mask,size=int(.043*SR))[:,None]
    return x
def arrange(ff,studio):
    # Each continuation WAV starts at the next sample of the preceding one.
    # A single piece, on a clock that never resets at the interior shot cuts.
    takes=[source(ff,'Meridian'+str(i+1),s) for i,s in enumerate((114,64,108))]
    full=np.concatenate(takes)
    for join in (114,178):
        n=SR*join
        print('continuation',join,'delta',float(abs(full[n]-full[n-1]).max()))
        # Spread a small signed DC mismatch over the first 3 ms. Never slip sync.
        d=full[n-1]-full[n]
        full[n:n+144]+=d*(1-np.linspace(0.,1.,144,dtype='f'))[:,None]**2
    full=width(band(full,28,17900),1.025)
    # Preserve rubato and headroom. Lift only slowly across quiet measures.
    blocks=full.reshape(-1,SR//4,2)
    levels=10*np.log10(1.e-11+np.mean(blocks**2,axis=(1,2)))
    lift=np.clip((-31.-gaussian_filter1d(levels,6.))*.53,-5.2,6.8)
    gain(full,[(.125+.25*i,float(v)) for i,v in enumerate(gaussian_filter1d(lift,4.))])
    gain(full,[(0.,2.),(18.,2.),(24.,.8),(33.,1.2),(38.,2.1),(46.,1.2),(55.,.5),
        (60.,-2.6),(69.,.3),(89.,.3),(109.,.35),(128.,1.9),(148.,1.),(158.,-.6),
        (161.,-2.4),(164.,.5),(169.,2.),(174.,-1.6),(180.,1.8),(192.,-.3),(205.,1.),
        (219.,.84),(223.,-3.2),(229.,.55),(237.,1.1),(250.,-.4),(259.,-2.9),
        (266.,.7),(275.,.51),(281.,-1.9),(286.,-2.6)])
    # The master is never faded internally. The first and last handles are used only once.
    full=normalize(fade(full,.035,1.015),-23.4,-5.3)
    # Let the radiation alert pass through the dissonant brass without
    # muting its sustained note. The film and adjustable live stem agree.
    gain(full,[(186.91,0.),(188.52,-6.2),(191.08,-5.8),(192.55,0.)])
    write(studio/'Meridian.wav',full)
    return full

def fill(desk,full):
    # Dovetail the quiet end of each statement with the beginning. These loops
    # carry an arbitrarily long player inspection without guessing the edit time.
    for name,a,b,s,level in [('Watch',6.4,56.86,5.3,-21.1),('Dream',73.1,123.2,6.11,-21.8),
        ('Course',136.,166.,4.91,-21.6),('Drift',227.71,245.9,3.21,-22.1),
        ('Table',74.65,114.5,5.27,-23.4),('Flight',8.11,73.4,6.57,-21.1)]:
        desk.deliver('M11_'+name,normalize(seam(cut(full,a,b),s),level,-4.8),True,True)
    # One continuous performance across the planet, harbour and field cameras.
    coast=source(desk.ff,'Tideglass',166)
    desk.deliver('M11_Tideglass',normalize(seam(coast,9.1),-23.1,-5.4),True,True)
    shore=source(desk.ff,'Harbor',47)
    # The navigator's two replies. Keep the rain on the window distinct
    # from the marsh bird calls recorded from the survey launch.
    garden=source(desk.ff,'Dawn',58)
    window=normalize(band(cut(garden,18.9,31.9),68,14400),-21.4,-4.6)
    pool=normalize(band(cut(garden,7.7,20.7),152,15300),-21.6,-5.6)
    lagoon=normalize(band(cut(shore,3.2,16.2),36,13413),-28.7,-8.5)
    desk.deliver('M11_Rain',fade(window,.74,1.78),False,True)
    desk.deliver('M11_Marsh',fade(protect(pool+lagoon,-4.6),.69,1.56),False,True)
    for name,a,b,s,level,hp,lp in [('Surf',.69,20.45,2.2,-25.,69,14221),
               ('Truck',22.38,29.84,1.12,-22.,53,5742),('Fan',30.59,38.,1.31,-22.1,78,6400),
               ('Wake',39.27,46.87,.86,-22.5,50,11341)]:
        desk.deliver('M11_'+name,normalize(seam(band(cut(shore,a,b),hp,lp),s),level,-6.6),True,True)

def produce(ff,studio):
    desk=Desk(studio,ff)
    desk.fxout=UE/'Saved'/'MeridianSound'
    desk.fxout.mkdir(exist_ok=True,parents=True)
    music=arrange(ff,studio)
    fill(desk,music)
    effects=np.zeros_like(music)
    info={};events={};cursor=0
    # Restore the recorded physical cues. Do not double any of the old needle drops.
    for name,seconds in DURATIONS.items():
        stage=Screening(desk,name,None,0,seconds)
        EDIT[name](stage)
        n=seconds*SR
        fx=fade((stage.rooms+stage.fx)*db(REEL_TRIM[name]),.045,.16)
        fx=protect(fx,-5.08)
        events[name]=[k for k in stage.events if k.get('bus')!='score']
        effects[cursor:cursor+n]=fx
        write(studio/(name+'.wav'),fx)
        # Positive tail handles allow a prolonged load, a slow pause or a real
        # transition between the AI perception and the prerecorded cameras.
        # Ring -> front is a continuous camera cut with no player action.
        # Retain the entire front plus its tail here; its separate movement
        # is a random-access entry when loading or skipping into the event.
        tail=3.42+(DURATIONS['Front'] if name=='Approach' else 0)
        section=cut(music,cursor/SR,min(286.,cursor/SR+seconds+tail))
        if name=='Land':section=fade(section,.015,.3)
        else:section=fade(section,.015,.55)
        desk.deliver('M11_'+name,section,False,True)
        info[name]=dict(seconds=seconds,at=cursor/SR,fx=sha(studio/(name+'.wav')),
            tail=round(len(section)/SR-seconds,3))
        cursor+=n
    assert cursor==286*SR
    complete=protect(music+effects,-3.65)
    write(studio/'Prism.wav',complete)
    for name,x in info.items():
        window=slice(round(x['at']*SR),round((x['at']+x['seconds'])*SR))
        levels=[METER.integrated_loudness(y[window]) for y in (music,effects,complete)]
        x['lufs']=[round(v,3) for v in levels]
        print(name, x['lufs'], 'dBFS',round(value(peak(complete[window])),2))
    for path,content in [(studio/'ledger.json',info),(studio/'exposures.json',events),
                         (desk.fxout/'index.json',desk.prints)]:
        path.write_text(json.dumps(content,indent=2)+'\n','utf8')
    print('MERIDIAN_MIX',len(desk.prints),'stems',sum(len(x) for x in events.values()),'events')

def conform(ff,studio,delivery,install):
    movies=UE/'Content/Movies'
    listing=studio/'picture.ffconcat'
    metadata=studio/'chapters.ffmeta'
    bases=[0]
    names=['轨道总装 / Assembly','入眠 / Stasis','穿环 / The ring','失联 / The front','失推 / Breach','曙光 / Eos']
    ch=';FFMETADATA1\n'
    files='ffconcat version 1.0\n'
    for i,(name,seconds) in enumerate(DURATIONS.items()):
        path=movies/(name+'_HD.mp4')
        assert path.is_file() and "'" not in path.as_posix()
        files+=f"file '{path.as_posix()}'\nduration {seconds}.000\n"
        ch+=f'[CHAPTER]\nTIMEBASE=1/1000\nSTART={bases[-1]*1000}\nEND={(bases[-1]+seconds)*1000}\ntitle={names[i]}\n'
        bases.append(bases[-1]+seconds)
    listing.write_text(files,encoding='utf8');metadata.write_text(ch,encoding='utf8')
    def stamp(t):
        ms=round(1000*t)
        return '%02d:%02d:%02d,%03d'%(ms//3600000,ms//60000%60,ms//1000%60,ms%1000)
    web=[]
    for j,key in enumerate(('zh','en')):
        srt=delivery/(NAME+'.'+key+'.srt')
        lines=[]
        for n,(seg,a,b,_,zh,en) in enumerate(flatten(),1):
            lines+=[str(n),stamp(bases[seg]+a)+' --> '+stamp(bases[seg]+b),(zh,en)[j],'']
        srt.write_text('\n'.join(lines),encoding='utf8')
        web.extend(['-i',srt])
    def mux(file,src,wav,duration,master):
        opts=[*src,'-i',wav]
        if master:opts+=[*web,'-f','ffmetadata','-i',metadata]
        opts+=['-map','0:v:0','-map','1:a:0','-map_metadata','0' if master else '-1']
        if master:opts+=['-map','2:0','-map','3:0','-c:s','mov_text','-metadata:s:s:0','language=zho',
            '-metadata:s:s:1','language=eng','-disposition:s:0','0','-disposition:s:1','0','-map_chapters','4']
        else:opts+=['-map_chapters','-1']
        tmp=file.with_suffix('.part.mp4')
        run(ff,*opts,'-metadata','title=Past Perihelion / Meridian','-metadata','artist=ZKD-YXQG',
            '-c:v','copy','-c:a','aac','-b:a','320k' if master else '224k','-ar','48000','-ac','2',
            '-af',f'atrim=end_sample={duration*48000},asetpts=PTS-STARTPTS','-t',duration,
            '-movie_timescale','60000','-video_track_timescale','60000','-movflags','+faststart',tmp)
        if master:initial_off(tmp)
        tmp.replace(file)
    if install:
        for name,seconds in DURATIONS.items():
            path=movies/(name+'_HD.mp4')
            mux(path,['-i',path],studio/(name+'.wav'),seconds,False)
    mux(delivery/(NAME+'-HD60.mp4'),['-f','concat','-copyts','-auto_convert','0','-safe','0','-i',listing],studio/'Prism.wav',286,True)
    print('MERIDIAN_PRINT 17160')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('studio',type=Path)
    p.add_argument('delivery',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    p.add_argument('--install',action='store_true')
    p.add_argument('--mux-only',action='store_true')
    a=p.parse_args()
    for d in (a.studio,a.delivery):d.mkdir(exist_ok=True,parents=True)
    if not a.mux_only:produce(a.ffmpeg,a.studio)
    conform(a.ffmpeg,a.studio,a.delivery,a.install)
