"""Test contact between the exported radiator roots and seats, then every latch.
Reject a disconnected panel even when the parts' bounding boxes still overlap.
The test measures contact geometry only, not mechanical strength or thermal flow.
"""
# SPDX-License-Identifier: MIT
import numpy as np
from scipy.spatial import cKDTree

from KeplerSlipway import GEO, datum8, leaf_cloud, leaf_station, LEAF_PITCH


def overlapping(faces, low, high):
    return faces[np.all((faces.max(axis=1)>=low)&(faces.min(axis=1)<=high),axis=1)]


def dot(a,b):
    return np.einsum('ij,ij->i',a,b)


def crossing(a,b):
    """Intersection of a triangle edge with the interior of another face."""
    o = a[:,0]
    d = a[:,1]-o
    u = b[:,1]-b[:,0]
    v = b[:,2]-b[:,0]
    p = np.cross(d,v)
    delta = dot(p,u)
    good = abs(delta)>1.e-11
    delta[~good]=1.
    t = o-b[:,0]
    q = np.cross(t,u)
    f = dot(p,t)/delta
    g = dot(q,d)/delta
    distance = dot(q,v)/delta
    e = 1.e-6
    good &= (f>e)&(g>e)&(f+g<1.-e)&(distance>e)&(distance<1.-e)
    return o[good]+d[good]*distance[good,None]


def joints(first,second):
    # Cull before testing triangles. Shared axes alone can hide an offset in X.
    lo = first.min(axis=(0,1))
    hi = first.max(axis=(0,1))
    b = overlapping(second,lo,hi)
    if not len(b):
        return np.empty((0,3))
    a = overlapping(first,b.min(axis=(0,1)),b.max(axis=(0,1)))
    if not len(a):
        return np.empty((0,3))
    low1,high1 = a.min(axis=1),a.max(axis=1)
    low2,high2 = b.min(axis=1),b.max(axis=1)
    i,j = np.nonzero(np.all((low1[:,None,:]<=high2)&(high1[:,None,:]>=low2),axis=-1))
    a,b=a[i].astype(float),b[j].astype(float)
    hits = np.concatenate([crossing(np.roll(left,k,axis=1),right)
                           for left,right in ((a,b),(b,a)) for k in range(3)])
    return np.unique(hits.round(4),axis=0)


def check():
    hull,_ = datum8(GEO/'ArkFlight.meshbin')
    plate,_ = datum8(GEO/'SiteSail.meshbin')
    jig = plate.reshape(-1,3)
    origins,links = [],[]
    used = overlapping_controls = 0
    # The 18 port breakaways are separate actors. Pull the other 30 plates
    # from the actual welded hull, including their exported triangle indices.
    low,high = hull.min(axis=1),hull.max(axis=1)
    for side in (-1,1):
        for lane,angle in enumerate(LEAF_PITCH):
            normal = np.array([0.,side*np.cos(angle),np.sin(angle)])
            previous = None
            for j in range(8):
                central = np.array(leaf_station(lane,j,side))
                leaf = leaf_cloud(jig,lane,j,side).reshape(-1,3,3)
                if side>0 or j<=lane:
                    near = np.all((high>=leaf.min(axis=(0,1))-.001)&
                                  (low<=leaf.max(axis=(0,1))+.001),axis=1)
                    region = hull[near]
                    tree = cKDTree(leaf.reshape(-1,3))
                    distances = tree.query(region.reshape(-1,3))[0].reshape(-1,3)
                    same = (distances<.00015).all(axis=1)
                    assert same.sum()==len(leaf),(side,lane,j,same.sum())
                    leaf = region[same]
                    used+=1
                if j==0:
                    # The inner 9.2 m of the mounting pad, well before the
                    # first disconnect. Remove the plate from the query mesh.
                    points = joints(leaf,region[~same])
                    seat = points[(np.abs(points[:,0]-central[0])<4.6) &
                                  (np.abs(points[:,1])<44.9)]
                    assert len(seat)>12 and np.ptp(seat[:,0])>2.,(side,lane,len(seat))
                    origins.append(len(seat))
                else:
                    # Filter in the inclined frame. The chord sweeps aft 6.75 m.
                    midpoint = .5*(central+leaf_station(lane,j-1,side))
                    a = previous[((previous-midpoint)@normal).max(axis=1)>-.8]
                    b = leaf[((leaf-midpoint)@normal).min(axis=1)<.8]
                    contact = joints(a,b)
                    assert len(contact)>12,(side,lane,j,len(contact))
                    links.append(len(contact))
                    # Separate each real coupling by 0.72 m. Neighbouring
                    # hardware still has overlapping bounds, but no edge can latch.
                    offset = normal*.72
                    loose = leaf+offset
                    overlap = overlapping(loose,previous.min(axis=(0,1)),previous.max(axis=(0,1)))
                    overlapping_controls += int(len(overlap)>0)
                    assert not len(joints(previous,loose)),(side,lane,j,'open')
                previous = leaf
    assert overlapping_controls==42
    assert used==30 and len(origins)==6 and len(links)==42
    print('RADIATORS_OK',len(origins),'seats',len(links),'joins',len(links),'open controls,',overlapping_controls,'with overlapping bounds')


if __name__=='__main__':
    check()
