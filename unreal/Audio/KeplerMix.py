"""Picture edit of the six Kepler Yard films using the archived Sound recordings."""

import argparse
import json
from pathlib import Path

from StageFlight import Stage, GO, GROUND_CUT, ONLINE, PARK, REQUEST, RESUME, SAFE, START
from PrismStage import Desk, METER, SR, band, cut, db, fade, grade, panin, peak, sha, value, width, write
from StageScore import ride

import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from PrismReel import segments, times, conform
from WakeClock import ACQUIRE, BUS, STRIKE, INCOMING
SHEET=dict(segments)
DURATIONS=dict(zip(SHEET,times))

class Screening(Stage):
    # Sync onset to the new picture. Keep the original pitch, natural decay
    # and stereo travel of each recorded event, including all six replies.
    def locate(self,t):
        if self.label=='Yard':return t+DURATIONS['Yard']-34.
        return conform(SHEET[self.label],t)

    def put(self,t,*args,**kw):
        return super().put(self.locate(t),*args,**kw)

    def ride(self,track,knots):
        return ride(track,[(self.locate(t) if t else 0.,v) for t,v in knots])

# Fixed mastering trims preserve level differences between quiet observation
# and structural events without riding near-silent passages upward.
REEL_TRIM = {'Yard': 5.0, 'Berth': 2.5, 'Approach': 3.25, 'Front': 0., 'Strike': -3.5, 'Land': .5}
YARD_CONTACTS = (8.90, 10.30, 10.80)
YARD_DIAGNOSTICS = (16.30, 17.30, 19.60, 21.60)
YARD_RETURNS = (23.05, 23.72, 24.43, 25.18, 25.95, 26.68)
# The ECG trace is visible from 43 s. It rises above standby about 2.15 s
# into the shot. Use the prominent QRS beats after that rise.
ECG_PEAKS = (45.635, 46.671, 47.913, 48.949, 50.191)


def score(stage, at, source, a, b, level, *, edges, bandwidth, stereo=.8, role):
    at=stage.locate(at)
    clip = cut(stage.desk.source(source), a, b)
    clip = width(band(clip, *bandwidth), stereo)
    clip = grade(clip, level)
    fade(clip, *edges)
    panin(stage.music, clip, at)
    stage.events.append({
        'clip': source, 'src': [a, b], 'at': at, 'length': round(len(clip) / SR, 4),
        'role': role, 'bus': 'score',
    })


