"""Editorial decisions for the lossless effects sessions used for gameplay.
All events reference time ranges in recorded Sound takes. Samples outside
an event stay out of the edit. Runtime movement and weather drive the layers.
"""
from PrismStage import fade, grade, normalize, seam, samples, width, np, panin

def surfaces(desk):
    # Cut each foot from a separate landing. No pitch-quantised chirps, no
    # second click on hover and no identical transient on alternative feet.
    def cue(key,stem,start,end,peak=-7.7,rate=1.,hp=46,lp=10890,edges=(.006,.081),stereo=False):
        x=desk.clip(stem,start,end,rate,hp,lp)
        x=grade(fade(x,*edges),peak)
        desk.deliver(key,x,False,stereo)
    # Localised emitters are mono. Only unpositioned beds and transport are stereo.
    def bed(key,stem,start,end,level=-24.5,rate=1.,hp=37,lp=10400,overlap=.893,stereo=False,wide=1.):
        x=desk.clip(stem,start,end,rate,hp,lp)
        x=seam(width(x,wide),overlap)
        desk.deliver(key,normalize(x,level,-5.1),True,stereo)
    def composite(key,duration,takes,peak=-7.7,stereo=False):
        x=np.zeros((samples(duration),2),dtype='f')
        for tm,name,a,b,rate,hp,lp,db,pan in takes:
            part=fade(desk.clip(name,a,b,rate,hp,lp),.006,.084)
            panin(x,grade(part,db),tm,0,pan)
        desk.deliver(key,grade(fade(x,.004,.127),peak),False,stereo)

    for label,rows,db,lo in [
        ('Powder',[(1.432,2.02),(2.674,3.319),(3.94,4.614),(5.218,5.812),(6.392,7.03),(7.707,8.252)],-8.2,7720),
        ('Sole',[(12.18,12.6),(13.124,13.599),(14.16,14.601),(15.131,15.624),(16.143,16.609),(17.17,17.571)],-10.1,6770),
        ('Grate',[(24.25,24.696),(25.16,25.686),(26.113,26.73),(27.094,27.601),(29.032,29.411),(30.882,31.312)],-10.6,6280),
        ('Crust',[(35.964,36.592),(36.965,37.432),(37.947,38.591)],-9.1,8380),
        ('Deck',[(19.108,19.574),(19.983,20.403),(21.072,21.488)],-9.7,7180)]:
        for i,(a,b) in enumerate(rows):
            cue(label+str(i),'Treads',a,b,db+(i%3-1)*.62,.956 if i%2 else 1.,56,lo,(.009,.103))

    # Different click lengths for the soft key, rotary crown, contacts and
    # under-voltage release. The press sound is kept under the music.
    for label,a,b,db,rate,low in [
        ('P7_Click',11.978,12.119,-12.46,1.11,6491),
        ('P7_Tick',9.975,10.171,-13.9,.817,4917),
        ('P7_Turn',7.945,8.297,-9.25,.86,7820),
        ('P7_Lock',18.927,19.694,-7.6,1.03,9180),
        ('P7_Scan',21.962,22.612,-9.3,1.22,6440),
        ('P7_Deny',24.963,25.54,-9.35,.77,3760),
        ('P7_Way',17.997,18.381,-9.72,1.131,6093),
        ('P7_Cut',34.421,36.986,-8.13,1.08,9680),
        ('Tap',11.964,12.307,-12.1,.96,6192),
        ('Accept',5.934,6.393,-9.6,.89,6480),
        ('Lock',18.035,18.527,-9.1,.77,6530),
        ('Seal',16.436,18.443,-8.3,.836,7220),
        ('Bypass',9.948,10.247,-9.4,.94,6200),
        ('Fault',27.962,29.42,-9.16,.894,8700),
        ('Caution',18.905,19.691,-11.,.618,3790),
        ('Scan',21.963,22.71,-9.18,.758,6080),
        ('Jammed',24.914,25.685,-8.73,.896,7240),
        ('BeaconPulse',3.955,4.477,-9.43,.66,3961),
        ('Carrier',13.987,15.117,-10.11,.773,5390),
        ('VentBurst',27.981,29.21,-10.52,.736,8450)]:
        cue(label,'Contacts',a,b,db,rate,69,low,(.003,.061))

    for label,stem,a,b,db,rate,lo in [
        ('P7_Pulse','Stress',9.229,10.751,-9.01,1.09,6750),
        ('P7_Storm','Icefield',79.032,83.681,-9.11,1.04,6920),
        ('Deploy','Dock',.452,3.88,-8.3,1.07,8110),
        ('Reactor','Stress',.694,6.674,-8.43,.884,6230),
        ('Breach','Stress',31.001,35.701,-7.73,.976,9700),
        ('Descent','Stress',40.013,46.71,-9.18,1.01,6160),
        ('Strike','Stress',62.266,65.779,-7.88,1.27,7873),
        ('Skid','Stress',54.21,57.681,-10.1,1.09,6370),
        ('Plunge','Icefield',79.02,83.844,-7.92,.913,6940),
        ('IceStress','Icefield',38.217,43.114,-10.04,.926,7110),
        ('Shatter0','Icefield',48.491,50.361,-9.19,1.,9010),
        ('Shatter1','Icefield',50.683,52.405,-8.79,1.,9180),
        ('Shatter2','Icefield',52.861,54.13,-9.42,1.,9480),
        ('Ground','Icefield',56.066,57.791,-9.14,.74,6620),
        ('BeamCreak','Dock',36.22,41.847,-9.7,.88,5290),
        ('Finder','Airframe',77.396,78.574,-6.84,1.034,7540),
        ('Breath','Icefield',74.805,77.137,-10.7,.947,5190)]:
        cue(label,stem,a,b,db,rate,34,lo,(.016,.146))
    composite('P7_Alert',.827,[
        (0,'Contacts',7.95,8.27,.73,54,4230,-12.,0),
        (.124,'Dock',13.264,13.831,.967,48,3050,-7.2,0)],-9.61)
    composite('P7_Thrust',2.43,[
        (0,'Dock',19.001,21.268,1.123,54,7190,-10.1,.13),
        (.013,'Stress',.76,2.891,1.152,33,5160,-8.,-.14)],-8.47,True)
    composite('P7_Link',1.427,[
        (0,'Contacts',11.947,12.279,.843,64,6120,-8.,-.11),
        (.071,'Dock',6.593,7.741,.954,34,6690,-7.,.095),
        (.253,'Contacts',27.968,29.294,1.21,119,8400,-17.7,0)],-8.64,True)
    composite('P7_Awake',2.221,[
        (0,'Contacts',1.946,2.439,.81,52,6511,-9.1,0),
        (.154,'Contacts',21.945,22.733,.64,77,7850,-10.6,-.132),
        (.286,'Icefield',71.252,72.94,.971,49,7100,-8.,.137)],-9.81,True)
    composite('Revive',3.163,[
        (0,'Dock',6.602,8.919,.956,49,7600,-8.36,.17),
        (.733,'Icefield',74.796,77.21,1.04,85,7180,-10.03,-.082)],-8.642,True)

    # Loop edits use surviving time from a single take. Avoid machines with
    # a harmonic whine in the wind and a repeating lurch in the tread motors.
    bed('Ventilation','Airframe',1.407,12.419,-24.,.926,52,8120,1.365,True)
    bed('Spindrift','Icefield',18.283,36.661,-22.2,.883,47,9210,2.176,True,1.117)
    bed('Drive','Airframe',55.263,62.078,-22.8,1.013,37,6410,.764)
    bed('Fan','Dock',19.284,26.363,-24.91,.81,44,3670,1.361)
    bed('Aeolian','Icefield',1.334,17.346,-24.3,.882,51,7340,1.634)
    bed('Induction','Airframe',14.298,23.997,-23.82,.846,58,4190,1.671)
    bed('KeelResonance','Airframe',38.693,48.826,-23.1,.796,33,4270,1.21)
    bed('Leak','Airframe',75.663,85.287,-24.2,.982,75,8680,1.671)
    bed('P7_Outside','Icefield',20.35,36.412,-23.8,.962,54,8880,2.31,True,1.06)
    bed('P7_Mind','Airframe',86.983,96.548,-25.2,.914,61,5890,1.774,True,.944)
    bed('P7_Load','Airframe',13.681,24.37,-28.5,.711,39,2680,2.31,True,.931)
    bed('P7_Drive','Airframe',27.306,36.396,-22.9,.899,34,5560,1.134,True)
    print('SFX',len(desk.prints),'new takes edited for game',flush=True)
