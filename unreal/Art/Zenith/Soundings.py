"""Trace actual Kepler skins. SI axes match the force sockets; no collision proxy."""
# SPDX-License-Identifier: MIT
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np
# The separate camera kit carries only the necessary reference skins.
H=Path(__file__).resolve()
G=H.parents[1]/'Reference'
if not G.is_dir():G=H.parents[2]/'Content/Geometry'
def ship(use_trim=True):
    fields=[]
    for key in (['SiteRelay','SiteRCS']+(['SiteTrim','SitePumpFace'] if use_trim else [])):
        data=np.fromfile(G/(key+'.meshbin'),[('paint','<i4'),('tri','<f4',(3,3))])['tri']/100.
        fields.append(data)
    xyz=np.concatenate(fields).reshape(-1,3)
    ids=np.arange(len(xyz)).reshape(-1,3)
    return BVHTree.FromPolygons(xyz.tolist(),ids.tolist(),all_triangles=True)
def cast(tree,at,toward,default=-1.e4):
    hit,normal,index,gap=tree.ray_cast(at,toward)
    return hit if hit is not None else Vector((default,)*3)
def top(tree,x,y):
    return cast(tree,(x,y,120.),(0,0,-1.)).z
def side(tree,x,z,d=1):
    return d*cast(tree,(x,d*120.,z),(0,-d,0)).y
def upper(tree,x,y):
    return max(top(tree,x,y),top(tree,x,-y))
if __name__=='__main__':
    tree=ship()
    for fn,columns,stations in [
        (top,[0,-3,-6,-9,-12,-15,-18,-21,-24,-27,-30],[-158,-150,-139,-131,-121,-115,-105,-95,-86,-74,-60,-45,-30,-14,0,25,47,79,98,128,149,180,202]),
        (side,[-27,-24,-21,-17,-12,-9,-6,0,6,12,17],[-148,-138,-126,-114,-100,-92,-78,-54,-21,0,39,61,74,87,98,114,122])]:
        print('RAY',fn.__name__,*columns,flush=True)
        for x in stations:print('RAY',x,*[round(fn(tree,x,y),1) for y in columns])
    from math import sin,cos,pi
    for x,y,z,r in [(-250.887,0,15.9,17.36),(-247.387,0,-20.45,12.14),(-241.887,39.3,9.7,15.5),(-234.187,28.6,-19.1,10.3)]:
        print('REAR',round(x),end=' ')
        for r0 in [.81,.9,.96,1.,1.05,1.09,1.13,1.16,1.23,1.31]:
            p=[cast(tree,(-370.,y+r*r0*cos(j*pi/16),z+r*r0*sin(j*pi/16)),(1,0,0),1e4).x-x for j in range(32)]
            print(f'{r0:g}:{min(p):.1f}/{np.median(p):.1f}',end=' ')
        print()