def yard(s):
    # Keel of Light was performed to the 36 s works cut and the following
    # four-second weld. Keep the natural tail, let the seat clicks through
    # and make room for a drastic change of scale in the pressure vestibule.
    score(s,34.-DURATIONS["Yard"],'KeelOfLight',0.,40.,-10.32,edges=(.093,1.07),
          bandwidth=(29,15500),stereo=1.038,role='Keel of Light')
    s.music=ride(s.music,[(0.,-1.),(2.,0.),(5.84,-1.),(6.41,-2.7),(7.33,-.65),
                          (12.24,.47),(15.,-.91),(16.6,.12),(18.35,-.61),(18.72,-3.26),
                          (20.85,-3.06),(21.66,-7.23),(23.71,-7.12),(25.17,-.4),(27.3,.65),
                          (31.61,0.),(34.65,1.11),(36.56,-.14),(39.93,-5.2),(40.,-6.)])
    # Vacuum exteriors heard through the tool mounts. Brakes travel with the
    # crane, transients land on the actual mechanical stops.
    for t,a,b,pan,rate in [(0.,38.42,48.98,-.16,.89),(9.26,13.41,24.83,.16,.921),
                           (19.42,1.661,12.54,.04,.879),(29.18,38.26,48.61,-.08,1.061)]:
        Stage.put(s,t,'Airframe',a,b,-36.4,pan,rate,1640,39,(.76,1.32),True)
    for k,(t,pan,rate) in enumerate([(0.,-.33,.91),(3.57,.51,1.11),(9.54,-.23,.942),
                                      (15.57,-.31,1.18),(24.53,.36,.95),(27.51,-.49,1.14),(31.19,.23,1.21)]):
        a=(19.09,22.44,15.73)[k%3]
        Stage.put(s,t,'Dock',a,a+4.18,-26.4,(pan,-pan),rate,2270,39,(.32,.92),mark='guide rails')
    for t,level,p in [(.13,-23.,-.41),(6.081,-20.4,-.1),(14.991,-22.6,.07),(30.42,-26.,.34)]:
        duration=2.81 if t<1 else .593
        Stage.put(s,t,'Contacts',30.921,30.921+duration,level,(p,-p),1.017,5123,121,(.052,.105),mark='arc pickup')
    for k,t in enumerate((6.119,7.19,7.839,8.153,8.427,8.837)):
        Stage.put(s,t-.011,'Dock',13.326,14.16,-18.7-(k%3)*1.51,
                  (-.43,.03,.39,-.04,.47,-.41)[k],(.71,.84,1.06,.93,.85,1.17)[k],
                  2030,41,(.006,.37),mark='socket draw')
    for k,t in enumerate((11.97,12.731,13.186,14.993,15.49,17.856,18.315)):
        Stage.put(s,t-.013,'Stress',9.33,10.49,-20.7+(k%3)*.89,(-.45+.131*k,.04),
                  (.847,.772,1.13)[k%3],1430,40,(.006,.43),mark='deck contact')
    for t,clip,first,last,gain,rate,pan,lp,role in [
        (18.894,'Airframe',89.08,90.39,-22.73,1.06,(-.62,.07),2630,'pipe mate actuator'),
        (20.040,'Dock',6.76,7.23,-18.5,.986,.04,2440,'pipe mate face seal'),
        (20.132,'Contacts',27.99,28.78,-23.2,1.12,(.27,-.28),3040,'pipe mate collar'),
        (20.916,'Contacts',11.99,12.34,-17.3,.791,.17,2450,'pipe mate locked'),
        (22.26,'Contacts',18.99,19.32,-23.1,1.03,.08,2620,'aisle door interlock'),
        (22.63,'Dock',.581,2.201,-22.3,1.25,(.01,-.34),3390,'aisle door slide'),
        (23.87,'Contacts',16.812,17.41,-20.1,.77,-.25,2840,'aisle door end stop')]:
        Stage.put(s,t,clip,first,last,gain,pan,rate,lp,57,(.012,.138),mark=role)
    for t,pan,level in [(29.916,.46,-18.43),(30.492,-.26,-17.61),(30.983,.13,-19.4),(33.345,-.12,-20.4)]:
        Stage.put(s,t-.014,'Stress',9.33,10.49,level,(pan,0.),.84+pan*.16,1950,35,
                  (.011,.38),mark='carrier lock')
    # Electronic-beam welding heard as pickup and chassis buzz.
    s.put(12.02, 'Airframe', 14.69, 18.59, -26.6, (-.1, .1), .99, 3130, 168,
          (.30, .67), mark='welding pickup')
    s.put(12.00, 'Contacts', 30.985, 33.421, -20.4, (.10, -.11), .893, 4080, 137,
          (.065, .18), mark='weld')
    s.put(14.226, 'Contacts', 27.99, 29.37, -23.2, (-.19, .08), .893, 3200, 132,
          (.025, .18), mark='weld finishes')

    s.bed(15.93, 13.601, 18.920, -33.8, .89, 2950)
    for t, source, a, b, level, pan, low, role in [
        (YARD_DIAGNOSTICS[0], 'Contacts', 11.99, 12.34, -19.4, -.16, 2490, 'self-test relay'),
        (YARD_DIAGNOSTICS[1], 'Contacts', 16.812, 17.41, -24.5, .18, 2930, 'self-test exchange'),
        (YARD_DIAGNOSTICS[2], 'Dock', 6.76, 7.44, -23.5, (.11, 0.), 2250, 'self-test synchronize'),
        (YARD_DIAGNOSTICS[3], 'Contacts', 18.99, 19.42, -20.5, .04, 2290, 'self-test electrical pass'),
    ]:
        s.put(t, source, a, b, level, pan, 1., low, 72, (.004, .126), mark=role)

    # The white space is spatialized relay conduction. Each directional return
    # collapses toward the core. Use soft transients with distinct textures.
    s.bed(22.01, 88.375, 96.48, -35.3, 1.15, 2370)
    returns = [
        ('Dock', 19.091, .57, -.67, 1340, -24.8),
        ('Airframe', 16.30, .59, .64, 1270, -24.3),
        ('Contacts', 16.812, .38, -.44, 1510, -24.5),
        ('Dock', 19.772, .57, .45, 1520, -24.1),
        ('Airframe', 88.91, .53, -.23, 1660, -24.0),
        ('Dock', 6.764, .56, .23, 1690, -23.7),
    ]
    for number, (t, (stem, start, length, azimuth, low, level)) in enumerate(zip(YARD_RETURNS, returns), 1):
        s.put(t, stem, start, start + length, level, (azimuth, 0.), 1., low, 94,
              (.061, .31), mark=f'beam return {number}')
    s.put(27.50, 'Dock', 6.76, 7.98, -21.7, (-.11, .04), .92, 1640, 53,
          (.037, .41), mark='core online')
    s.bed(28.91, 1.65, 7.51, -34., 1.12, 4340)
    s.put(29.30, 'Airframe', 89.08, 92.05, -25.4, (-.27, .19), .99, 1850, 59,
          (.44, .66), mark='projector rises')
    score(s, 29.30, 'BlueHour', 32.0, 36.7, -16.8, edges=(2.6, .84),
          bandwidth=(118, 2820), stereo=.84, role='first sight of Earth')


