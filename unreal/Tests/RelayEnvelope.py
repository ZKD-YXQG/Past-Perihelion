"""Guard the deployed array, engine faces and field geometry together."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
U=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(U/'Art/Prologue'),str(U/'Art')]
from FieldLaw import PROFILE, half, port, emit
from KeplerStations import LEAF_PITCH, leaf_station

import numpy as np
root=U/'Content/Geometry'
def xyz(name):
    return np.fromfile(root/(name+'.meshbin'),[('slot','<u4'),('xyz','<f4',(3,3))])['xyz'].reshape(-1,3).astype('f')/100.
from math import sin,cos
def pieces():
    for name in ['SiteRelay','SitePumpFace','SiteTrim','SiteRCS']:yield name,xyz(name)
    for lane,angle in enumerate(LEAF_PITCH):
        for j in range(lane+1,8):
            m=xyz('SiteLeaf'+{1:'Root',4:'Stripe',7:'Cap'}.get(j,''))
            m=m@np.array([[1,0,0],[0,cos(angle),-sin(angle)],[0,sin(angle),cos(angle)]])
            yield f'Lane{lane}.{j}', m+np.array(leaf_station(lane,j))

def inspect(key,pts):
    assert np.isfinite(pts).all() and len(pts)
    fore,spread,up,beam,grow,rise,ridge=PROFILE
    margin=1.
    for i in range(0,len(pts),120000):
        v=pts[i:i+120000]
        x,y,z=v.T
        lift=np.exp(-((x+fore)/spread)**2)
        assert np.max(abs(x))<half
        span=np.sqrt(1.-(abs(x)/half)**4)
        a=span*(beam+grow*lift)
        b=span*(rise+ridge*lift)
        rad=np.sqrt((y/a)**2+((z-up*lift)/b)**2)
        margin=min(margin,1.-float(rad.max()))
    assert margin>.055,(key,margin)
    return len(pts),margin
if __name__=='__main__':
    assert (U/'Source/PastPerihelion/RelayCanopy.h').read_text('utf8')==emit()
    data=[inspect(k,v) for k,v in pieces()]
    assert len(data)==22
    for x,z in ((102,20.3),(141,9.),(168,18.)):
        assert port(x,z)<-60
    print('CANOPY_OK',sum(n for n,_ in data),'triangle corners. Max radial fraction',round(1-min(m for _,m in data),4))
