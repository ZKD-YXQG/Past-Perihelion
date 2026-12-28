"""Blender headless export. The injected part library uses metres and +X forward."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import bpy,sys,os,math,numpy as np
from math import pi,tau,cos,sin,radians as rad
from mathutils import Vector as V,Matrix as M,Euler,Quaternion
arts=Path(__file__).resolve().parent
root=arts.parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
def ob(label,data,parent=None):
    q=bpy.data.objects.new(label,data)
    s.collection.objects.link(q);q.parent=parent
    return q
def load(name):
    p=arts/(name+'.py')
    exec(compile(p.read_bytes(),str(p),'exec'),globals())
load('Machinery');load('Maneuver')
def export10(file,objects):
    block=[]
    for obj in objects:
        m=obj.data;m.calc_loop_triangles()
        assert m.polygons
        a=np.empty((len(m.vertices),3),'f')
        m.vertices.foreach_get('co',a.reshape(-1))
        triangles=np.empty((len(m.loop_triangles),3),'i')
        slots=np.empty(len(triangles),'i')
        m.loop_triangles.foreach_get('vertices',triangles.reshape(-1))
        m.loop_triangles.foreach_get('material_index',slots)
        dst=np.empty(len(slots),dtype=[('slot','<u4'),('p','<f4',(3,3))])
        dst['slot']=np.array([mat['slot'] for mat in m.materials])[slots]
        dst['p']=a[triangles[:,::-1]]*100.
        block.append(dst)
    data=np.concatenate(block)
    assert data['slot'].max()<12 and np.isfinite(data['p']).all()
    data.tofile(root/'Content/Geometry'/(file+'.meshbin'))
    print('SHIP',file,len(data))
palette=[bpy.data.materials.new('Hull%02d'%i) for i in range(12)]
for i,k in enumerate(palette):k['slot']=i
export10('SiteRCS',attitudes10(None,palette))