def berth(s):
    # The ignition is engine pickup from the truss. The camera enters a smaller
    # room at 9 s. The trolley and the door then carry the scene.
    s.put(.08, 'Stress', .691, 8.48, -12.0, (-.15, .18), .90, 3910, 32,
          (.12, .87), mark='ignition')
    s.put(1.967, 'Dock', 6.612, 8.91, -20.3, .21, .647, 1900)
    s.put(6.57, 'Dock', 36.26, 40.797, -21.2, (-.34, .01), 1.024, 2080, 45,
          (.047, 1.87), mark='truss releases')
    s.bed(8.75, 1.661, 12.54, -31.6, .69, 4020)
    s.bed(9.30, 38.60, 48.69, -37., .75, 938)
    s.put(9.04, 'Airframe', 27.82, 34.593, -23.7, (-.341, -.013), .971, 2430, 87,
          (.373, .85), mark='cleaner approach')
    s.put(9+REQUEST, 'Contacts', 21.997, 22.422, -24.6, -.36, 1.042, 2370, 174,
          (.009, .166), mark='door request')
    s.put(9+SAFE, 'Contacts', 18.956, 19.507, -20.0, .087, .846, 2180, 65,
          (.006, .098), mark='seal verified')
    s.put(9+START-.012, 'Dock', .581, 2.891, -19.4, (.432, -.297), 1.021, 3290, 67,
          (.027, .291), mark='sliding leaves')
    s.put(9+GO, 'Airframe', 27.48, 27.48 + PARK-GO, -23.5, (.016, -.673), 1., 2480, 89,
          (.211, .97), mark='cleaner departure')
    s.put(9+PARK-.08, 'Contacts', 7.991, 8.413, -29.2, -.60, .84, 1890, 122)
    s.bed(17.81, 2.21, 13.54, -37.9, .64, 2200)
    s.bed(21.74, 86.984, 96.613, -36.4, .76, 3020)
    s.bed(27.31, 13.379, 24.242, -35.5, .70, 2260)
    s.bed(36.00, 75.099, 84.15, -38.2, .82, 3670)
    for i, (at, pan) in enumerate([(37.883, -.237), (41.693, .036), (45.503, .257)]):
        s.put(at, 'Contacts', 18.991, 19.678, -26.2-i*.8, pan, .753+i*.09, 1970, 64,
              (.015, .16), mark=f'berth {65+i*4}')
    s.put(37.399, 'Icefield', 71.301, 72.827, -30.4, .187, .931, 2570)
    score(s, 27.2, 'FirstWatch', 4.0, 16.5, -24.0, edges=(3.40, 4.72),
          bandwidth=(81, 1850), stereo=.68, role='crew settling')


