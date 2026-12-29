"""Perception bus samples for the simulation. Original Sound recordings
only. This script is deterministic and prints no session metadata."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import argparse,json
import numpy as np
from PrismStage import Desk,fade,normalize,peak,SR,grade,panin,samples

def acceptance(desk):
    """Instrument and structure-borne stems for the three in-game tests.
    Timings are local to a check. Only the dry mechanical Sound recordings
    are used here. There are no pitched notes or metronome under the ship.
    """
    def layer(when,tape,start,end,level,position,rate=1.,hp=54,lp=5100,edges=(.009,.124)):
        snippet=desk.clip(tape,start,end,rate,hp,lp)
        take=grade(fade(snippet,*edges),level)
        if isinstance(position,tuple):
            x=np.linspace(*position,len(take),dtype='f')
            take*=np.sqrt(np.stack((1-x,1+x),axis=1))
            position=0
        panin(bus,take,when,pan=position)
    def output(name,target):
        desk.deliver('P9_'+name,normalize(fade(bus,.044,.197),target,-4.1),stereo=True)
    bus=np.zeros((samples(7.10),2),'f')
    layer(.35,'Dock',6.63,7.28,-16.7,.27,.84,113,3700)
    layer(.72,'Airframe',88.91,94.82,-16.6,(.52,-.59),1.04,331,6120,(.43,1.16))
    layer(1.06,'Dock',20.12,23.8,-18.2,(.38,-.41),.747,49,1134,(.92,1.26))
    # A slight transient migrates with the hold moving from aft to bow.
    for i in range(9):
        k=1.03+i*.492
        layer(k,'Airframe',89.7+i*.31,90.124+i*.31,-25.5+(i%3)*.53,.62-.155*i,
              .89+.06*(i%4),241,3790,(.041,.213))
    layer(5.91,'Contacts',18.947,19.315,-17.91,-.32,.803,107,3054)
    output('SealRun',-24.6)
    bus=np.zeros((samples(9.38),2),'f')
    layer(.47,'Dock',6.72,7.43,-22.3,-.08,1.08,179,2371)
    layer(.81,'Stress',.716,5.222,-9.83,(-.04,.19),1.01,33,2860,(.45,1.04))
    for i,pos in enumerate((.0,.06,-.61,.61,-.44,.44)):
        layer(1.07+i*.42,'Dock',13.271,13.94,-20.41+.26*i,pos,.74+.034*(i%3),61,1381,(.031,.277))
    for i in range(4):
        t=4.20+i*.495
        layer(t,'Stress',9.386,9.822,-19.81,(.4*(-1)**i,-.43*(-1)**i),
              1.063+i*.012,337,5331,(.041,.254))
    layer(6.15,'Dock',35.865,38.616,-20.5,(.24,-.41),1.1,59,2361,(.137,.78))
    layer(6.23,'TraceSignals',.147,2.656,-21.59,(-.676,.37),.99,73,1871,(.169,.54))
    layer(8.27,'Contacts',7.994,8.315,-21.3,.071,.853,86,2631)
    output('DriveRun',-23.1)
    bus=np.zeros((samples(7.73),2),'f')
    layer(.482,'Contacts',16.611,18.192,-20.9,.415,.966,99,3750)
    layer(1.11,'Airframe',14.2,21.3,-17.62,(.517,-.038),1.115,75,4210,(.651,1.214))
    layer(1.7,'Dock',20.102,25.382,-14.42,(-.47,.12),1.179,66,1414,(.345,.891))
    layer(3.672,'Airframe',88.99,93.309,-18.45,(.171,-.531),1.17,373,6541,(.537,.779))
    layer(5.81,'Contacts',11.974,12.337,-22.14,-.33,.681,76,2038)
    output('AirRun',-25.4)


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--ffmpeg',default='ffmpeg')
    args=ap.parse_args()
    root=Path(__file__).resolve().parents[1]/'Saved/Echo'
    desk=Desk(root,args.ffmpeg)
    for name,a,b,g in [('Open',0.,3.17,-20.),('Shape',3.48,6.15,-20.),
                       ('Light',6.493,9.33,-20.),('Failure',12.58,15.91,-19.),
                       ('Vitals',20.001,23.463,-19.3),('Stable',23.846,27.885,-20.)]:
        x=desk.clip('Perception',a,b,1.,74,11800).mean(axis=1,keepdims=True)
        desk.deliver('P9_'+name,normalize(fade(x,.023,.138),g,-3.61))
    for name,a,b,g in [('Overload',.211,6.06,-18.8),('Five',7.186,9.728,-19.),
                       ('Pressure',10.692,13.125,-19.44),('Deflector',14.032,16.839,-19.5),
                       ('Support',17.658,19.927,-19.5)]:
        x=desk.clip('Reserve',a,b,1.,71,12100).mean(axis=1,keepdims=True)
        desk.deliver('P9_'+name,normalize(fade(x,.021,.072),g,-3.8))
    for name,a,b,g,pitch in [('Scan',.0,4.3,-24.,1.),('Strike',12.69,16.71,-19.,1.),
                              ('Grit',16.974,20.907,-22.,1.),('Fuse',9.563,10.54,-22.,.93)]:
        x=desk.clip('TraceSignals',a,b,pitch,42,10700)
        desk.deliver('P9_'+name,normalize(fade(x,.015,.21),g,-3.8),stereo=True)
    x=desk.clip('TraceSignals',4.72,9.46,1.,73,8130)
    n=int(.483*SR)
    theta=np.linspace(0.,np.pi/2,n,dtype='f')[:,None]
    blend=x[-n:]*np.cos(theta)+x[:n]*np.sin(theta)
    desk.deliver('P9_Carrier',normalize(np.concatenate((x[n:-n],blend)),-22.,-4.1),repeat=True,stereo=True)
    acceptance(desk)
    (desk.fxout/'index.json').write_text(json.dumps(desk.prints,indent=2)+'\n','utf-8')
    print('ECHO_SOURCES',len(desk.prints))
if __name__=='__main__':main()
