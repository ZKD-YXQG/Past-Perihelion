"""Perception bus samples for the simulation. Original Sound recordings
only. This script is deterministic and prints no session metadata."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import argparse,json
import numpy as np
from PrismStage import Desk,fade,normalize,peak,SR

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
    for name,a,b,g,pitch in [('Scan',.0,4.3,-24.,1.),('Strike',12.69,16.71,-19.,1.),
                              ('Grit',16.974,20.907,-22.,1.),('Fuse',9.563,10.54,-22.,.93)]:
        x=desk.clip('TraceSignals',a,b,pitch,42,10700)
        desk.deliver('P9_'+name,normalize(fade(x,.015,.21),g,-3.8),stereo=True)
    x=desk.clip('TraceSignals',4.72,9.46,1.,73,8130)
    n=int(.483*SR)
    theta=np.linspace(0.,np.pi/2,n,dtype='f')[:,None]
    blend=x[-n:]*np.cos(theta)+x[:n]*np.sin(theta)
    desk.deliver('P9_Carrier',normalize(np.concatenate((x[n:-n],blend)),-22.,-4.1),repeat=True,stereo=True)
    (desk.fxout/'index.json').write_text(json.dumps(desk.prints,indent=2)+'\n','utf-8')
    print('ECHO_SOURCES',len(desk.prints))
if __name__=='__main__':main()