def approach(s):
    s.bed(.02, 38.551, 48.818, -34.6, .71, 1070)
    s.bed(8.35, 13.41, 24.83, -38.5, 1.07, 1300)
    s.bed(13.41, 25.488, 36.512, -33., .66, 1900)
    score(s, 3.82, 'Aegir', 3.82, 24.12, -21.5, edges=(3.90, 6.92),
          bandwidth=(90, 2910), stereo=.8, role='the destination')
    s.put(27.63, 'Dock', 19.026, 26.69, -23., (-.317, .114), 1.007, 2100, 49,
          (.34, .84), mark='deflectors arm')
    s.put(31.47, 'Contacts', 18.934, 19.71, -24., .174, .74, 2480)
    for i, (t, level, speed) in enumerate([(33.39, -15.4, 1.08), (35.08, -16.9, 1.26), (36.31, -18.1, 1.33)]):
        s.put(t-.035, 'Stress', 9.318, 10.72, level, (.43, -.52), speed, 2550-i*250, 35,
              (.017, .29), mark='deflection')
    s.bed(36.98, 1.659, 12.528, -34.0, .74, 3650)
    s.bed(44.12, 13.514, 24.37, -35.1, .86, 2710)
    for i, (at, stem, a, b, level, rate) in enumerate([
        (37.34, 'Ballistics', .128, 2.01, -12.7, 1.18),
        (39.79, 'Ballistics', 15.124, 16.418, -9.8, .763),
        (42.38, 'Dock', 13.274, 14.38, -17., .882),
        (44.43, 'Ballistics', 5.126, 6.741, -12.7, .937),
        (54.91, 'Stress', 62.294, 63.921, -16.4, 1.031),
    ], 1):
        s.put(at-.027, stem, a, b, level, (-.36, .18), rate, 2660, 32, (.005, .24),
              mark=f'bridge impact {i}')
    s.put(37+RESUME, 'Contacts', 7.999, 8.306, -18.5, -.13, .683, 2850, 51,
          (.004, .043), mark='watchdog')
    s.put(45+ONLINE, 'Dock', 6.68, 8.15, -19.2, .04, 1.10, 2070, 46,
          (.013, .34), mark='primary online')
    # The diagnostic copy is still asleep. One address traverses the room
    # from screen left, energises its receiver and fans out along six links.
    s.put(37+5.414, 'Reserve', 20.972, 23.47, -15.9, -.031, 1., 10900, 76, (.016,.087),mark='load trip')
    s.put(45+INCOMING, 'TraceSignals', .094, 2.48, -20.2, (-.762,.02), 1., 7200, 53, (.58,.114),mark='incoming pulse')
    s.put(45+STRIKE-.014, 'Contacts', 16.294, 17.15, -18.24, -.03, .776, 3210, 44,(.009,.41),mark='aperture')
    s.put(45+ACQUIRE-.02, 'Dock', 13.285, 15.832, -17.69, (-.017,.14), .683, 2690, 31, (.038,.98),mark='prism ignition')
    s.put(45+ACQUIRE+.22, 'Reserve', 24.47, 27.13, -16.51, .033, 1., 10900, 71,(.009,.143),mark='pulse accepted')
    for i,delay in enumerate(BUS):
        s.put(45+delay, 'TraceSignals', 9.56, 10.42, -28.2, (.531, -.48) if i%2 else (-.36,.61), .727+.037*i,
              2740, 39, (.032,.31), mark='corridor open')
    s.bed(50.84, 86.988, 96.317, -33.9, .937, 2860)
    score(s, 45.27, 'Asteria', 91.1, 99.62, -22.9, edges=(2.0, 1.76),
          bandwidth=(105, 2020), stereo=.9, role='authority transferred')


