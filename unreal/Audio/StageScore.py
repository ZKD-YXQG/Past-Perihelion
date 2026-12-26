"""Prism playback edit. The orchestra, hall sound and phrasing are baked
into the new performances. This file only cuts, balances, fades and lays back
existing audio. All times below are seconds, independent of playback devices.
"""
from PrismStage import cut, fade, grade, normalize, dissolve, seam, width, samples, peak, value
from PrismStage import panin, np, METER, SR, db, write

def ride(x,points):
    """A clip-gain envelope in dB, identical for the left and right channel."""
    out=x.copy()
    for (a,u),(b,v) in zip(points,points[1:]):
        lo,hi=samples(a),min(len(out),samples(b))
        if hi>lo:
            out[lo:hi]*=np.power(10.,np.linspace(u*.05,v*.05,hi-lo,endpoint=False,dtype='f'))[:,None]
    return out

def performances(desk):
    def audio(stem,a,b):
        return cut(desk.source(stem),a,b)
    def bed(key,x,target=-20.3,span=3.071,extent=.962):
        y=seam(width(x,extent),span)
        y=normalize(y,target,-3.32)
        desk.deliver(key,y,True,True)
    def part(name,x,level,edges):
        desk.deliver(name,normalize(fade(width(x,.963),*edges),level,-3.18),False,True)
    # These pieces stand on their own. In particular the cold front is an
    # independent performance, not a phase-locked copy of calm weather.
    title=ride(audio('Asteria',1.2,42.391),[(0,6.),(9,6.),(19,1.),(25,-1.),(31,-1.4),(36,3.6),(42,5.1)])
    bed('P7_MusicOrbit',title,-19.6,3.74)
    bed('P7_MusicNavigation',audio('Asteria',44.79,87.343),-20.28,2.72)
    glass=dissolve(audio('Asteria',89.611,102.511),audio('Asteria',124.433,136.82),2.616)
    bed('P7_MusicGlass',glass,-21.57,2.41,.942)
    calm=dissolve(audio('FirstWatch',3.88,35.81),audio('FirstWatch',42.26,66.741),2.73)
    cold=dissolve(audio('FirstWatch',72.97,91.634),audio('FirstWatch',100.494,123.81),2.185)
    bed('P7_MusicSnow',calm,-19.82,4.2,.81)
    bed('P7_MusicCold',cold,-20.73,2.803,.842)
    bed('P7_MusicFail',audio('GroundContact',54.769,71.877),-22.47,2.12,.91)
    bed('P7_MusicHome',audio('BlueHour',31.347,80.954),-20.61,4.73)
    # The optional crew perspective retains its actual hatch trigger and
    # 12-second rearming rule. There is no wall-clock estimate of an exit.
    bed('BT_Cabin',audio('Kepler',32.08,60.611),-22.6,3.736)
    bed('BT_Hush',audio('FirstWatch',5.529,34.652),-24.6,2.77,.84)
    part('BT_EVA',audio('BlueHour',0.,82.31),-19.47,(.457,2.577))
    part('BT_Power',audio('Asteria',5.083,41.71),-21.12,(1.44,1.83))

def premix(desk):
    # Preserve the dynamic gaps before the first burn, at the point of lost
    # thrust and after the kinetic strike. The mix leaves those gaps for FX.
    profiles={
        'Kepler':[(0,10),(9,13),(19,11),(22.1,4),(24,-2.13),(27,-2.13),(33,9.08),(42,12),(57,12),(65,7),(68,4)],
        'Aegir':[(0,10),(6,11),(16,10),(24,7),(41,6),(50,4),(55,6),(58,7),(60,-.73),(77,-.73),(81,2.21),(86,3.)],
        'GroundContact':[(0,-.473),(14,-.473),(18,0),(23,7),(27,8),(32,-.1),(44,-1.91),(49,0),(54,6.8),(63,8),(73,7)],
        'BlueHour':[(0,0),(21,0),(26,2.),(31,4.1),(44,4.1),(48,-.31),(65,-.31),(72,3.27),(82.31,3.27)]}
    output={}
    for key,knots in profiles.items():
        score=ride(cut(desk.source(key),0,knots[-1][0]),knots)
        output[key]=normalize(fade(score,.207,1.513),-20.5,-3.81)
    return output

def reels(desk):
    records=premix(desk)
    suite=dissolve(records['Kepler'],records['Aegir'],2.8)
    # The long pause for the breaching engine belongs to the film. In the
    # listening copy retain only the shorter orchestral rest, between releases.
    landing=records['GroundContact']
    performance=dissolve(cut(landing,0,18.347),cut(landing,21.412),.174)
    suite=dissolve(suite,performance,1.031)
    suite=dissolve(suite,records['BlueHour'],2.24)
    assert len(suite)==300*SR
    suite=normalize(suite,-18.04,-2.28)
    write(desk.path/'Prism-Suite.wav',suite)
    desk.mp3('Prism-Suite')
    print('SUITE',len(suite)/SR,'s LUFS',round(METER.integrated_loudness(suite),2),'peak',round(value(peak(suite)),2),flush=True)
    del suite
    from StageFlight import theatre
    theatre(desk,records)
