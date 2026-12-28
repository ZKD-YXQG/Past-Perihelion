"""Clearance audit. Run in offline Blender on the packed assembly.
Map all lens positions through animated parent transforms. Check the near
volume against actual triangles, even on the two frames adjacent to a cut.
"""
# SPDX-License-Identifier: MIT
import bpy,numpy as np,math
from mathutils.bvhtree import BVHTree
from mathutils import Vector as V
from functools import lru_cache
s=bpy.context.scene
s.frame_set(2160)
N=s.frame_end
assert N==2160 and s.render.fps==60
time=np.arange(1,N+1)
def tracks(o):
    if not o.animation_data or not o.animation_data.action:return {}
    action=o.animation_data.action
    bag=action.layers[0].strips[0].channelbags[0]
    result={}
    for f in bag.fcurves:
        if f.data_path not in ('location','rotation_euler','scale','hide_render'):continue
        if f.data_path=='hide_render':
            result['hide_render']=np.array([f.evaluate(i+1)>.5 for i in range(N)])
            continue
        key=f.data_path
        if key not in result:result[key]=np.tile(getattr(o,key),(N,1))
        result[key][:,f.array_index]=np.array([f.evaluate(i+1) for i in range(N)])
    return result
camera=tracks(s.camera)['location']
@lru_cache(None)
def local(o):
    if o is None:return camera,np.ones(N,dtype=bool),np.ones(N)
    xyz,show,mult=local(o.parent)
    matrix=np.array(o.matrix_parent_inverse.inverted_safe())
    if not np.array_equal(matrix,np.eye(4)):xyz=xyz@matrix[:3,:3].T+matrix[:3,3]
    data=tracks(o)
    if 'hide_render' in data:show=show&~data['hide_render']
    elif o.hide_render:show=np.zeros(N,dtype=bool)
    if o.animation_data and o.animation_data.action:
        for f in o.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
            assert f.data_path in ('location','rotation_euler','scale','hide_render'),(o.name,f.data_path)
    xyz=xyz-data.get('location',np.array(o.location))
    if 'rotation_euler' not in data:xyz=xyz@np.asarray(o.matrix_basis.to_3x3().normalized())
    else:
        from mathutils import Euler
        xyz=np.array([np.array(Euler(k).to_matrix()).T@v for k,v in zip(data['rotation_euler'],xyz)])
    scale=data.get('scale',np.array(o.scale))
    assert not np.any(np.abs(scale)<1e-7)
    return xyz/scale,show,mult*np.abs(scale).min(axis=-1)
radius=max(.23,float(s.camera.data.clip_start)*1.61)
candidates=checked=0
nearest=1.e7;keys=[]
for o in s.objects:
    if o.type!='MESH' or not o.data.polygons:continue
    checked+=1
    xyz,show,scale=local(o)
    bbox=np.asarray(o.bound_box)
    lower=bbox.min(0);upper=bbox.max(0)
    dist=np.max(np.maximum(lower-xyz,xyz-upper),axis=1)
    idx=np.flatnonzero((dist*scale<radius)&show)
    if not len(idx):continue
    candidates+=len(idx)
    tree=BVHTree.FromPolygons([k.co for k in o.data.vertices],[p.vertices[:] for p in o.data.polygons])
    for j in idx:
        _,_,i,d=tree.find_nearest(V(xyz[j]),radius/scale[j])
        if i is not None and d*scale[j]<radius:keys.append((o.name,int(j+1),float(d*scale[j])))
print('LENS_TEST',checked,'objects',N,'frames',candidates,'close pairs',radius,'m',len(keys),'contacts',keys[:8])
assert not keys