def front(s):
    # A single English status call, followed by unstable radio noise as the
    # reference clock falls out of step. Times are local to the edited reel.
    Stage.put(s,10.789,'Perception',9.64,12.11,-10.6,-.045,1.,9410,82,(.026,.114),mark='radiation warning')
    for t,dx,rate,gain,pan in [(11.31,5.02,.84,-32.,-.34),(15.5,4.71,.94,-29.,.31),
                               (19.28,5.84,.88,-25.8,-.04),(22.9,4.76,.96,-21.9,.12)]:
        Stage.put(s,t,'TraceSignals',dx,9.42,gain,(pan,-pan),rate,5840,162,(.43,.29),mark='receiver drift')

    # No score at the flash. The radiation front is heard when the bus surges.
    s.bed(.09, 38.51, 46.08, -36.6, 1.04, 890)
    s.put(6.624, 'Stress', 16.029, 23.189, -8.9, (-.118, .124), .884, 5150, 27,
          (.17, 1.22), mark='surge')
    s.put(7.031, 'Ballistics', 26.137, 29.346, -17.7, (.398, -.49), .94, 4260)
    s.put(7.21, 'Contacts', 28.00, 29.16, -21.5, .35, 1.04, 3560)
    s.put(9.118, 'Dock', 13.264, 15.03, -17.6, (-.281, .25), .936, 2830)
    s.bed(9.63, 13.94, 24.27, -34.1, .887, 2810)
    s.put(10.514, 'Contacts', 31.004, 32.38, -22.2, (-.48, .142), .89, 3810)
    s.put(13.85, 'Contacts', 28.24, 29.22, -24.4, .48, .681, 3060)
    s.put(17.484, 'Contacts', 34.482, 38.46, -18.7, .13, 1.064, 3590,
          edges=(.031, .48), mark='reference lost')
    s.put(21.34, 'Stress', 9.222, 10.141, -15.9, (-.24, .34), .88, 2780, 39,
          (.014, .23), mark='link break')
    s.put(21.58, 'Icefield', 48.522, 50.242, -19.6, (.39, -.49), .80, 3340)
    s.put(22.41, 'Icefield', 50.721, 52.236, -23.5, (-.53, .33), .90, 3100)
    s.put(23.45, 'Icefield', 52.899, 54.04, -26.3, .19, .79, 2640)
    s.rooms = s.ride(s.rooms, [(0., 0.), (19.05, 0.), (20., -5.), (21.34, -26.), (26., -35.)])


def strike(s):
    s.bed(.04, 25.321, 36.56, -33.0, .776, 1410)
    for i, (at, stem, a, b, level, rate, pan) in enumerate([
        (1.86, 'Ballistics', 10.132, 11.934, -18.0, 1.19, .23),
        (3.98, 'Stress', 62.32, 63.349, -20.4, 1.1, .16),
        (5.935, 'Ballistics', 20.142, 22.079, -14.5, .92, .034),
        (6.37, 'Dock', 13.284, 14.378, -18.2, 1.26, -.12),
        (7.58, 'Ballistics', 5.124, 6.811, -17.2, .86, -.14),
        (9.91, 'Ballistics', 10.145, 12.147, -12.1, .796, -.34),
        (10.348, 'Icefield', 52.881, 54.142, -21.2, 1.22, -.25),
    ]):
        s.put(at-.017, stem, a, b, level, (pan, pan-.21), rate, 4310-i*138, 43,
              (.008, .16), mark='gouge')
    s.put(11.265, 'Dock', 36.391, 39.094, -25.0, (-.12, .13), .712, 1200, 45,
          (.27, .84))
    s.put(15.43-.033, 'Ballistics', 32.938, 37.9, -5.9, (.081, -.25), 1.164, 5550, 27,
          (.004, .82), mark='core strike')
    s.put(15.43-.017, 'Stress', 31.016, 35.61, -10.0, (.13, -.29), .888, 3390, 36,
          (.003, .82))
    s.put(15.43+.198, 'Dock', 13.25, 15.932, -15.8, (-.13, -.54), .84, 3520)
    s.put(15.43+.722, 'Icefield', 56.163, 59.2, -20.1, (.21, -.47), .958, 3780)
    s.put(17.55, 'Contacts', 34.477, 37.94, -17.3, (.237, -.069), .97, 2800, 45,
          (.061, .69), mark='loss of thrust')
    s.fx = s.ride(s.fx, [(0., 0.), (18.2, 0.), (19.48, -10.), (20.58, -46.), (22., -65.)])


