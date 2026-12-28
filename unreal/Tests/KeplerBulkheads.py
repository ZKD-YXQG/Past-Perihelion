"""Bore checks on real mesh triangles, measured after the last carrier seats.
Run with Blender in background on the packed commission file. Uses base-mesh
triangles; doors in the transverse rooms are deliberately normally closed.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
import bpy,sys,json,math
from collections import Counter
from itertools import product
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art/Prologue'))
from FramesPlan import RISER,STATIONS
from ServicePlan import BLOCKS
s=bpy.context.scene
s.frame_set(2160)
ports=json.loads(bpy.data.texts['Services.json'].as_string())['doors']
probes=[]
def flat(category,x1,x2,y,z):probes.append((category,x1,x2,y,z))
for mode,code,(x,y,z),part in ports:
    if mode not in ('SPINE','BYPASS'):continue
    for dy,h in product([-.409,0.,.409],[.21,1.141,2.095]):
        flat(mode,x-.706,x+.709,y+dy,z+h)
for q in range(5,11):
    z=(7-q)*RISER
    for dy in [-.41,0.,.41]:
        for h in (.22,1.161,2.09):flat('LONG',-181.1,211.45,dy,z+h)
    for sign in (-1,1):
        for i in range(1,len(STATIONS)-1):
            a=STATIONS[i]
            for angle in range(9):
                phi=math.tau*angle/8
                r=.134 if sign<0 else .117
                off=r*math.cos(phi) if angle else 0.
                flat("DUCT",a-.391,a+.492,sign*.69+off,z+3.687+r*math.sin(phi))
for sign in (-1,1):
    for theta in range(9):
        phi=math.tau*theta/8
        flat('HARNESS',-170.83,201.8,sign*17.21+.096*math.cos(phi),8.412+.096*math.sin(phi))
for l,r,code,_ in BLOCKS[1:]:
    for sign in (-1,1):
        for theta in range(9):
            phi=math.tau*theta/8
            flat('TELEMETRY',STATIONS[l]-.421,STATIONS[l]+.482,sign*17.21+.096*math.cos(phi),8.412+.096*math.sin(phi))
for dy in (-.308,0,.308):
    for z in (.257,1.553,2.03):flat('RESCUE',-6.54,32.89,-8.414+dy,z)
errors=Counter();samples=[];seen=set();totals=Counter(k[0] for k in probes)
import numpy as np
rays=np.asarray([p[1:] for p in probes])
for item in s.objects:
    if item.type!='MESH' or item.hide_render:continue
    system=item.get('System')
    if system not in ('INTERIOR','FRAME','JACKET','HAB','HATCH'):continue
    bb=np.array([item.matrix_world@V(v) for v in item.bound_box])
    lo,hi=bb.min(0),bb.max(0)
    keep=np.flatnonzero((rays[:,1]>=lo[0])&(rays[:,0]<=hi[0])&np.all((rays[:,2:]>=lo[1:])&(rays[:,2:]<=hi[1:]),axis=1))
    if len(keep)==0:continue
    tree=BVHTree.FromPolygons([item.matrix_world@v.co for v in item.data.vertices],[p.vertices[:] for p in item.data.polygons])
    for i in keep:
        cat,x1,x2,y,z=probes[i]
        co,_,ix,dist=tree.ray_cast(V((x1,y,z)),V((1,0,0)),x2-x1)
        if ix is None:continue
        if (cat,item.name) not in seen:
            samples.append((cat,item.name,[round(float(u),3) for u in co]))
            seen.add((cat,item.name))
        errors[cat]+=1
print('BORES',totals)
print('BLOCKED',errors)
for row in samples:print(*row)
if '--survey' not in sys.argv:assert not errors
