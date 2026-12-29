"""Picture-locked effects and music edit of the six interactive reels.

All inputs are lossless Sound recordings. The exterior track represents hull
conduction and instrument monitoring from the primary's point of view.
There is no implied microphone in a vacuum.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from PassagePlan import REQUEST,SAFE,START,GO,PARK
from Watchdog import RESUME,ONLINE
# The archived six-reel dry mix predates the impact comparator. KeplerMix
# binds the playable edit to the current Watchdog.RESUME independently.
DRY_RESUME=5.+8./60.
from Descent import GROUND_CUT
from PrismStage import cut, fade, grade, normalize, balance, samples, peak, value
from PrismStage import panin, np, METER, SR, db, write, json

class Stage:
    def __init__(self,desk,label,record,a,b):
        self.desk=desk
        self.label=label
        self.duration=b-a
        if record is None:
            self.music=np.zeros((samples(self.duration),2),dtype='f')
        else:
            self.music=normalize(fade(cut(record,a,b),.447,.838),-21.81,-4.37)
        self.rooms=np.zeros_like(self.music)
        self.fx=np.zeros_like(self.music)
        self.events=[]
    def put(self,t,source,a,b,gain,pan=0.,rate=1.,low=13100,hi=36,edges=(.011,.156),room=False,mark=''):
        x=self.desk.clip(source,a,b,rate,hi,low)
        assert t>=0 and t<self.duration
        x=x[:len(self.fx)-samples(t)]
        x=fade(x,*edges)
        if isinstance(pan,tuple):
            r=np.linspace(*pan,len(x),dtype='f')
            x*=np.sqrt(np.stack((1-r,1+r),axis=-1))
        elif pan:x=balance(x,pan)
        if room:x=normalize(x,gain,-11.16)
        else:x=grade(x,gain)
        panin(self.rooms if room else self.fx,x,t)
        self.events.append(dict(clip=source,src=[a,b],at=round(t,4),length=round(len(x)/SR,4),role=mark))
    def bed(self,t,a,b,target=-32.,rate=1.,low=4720,source='Airframe',pan=0.):
        self.put(t,source,a,b,target,pan,rate,low,39,(.64,1.11),True)
    def done(self,level=-19.36,legacy=False):
        mix=self.music+self.rooms+self.fx
        mix=normalize(fade(mix,.049,.213),level,-2.23)
        assert len(mix)==self.duration*SR
        if not legacy:write(self.desk.path/(self.label+'.wav'),mix)
        print('MIX',self.label,len(mix)/SR,'s',len(self.events),'events',
              'LUFS',round(METER.integrated_loudness(mix),2),'peak',round(value(peak(mix)),2),flush=True)
        return mix

def theatre(desk,records,legacy=False):
    # The archive has its own picture edit. Rebuild its historical cues in
    # memory, without replacing any of the six new timed reels.
    if not legacy:theatre(desk,records,True)
    reels={};events={}
    def finish(r,level=-19.36):
        reels[r.label]=r.done(level,legacy);events[r.label]=r.events

    # Crane brakes, robotic couplers and a short weld, the last relay seating
    # exactly as the bridge display emerges from black.
    s=Stage(desk,'Yard',records['Kepler'],0,21)
    s.bed(.0,38.42,48.98,-31.8,.777,1610)
    s.put(.741,'Dock',.485,3.831,-21.63,(-.64,.16),.806,6570)
    s.put(5.316,'Ballistics',.119,3.973,-18.2,(-.32,.31),1.115,3470,28)
    s.put(5.061,'Dock',6.578,9.111,-18.83,(.49,.097),.764,4721)
    s.put(6.611,'Dock',19.036,26.751,-19.4,(-.414,.228),1.1,5011)
    s.put(10.863,'Dock',13.243,15.847,-15.7,.156,.781,4280)
    s.put(12.,'Contacts',30.985,33.421,-14.91,(.061,-.21),.893,12321,76,mark='weld')
    s.put(14.226,'Contacts',27.99,29.37,-17.15,(-.19,.084),.893,10286,127)
    s.bed(15.844,13.601,18.922,-32.1,.981,6584)
    s.put(16.013,'Contacts',11.986,12.341,-19.36,.083,.731,6969,42,(.003,.041),mark='self-test')
    s.put(16.43,'Contacts',16.291,17.583,-22.1,-.23,1.026,6371)
    s.put(18.612,'Contacts',21.978,22.633,-19.483,.06,.69,5630)
    s.put(18.74,'Stress',9.213,11.583,-16.7,(.087,-.12),.812,1960,31,(.13,.38),mark='first light')
    finish(s)

    # Avoid a string of beeps for the sleeping crew. Locks have weight,
    # and the running air gradually retreats after each lamp goes out.
    s=Stage(desk,'Berth',records['Kepler'],21,68)
    s.put(.089,'Stress',.691,8.48,-9.62,(-.137,.26),.891,7341,32,(.06,.44),mark='ignition')
    s.put(1.967,'Dock',6.612,8.91,-15.41,.26,.647,3890)
    s.put(6.57,'Dock',36.26,40.797,-17.64,(-.41,.01),1.024,3180)
    s.bed(8.71,1.661,12.542,-32.01,.757,6420)
    s.bed(9.11,38.601,48.686,-34.84,.752,2548)
    if legacy:
        for j,(a,b) in enumerate([(12.21,12.601),(13.156,13.599),(14.178,14.601),(15.172,15.616),(16.164,16.642),(17.212,17.51)]):
            s.put(10.61+.68*j,'Treads',a,b,-22.8-1.31*j,-.22+.066*j,.91,5940,75,(.004,.04))
        s.put(16.329,'Dock',.499,3.911,-19.11,(.612,-.11),.87,3470)
    else:
        # The camera follows the brush carriage, not a walking observer.
        # Only use the recorded motor and brake tracks. Leave a clear gap
        # before the seal opens and let the scrub head drift out to port.
        s.put(9.04,'Airframe',27.82,34.593,-24.21,(-.341,-.013),.971,3522,87,(.373,.85),mark='cleaner approach')
        s.put(9+REQUEST,'Contacts',21.997,22.422,-24.54,-.36,1.042,6840,174,(.009,.166),mark='door request')
        s.put(9+SAFE,'Contacts',18.956,19.507,-19.8,.087,.846,4730,65,(.006,.098),mark='seal verified')
        s.put(9+START-.012,'Dock',.581,2.891,-18.74,(.432,-.297),1.021,4510,67,(.027,.291),mark='sliding leaves')
        s.put(9+GO,'Airframe',27.48,27.48+PARK-GO,-22.91,(.016,-.673),1.,3487,89,(.211,.97),mark='cleaner departure')
        s.put(9+PARK-.08,'Contacts',7.991,8.413,-29.18,-.683,.84,2910,122,(.017,.144))
    s.bed(20.93,86.984,96.613,-33.61,.714,6112)
    s.bed(24.32,13.379,24.242,-34.81,.871,3524)
    s.bed(33.991,75.099,85.816,-36.94,.809,5050)
    for i,(at,pan) in enumerate([(37.78,-.237),(41.59,.036),(45.4,.257)]):
        s.put(at-.83,'Contacts',21.991,22.628,-23.13+i*.64,pan,.712+.059*i,6511)
        s.put(at+.103,'Contacts',18.991,19.678,-25.67-i*.97,pan,.753+i*.09,3219,64,mark='berth '+str(65+i*4))
    s.put(37.399,'Icefield',71.301,72.827,-27.37,.187,.931,5730)
    s.put(42.973,'Icefield',74.789,77.11,-31.181,-.106,.931,4920)
    finish(s,-20.4)

    # The field turns the first three pebbles. The bridge counts only those
    # loads at its accelerometers. Handover needs a sustained dual condition.
    s=Stage(desk,'Approach',records['Aegir'],0,60)
    s.bed(4.631,38.551,48.818,-38.62,.621,640)
    s.bed(15.372,25.488,36.512,-34.49,.664,2061)
    s.put(27.63,'Dock',19.026,26.69,-21.135,(-.317,.114),1.007,3661)
    s.put(31.47,'Contacts',18.934,19.71,-21.,.174,.74,4731)
    for i,(when,level,speed) in enumerate([(33.39,-11.54,1.041),(35.08,-14.01,1.23),(36.31,-15.71,1.31)]):
        s.put(when-.049,'Stress',9.173,11.942,level,(.43,-.52),speed,6461-i*361,35,mark='deflection')
        if i==1:s.put(when-.025,'Ballistics',5.121,6.93,-17.14,(.481,-.32),1.046,6116)
        if i==2:s.put(when-.028,'Contacts',31.01,31.626,-24.77,(.31,-.19),.771,7234)
    s.bed(36.981,1.659,12.528,-34.4,.74,4247)
    s.bed(41.844,13.514,24.37,-32.3,1.024,5246)
    for j,t in enumerate([.34,2.79,5.38,7.43,9.91]):
        hit=37+t
        source,a,b=[('Ballistics',.128,3.327),('Ballistics',15.124,16.418),('Dock',13.26,14.674),
                    ('Ballistics',5.126,6.741),('Stress',62.294,63.921)][j]
        s.put(hit-.029,source,a,b,[-12.65,-10.711,-17.993,-13.84,-18.38][j],(-.361,.241),
              [1.183,.762,.882,.937,1.031][j],3371 if j<2 else 2517,29,mark='bridge impact '+str(j+1))
        if j==1:s.put(hit+.064,'Ballistics',.151,3.307,-14.85,.18,1.076,1010,30)
        if j==3:s.put(hit+.087,'Stress',62.375,64.631,-21.6,.196,.847,1691)
    s.put(39.933 if legacy else 37.+DRY_RESUME,'Contacts',7.999,8.306,-16.61,-.13,.683,7671,51,(.003,.043),mark='watchdog')
    s.put(42.18,'Dock',19.193,25.16,-21.2,(-.139,.193),1.19,3398)
    s.put(43.198,'Contacts',21.974,22.73,-22.47,.178,.662,5124)
    s.put(46.923 if legacy else 37.+ONLINE,'Dock',6.581,8.843,-21.373,.03,1.29,3980,46,mark='primary online')
    s.bed(50.84,86.988,96.317,-35.32,.937,4762)
    finish(s)

    # The shock front first reaches the power buses. Give it structural
    # weight through the monitor, followed by electrical faults and link loss.
    s=Stage(desk,'Front',records['Aegir'],60,86)
    s.bed(.14,38.51,47.074,-34.41,.729,731)
    s.put(6.624,'Stress',16.029,23.189,-9.733,(-.118,.124),.884,9331,27,(.27,.79),mark='surge')
    s.put(7.031,'Ballistics',26.137,29.346,-15.19,(.398,-.613),.832,7872)
    s.put(7.21,'Contacts',27.997,29.371,-15.36,.384,1.041,11173)
    s.put(9.118,'Dock',13.264,15.96,-14.71,(-.281,.347),.936,5661)
    s.bed(9.63,13.94,24.27,-32.41,.887,5131)
    s.put(10.514,'Contacts',31.004,33.402,-20.328,(-.48,.142),.89,5600)
    s.put(13.85,'Contacts',28.24,29.328,-21.18,.614,.681,6571)
    s.put(17.484,'Contacts',34.482,38.46,-19.547,.13,1.064,5630)
    s.put(21.34,'Stress',9.222,12.782,-12.637,(-.24,.456),.884,5634,39,mark='link break')
    s.put(21.57,'Icefield',48.522,50.242,-15.08,(.43,-.761),.771,7811)
    s.put(22.396,'Icefield',50.721,52.236,-16.87,(-.687,.62),.861,9136)
    s.put(23.453,'Icefield',52.899,54.16,-19.62,.214,.684,6232)
    finish(s,-18.73)

    # Seven independent contacts and one full breach. Align the first
    # transient, not the start of the original effects recording.
    s=Stage(desk,'Strike',records['GroundContact'],0,22)
    s.bed(.051,25.321,36.564,-35.126,.776,1722)
    for j,(t,g,p) in enumerate([(1.86,-15.3,.29),(3.98,-17.41,.21),(5.935,-12.87,.041),
                                  (6.37,-15.33,-.12),(7.58,-14.77,-.06),(9.91,-11.23,-.36),(10.348,-19.421,-.29)]):
        r=[1.19,1.1,.92,1.26,.86,.796,1.22][j]
        stem,start,stop=[('Ballistics',10.132,11.934),('Stress',62.32,63.349),('Ballistics',20.142,22.079),
                         ('Dock',13.284,14.378),('Ballistics',5.124,6.811),('Ballistics',10.145,12.147),
                         ('Icefield',52.881,54.142)][j]
        s.put(t-.017,stem,start,stop,g,(p,p-.314),r,7350-j*226,43,mark='gouge')
        if j in (0,3,6):s.put(t+.073,'Contacts',27.985,28.759,g-9.37,p-.278,r,9141,64)
        if j in (2,5):s.put(t+.119,'Ballistics',.187,2.361,g-6.41,(p,-.46),r,1493,31)
    s.put(11.265,'Dock',36.391,39.094,-24.137,(-.12,.133),.712,1231)
    hit=15.43
    s.put(hit-.04,'Ballistics',32.938,40.66,-6.12,(.081,-.157),1.164,8413,27,(.003,.711),mark='core strike')
    s.put(hit-.017,'Stress',31.016,36.164,-10.673,(.183,-.317),.888,9140,36,(.003,.746))
    s.put(hit+.794,'Ballistics',26.167,29.18,-15.274,(.37,-.41),1.031,9822)
    s.put(hit+.147,'Contacts',27.986,29.292,-13.96,(-.31,.395),1.078,14243)
    s.put(hit+.21,'Dock',13.25,15.932,-12.416,(-.13,-.742),.74,7191)
    s.put(hit+.722,'Icefield',56.163,60.496,-16.916,(.21,-.513),.883,7527)
    s.put(hit+1.042,'Contacts',30.971,33.395,-17.41,.381,.789,13714)
    s.put(hit+2.12,'Contacts',34.477,39.314,-13.23,(.237,-.069),1.204,5781,45,(.061,.731),mark='loss of thrust')
    s.put(hit+3.52,'Contacts',28.007,29.377,-19.816,-.413,.871,9126)
    finish(s,-18.54)

    # Standby circuit, hypersonic airflow, near-silence after the ground cut.
    s=Stage(desk,'Land',records['GroundContact'],22,73)
    s.bed(.233,38.22,48.974,-35.9,.918,1382)
    s.put(1.44,'Dock',36.327,39.017,-23.71,(-.423,.149),.671,1647)
    s.put(8.766,'Stress',40.054,49.137,-14.574,(-.241,.233),.733,6181,32,(1.374,1.674),mark='shock layer')
    s.bed(12.376,18.722,34.981,-31.19,1.166,3641,'Icefield')
    s.put(18.366,'Dock',36.321,41.162,-19.812,(-.171,.301),.817,3520)
    s.put(20.461,'Stress',41.16,45.741,-17.37,(.463,-.234),1.066,3730,38,(1.427,.621))
    touchdown=24.378 if legacy else 22.+GROUND_CUT
    s.put(touchdown-.028,'Stress',49.956,60.42,-6.28,(.274,-.364),1.076,9361,31,(.008,1.31),mark='shelf')
    s.put(touchdown+.133,'Icefield',79.023,85.381,-11.496,(-.317,.457),.942,7373)
    s.put(touchdown+.241,'Icefield',48.514,50.257,-15.58,(.371,-.612),.684,9381)
    s.put(touchdown+1.667,'Stress',62.309,66.498,-12.33,(.181,-.632),.841,5360)
    s.bed(31.836,1.157,17.583,-30.941,1.194,7090,'Icefield')
    s.put(35.622,'Icefield',38.237,44.947,-23.896,-.221,1.197,3647)
    s.bed(42.78,1.713,10.697,-35.71,.942,4886)
    s.put(43.583,'Contacts',11.99,12.39,-19.68,-.135,.763,8540,51,(.004,.084),mark='reserve latch')
    s.put(43.961,'Contacts',16.478,18.362,-23.79,(-.131,.116),.87,5510)
    s.put(46.553,'Dock',19.083,24.521,-24.11,(.182,-.117),1.12,3251)
    s.put(48.019,'Contacts',21.997,22.66,-25.37,.092,.73,4123)
    finish(s,-19.27)

    if not legacy:
        (desk.path/'exposures.json').write_text(json.dumps(events,indent=2)+'\n',encoding='utf8')
        return
    # The retired 180 s crew cut has no Kepler Yard or Prism inserts.
    # Keep its picture and timings. Only the soundtrack is changed.
    diary=np.concatenate([fade(cut(reels[key],a,b),.126,.23) for key,a,b in [
        ('Approach',0.,52.),('Berth',9.,44.),('Front',0.,20.),('Strike',0.,22.),('Land',0.,51.)]])
    assert len(diary)==180*SR
    write(desk.path/'Vigil.wav',diary)
