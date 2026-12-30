"""Local short-range diffuse visibility in fabrication space.
Integrates cosine-weighted rays per split normal. Keep lights, instruments and
glass untouched. Colour is linearised again at runtime. The Blender art is
untouched, since Cycles already handles scene occlusion.
"""
# SPDX-License-Identifier: MIT
from math import sqrt,pi,sin,cos
import struct
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np
def finish(key,payload,faces):
    if key not in {'Heron','Badger','Petrel','Lifter','BadgerEye','ZSpine','ZSocket',
                   'Wheel0','Wheel1','Duct0','Duct1','ZVane','ZFin','ZWaterjet','ZHeatPanel'}:return
    radius={'Lifter':2.81,'ZSpine':1.68,'ZSocket':.961,'ZVane':.253,'ZFin':.48}.get(key,.414)
    size=len(payload)//28
    xyz=np.ndarray((size,3),np.float32,payload,0,(28,4))
    normals=np.ndarray((size,3),np.int16,payload,12,(28,2))
    rgba=np.ndarray((size,4),np.uint8,payload,18,(28,1))
    tri=np.asarray(faces,dtype=np.int32).reshape((-1,3))
    tree=BVHTree.FromPolygons(xyz.tolist(),tri.tolist(),all_triangles=True)
    count=12
    spiral=[(sqrt((i+.327)/count)*cos(2.39996*i),sqrt((i+.327)/count)*sin(2.39996*i),
             sqrt(1.-(i+.327)/count)) for i in range(count)]
    factors=np.ones(size,dtype=np.float32)
    lookup={}
    for i,(pt,n,c) in enumerate(zip(xyz,normals,rgba)):
        if c[3] in (3,4,6,9,10):continue
        mark=(pt.tobytes(),n.tobytes())
        if mark in lookup:
            factors[i]=lookup[mark];continue
        w=Vector(n).normalized()
        u=w.orthogonal().normalized();v=w.cross(u)
        p=Vector(pt)+w*(radius*.00371)
        blocked=0.
        for x,y,z in spiral:
            _,_,_,d=tree.ray_cast(p,u*x+v*y+w*z,radius)
            if d is not None:blocked+=(1.-d/radius)**.734
        factor=(1.-.723*blocked/count)**.51
        lookup[mark]=factor;factors[i]=factor
    rgba[:,:3]=np.rint(rgba[:,:3]*factors[:,None]).astype(np.uint8)
    print('SKY_PATCH',key,len(lookup),round(float(np.min(factors)),3),flush=True)
