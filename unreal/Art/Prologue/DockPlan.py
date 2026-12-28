"""Kepler slipway. Metres in the vessel datum, seconds of screen time.
Shared between the Blender shot and the offline fit test. The film condenses
a long haul into twelve seconds. No panels are animated independently.
"""
# SPDX-License-Identifier: MIT
import numpy as np

BULKS8 = (-87., 104.)
HOLD8 = (8.90, 10.30)
STROKE8 = (94., 109.)
CROWN8 = 108.
STANCHION8 = 177.
TIE8 = -82.
TRACK8 = -59.
# x and local z at each shoe face. First four sockets are welded to the
# twin skids. The fore pair sit under a compression plate on the nose.
FEET8 = (((-174., -34.7),(-114., -33.96)),
         ((-55., -34.4),(62., -34.4)),
         ((119., -32.9),(180., -31.55)))
WIDTH8 = 6.86


def carriage8(time, number):
    """Travel at line speed, then a finite jerk approach onto the stop."""
    if number==1:return 0.
    index=number//2
    brake=2.7
    left=max(0.,HOLD8[index]-max(0.,time))
    scale=STROKE8[index]/(HOLD8[index]-brake*.5)
    if left<brake:
        f=left/brake
        remaining=brake*f**3*(1.-.5*f)
    else:remaining=left-brake*.5
    return (number-1)*scale*remaining


def dock_camera8(t):
    # A steady pass to port, ending on the same quarter as the welding head.
    return ((-456.-142.*t,-1230.+553.*t,367.-157.*t),
            (8.-77.*t,0.,9.-5.*t),47.-2.*t,-6.4+4.38*t)


def datum8(path):
    # The UE stream has reversed faces. Restore the model winding once.
    a=np.fromfile(path,dtype=[('slot','<u4'),('xyz','<f4',(3,3))])
    return (np.ascontiguousarray(a['xyz'][:,::-1,:])*.01,a['slot'].astype(np.int32))


def clip_at8(points,slots,limit,side):
    """Clip crossing triangles at the actual pressure bulkhead.
    Each new vertex lies on the same edge in both sections. Keep material
    and handedness, including long faces that cross both planes.
    """
    coords=side*(points[:,:,0]-limit)
    safe=coords.min(axis=1)>=0.
    # A cap exactly in the plane belongs to one side only. Assign its
    # outward normal to the opposite half-space. Keeping both copies would
    # make an annulus levitate in front of the travelling pressure face.
    cap=np.flatnonzero(safe & (coords.max(axis=1)==0.))
    if len(cap):
        a=points[cap,1]-points[cap,0]
        b=points[cap,2]-points[cap,0]
        outward=np.cross(a,b)[:,0]
        safe[cap]=outward>0. if side<0 else outward<=0.
    crossing=np.flatnonzero(~safe & (coords.max(axis=1)>0.))
    faces=[];ids=[]
    for index in crossing:
        vertices=points[index].astype(np.float64)
        poly=[]
        for i in range(3):
            a,b=vertices[i-1],vertices[i]
            f=side*(a[0]-limit);g=side*(b[0]-limit)
            if (f<0.<g or g<0.<f):
                edge=a+(b-a)*(f/(f-g))
                edge[0]=limit;poly.append(edge)
            if g>=0.:poly.append(b)
        for k in range(2,len(poly)):
            tri=[poly[0],poly[k-1],poly[k]]
            normal=np.cross(tri[1]-tri[0],tri[2]-tri[0])
            if normal.dot(normal)>1.e-16:
                faces.append(tri);ids.append(slots[index])
    if not faces:return points[safe],slots[safe]
    return (np.concatenate((points[safe],np.asarray(faces,dtype=points.dtype))),
            np.concatenate((slots[safe],np.asarray(ids,dtype=slots.dtype))))


def modules8(points,slots):
    rear,fore=BULKS8
    aft=clip_at8(points,slots,rear,-1)
    trunk=clip_at8(points,slots,rear,1)
    center=clip_at8(*trunk,fore,-1)
    nose=clip_at8(*trunk,fore,1)
    return aft,center,nose
