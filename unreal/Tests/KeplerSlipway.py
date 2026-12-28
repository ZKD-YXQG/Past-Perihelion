"""Check the exported flight article, animated sections and twenty-four hinge pairs.
Run with NumPy and SciPy. Does not open a Blender window or modify the geometry.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import re
import sys
import numpy as np
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT/'Art'
GEO = ROOT/'Content/Geometry'
sys.path[:0] = [str(ART), str(ART/'Prologue')]
from KeplerStations import ENGINES, LEAF_PITCH, LEAF_STEP, leaf_station
from DockPlan import (BULKS8, FEET8, HOLD8, STROKE8, WIDTH8, carriage8, datum8,
                      dock_camera8, modules8)
from Edit import length


def leaf_cloud(xyz, lane, station, side):
    a = side*LEAF_PITCH[lane]
    c, s = np.cos(a), np.sin(a)
    q = np.array(((1.,0.,0.), (0.,c,s), (0.,-s,c)))
    return (xyz*[1.,-side,1.])@q + leaf_station(lane, station, side)


def check_mounts(body):
    vertices, _ = datum8(GEO/'SiteSail.meshbin')
    points = np.unique(vertices.reshape(-1,3), axis=0)
    tree = cKDTree(body.reshape(-1,3))
    baked, mobile = 0, []
    worst = overlap = 0.
    for side in (-1, 1):
        for lane in range(3):
            last = None
            for j in range(8):
                loc = leaf_cloud(points, lane, j, side)
                if side>0 or j<=lane:
                    d, _ = tree.query(loc)
                    assert d.max()<.0001, (side,lane,j,d.max())
                    worst = max(worst, d.max())
                    baked += 1
                else:
                    mobile.append(loc)
                assert loc[:,0].max()<BULKS8[0]
                if last is not None:
                    # The two copper lines and the latch bridge the joint.
                    # Measure their spans on the actual dihedral, not in Y.
                    direction = np.array((0.,side*np.cos(LEAF_PITCH[lane]),np.sin(LEAF_PITCH[lane])))
                    overlap = (last@direction).max()-(loc@direction).min()
                    assert .36 < overlap < 1.13, (side,lane,j,overlap)
                last = loc
    assert baked==30 and len(mobile)==18
    # The excluded whole collection also used to lose the pose of the port lock.
    row = body.reshape(-1,3)
    ring = row[(np.abs(row[:,1]+58.35)<.004)&(np.abs(row[:,0]-12.21)<3.)]
    assert len(ring)>30 and abs(ring[:,0].min()-10.5)<.03 and abs(ring[:,0].max()-13.92)<.03
    assert abs(ring[:,2].max()-4.93)<.03
    print('COOLERS',baked,'fixed,',len(mobile),'breakaways,',len(points),'jig vertices each',
          'worst %.5f mm'%(1000.*worst),'DOCKING COLLAR at -58.35 m')
    return np.concatenate(mobile)


def check_drives():
    clearance = 1.e6
    for i, (_,y,z,r) in enumerate(ENGINES):
        for _,u,v,w in ENGINES[i+1:]:
            clearance = min(clearance, np.hypot(u-y,v-z)-1.18*(r+w))
    assert clearance>.18, clearance
    # The UE plume, damage emitter and first-person flight rig must agree.
    src = ROOT/'Source/PastPerihelion'
    flight = (src/'PrismWorld.cpp').read_text('utf-8-sig')
    impact = (src/'PPImpact.cpp').read_text('utf-8-sig')
    wing = (src/'KeplerWing.h').read_text('utf-8-sig')
    for q in ENGINES:
        data = ','.join(str(round(c*100)) for c in q)
        assert '{'+data+'}' in flight and '{'+data.rsplit(',',1)[0]+'}' in impact, data
    pitch = re.search(r'Pitch\[\]\s*=\s*\{(.*?)\}',wing)
    assert tuple(map(float,pitch[1].split(',')))==LEAF_PITCH
    assert abs(float(re.search(r'Stride\s*=\s*([0-9.]+)',wing)[1])-LEAF_STEP*100)<1.e-9
    print('SIX BELLS minimum clearance %.4f m (1.18 x throat radii)'%clearance)


def area(pts):
    pts=pts.astype(np.float64)
    return np.linalg.norm(np.cross(pts[:,1]-pts[:,0],pts[:,2]-pts[:,0]),axis=1).sum(dtype=np.float64)*.5


def measure():
    body,_ = datum8(GEO/'ArkFlight.meshbin')
    check_drives()
    mobile = check_mounts(body)
    fore, aft = BULKS8
    assert fore<aft
    moving = []
    for part in ('ArkFlight','SiteTrim','SitePumpFace'):
        pts,slots = datum8(GEO/(part+'.meshbin'))
        modules = modules8(pts,slots)
        reference = area(pts)
        assert abs(sum(area(x) for x,m in modules)-reference)<reference*3.e-7
        for i,(xyz,ids) in enumerate(modules):
            if not len(xyz):continue
            assert len(xyz)==len(ids) and np.isfinite(xyz).all()
            low,high=xyz.min(axis=(0,1)),xyz.max(axis=(0,1))
            assert low[0]>=(-255.,fore,aft)[i] and high[0]<=(fore,aft,256.)[i],(part,i,low,high)
            assert max(abs(low[1]),high[1])<143. and high[2]<86. and low[2]>-40.
            if part=='ArkFlight':moving.append((low,high))
    assert mobile[:,2].max()<86. and mobile[:,1].min()>-143.
    assert moving[0][1][0]==moving[1][0][0] and moving[1][1][0]==moving[2][0][0]
    # Every shoe bears on two machined flats at the nominated elevation.
    for pair in FEET8:
        for x,z in pair:
            for y in (-5.,5.):
                face=np.abs(body[:,:,2]-z)<.00015
                at=np.logical_and(np.abs(body[:,:,0]-x)<5.9,np.abs(body[:,:,1]-y)<2.82)
                assert np.sum(np.all(face&at,axis=1))>=2, (x,y,z)
    count=length['foundry']*60
    assert count==720
    history=[];eyes=[]
    for frame in range(count):
        shifts = np.array([carriage8(frame/60.,i) for i in range(3)])
        x = np.array([[p[0],q[0]] for p,q in moving])+shifts[:,None]
        history.append(x[1:,0]-x[:-1,1])
        shoe_x = np.array([[a+delta for a,z in anchors] for delta,anchors in zip(shifts,FEET8)])
        assert np.max(np.abs(shoe_x)) + WIDTH8 < 363.
        assert np.diff(shoe_x.ravel()).min()>WIDTH8*2.
        eye,record,mm,roll=dock_camera8(frame/(count-1))
        assert eye[1]<-500. and 31.<mm<60.
        eyes.append(eye)
    gaps = np.array(history)
    assert (gaps>=0.).all() and (np.diff(gaps,axis=0)<=.00001).all()
    assert np.allclose(gaps[0],STROKE8)
    for k,t in enumerate(HOLD8):
        assert np.argmax(gaps[:,k]<=0.)==round(t*60)
    assert np.max(np.abs(np.diff(eyes,n=2,axis=0)))<1.e-9
    print('AXIAL DOCK',count,'frames, minimum gaps',gaps.min(0),'m, stops',HOLD8,'s')
    print('KEPLER_SLIPWAY_OK')


if __name__=='__main__':
    measure()