def land(s):
    s.bed(.05, 38.22, 48.97, -35.9, .918, 1180)
    s.put(1.44, 'Dock', 36.327, 39.017, -24.2, (-.35, .15), .671, 1520)
    s.put(4.49,'Airframe',11.14,19.16,-28.8,(-.29,.314),1.14,1360,49,(2.16,1.68),mark='intake rumble')
    s.put(7.94,'Icefield',79.71,85.41,-28.3,(.341,-.303),.84,4780,74,(1.9,1.16),mark='first drag')
    s.put(8.766, 'Stress', 40.054, 49.137, -12.8, (-.24, .233), .733, 4470, 32,
          (1.374, 1.674), mark='shock layer')
    s.bed(12.376, 18.722, 34.981, -29.8, 1.166, 3430, 'Icefield')
    s.put(18.366, 'Dock', 36.321, 41.162, -18.8, (-.17, .301), .817, 2830)
    s.put(20.461, 'Stress', 41.16, 45.741, -16.9, (.37, -.234), 1.066, 3200, 38,
          (1.427, .621))
    touchdown = 22.+GROUND_CUT
    s.put(touchdown-.028, 'Stress', 49.956, 56.67, -6.2, (.27, -.36), 1.076, 5890, 31,
          (.008, 1.49), mark='shelf')
    s.put(touchdown+.133, 'Icefield', 79.023, 84.45, -14.6, (-.31, .407), .98, 4360)
    s.put(touchdown+.241, 'Icefield', 48.514, 50.257, -17.5, (.35, -.52), .78, 5340)
    s.put(touchdown+1.667, 'Stress', 62.309, 65.26, -15.7, (.16, -.57), .921, 3920)
    # The recorder cuts out. The next scene is exterior wind, then a near
    # mono medical pickup with a restart relay and the ECG's own rhythm.
    s.fx = s.ride(s.fx, [(0., 0.), (27.0, 0.), (28.8, -8.), (30.33, -56.), (51., -56.)])
    s.rooms = s.ride(s.rooms, [(0., 0.), (24.2, 0.), (24.7, -35.), (51., -35.)])
    s.bed(31.90, 1.157, 16.22, -38.2, 1.32, 3090, 'Icefield', -.16)
    s.bed(42.86, 1.713, 10.697, -39.9, 1.1, 2380)
    s.put(43.583, 'Contacts', 11.99, 12.39, -20.8, -.095, .83, 1960, 51,
          (.007, .12), mark='reserve latch')
    s.put(43.961, 'Airframe', 15.00, 18.362, -26.7, (.06, -.04), .88, 1750, 73,
          (.295, .52), mark='standby circuit')
    for t, level in zip(ECG_PEAKS, (-24.2, -22.5, -22.0, -21.8, -24.0)):
        s.put(t-.019, 'Contacts', 8.090, 8.214, level, -.035, 1.03, 1190, 95,
              (.003, .047), mark='ECG pulse')


EDIT = {
    'Yard': yard, 'Berth': berth, 'Approach': approach, 'Front': front, 'Strike': strike, 'Land': land,
}


def print_reel(desk, name):
    stage = Screening(desk, name, None, 0, DURATIONS[name])
    EDIT[name](stage)
    mix = fade(stage.music + stage.rooms + stage.fx, .054, .24) * db(REEL_TRIM[name])
    # Preserve the within-reel dynamics. Apply fixed gain only if its loudest
    # sample would exceed the PCM print's conservative peak ceiling.
    mix *= min(1., db(-3.4) / peak(mix))
    destination = desk.path / (name + '.wav')
    pending = destination.with_suffix('.tmp')
    write(pending, mix)
    pending.replace(destination)
    loudness = METER.integrated_loudness(mix)
    print(f'{name:8} {stage.duration:2}s {loudness:6.2f} LUFS '
          f'{value(peak(mix)):6.2f} dBFS peak | {len(stage.events):2} cues', flush=True)
    return sorted(stage.events, key=lambda item: item['at']), {
        'seconds': stage.duration, 'samples': len(mix), 'sha256': sha(destination),
        'integrated_lufs': round(loudness, 2), 'sample_peak_dbfs': round(value(peak(mix)), 2),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--ffmpeg', default='ffmpeg')
    options = parser.parse_args()
    destination = options.output.resolve()
    if any((destination / asset).exists() for asset in ('Vigil.wav', 'Prism-Suite.wav', 'UE/index.json')):
        parser.error('Select a separate directory for the six picture-edit masters.')
    destination.mkdir(parents=True, exist_ok=True)
    desk = Desk(destination, options.ffmpeg)
    info, edits = {}, {}
    for name in DURATIONS:
        edits[name], info[name] = print_reel(desk, name)
    for name, data in [('exposures', edits), ('masters', info)]:
        (destination / f'{name}.json').write_text(json.dumps(data, indent=2) + '\n', encoding='utf-8')
    print(f'KEPLER_SOUND_READY {sum(DURATIONS.values())} s / {len(DURATIONS)} reels')


if __name__ == '__main__':
    main()
