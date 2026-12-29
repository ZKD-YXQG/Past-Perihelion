"""Export the fixed flight negative and four detachable leaf templates.
Run with Blender on the approved, packed assembly in background mode.
Coordinates are restored to the same station pivots used by the breakup.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import bpy, numpy as np, sys, math
from mathutils import Matrix
base=Path(__file__).resolve().parent
sys.path[:0]=[str(base),str(base.parent)]
from KeplerStations import leaf_station,LEAF_PITCH
from DockPlan import datum8
from ShipSkin import launch_skin
root=base.parents[1]
out=root/'Content/Geometry'
s=bpy.context.scene
s.frame_set(2160)
dtype=np.dtype([('slot','<u4'),('xyz','<f4',(3,3))])
def export(name,surfaces):
    lengths=sum(len(k[1]) for k in surfaces)
    stream=np.empty(lengths,dtype)
    offset=0
    for points,ids in surfaces:
        n=len(ids)
        assert n and ids.max()<12 and ids.min()>=0
        stream['slot'][offset:offset+n]=ids
        stream['xyz'][offset:offset+n]=points[:,::-1]*100.
        offset+=n
    assert np.isfinite(stream['xyz']).all() and offset==lengths
    stream.tofile(out/(name+'.meshbin'))
    print('RELAY_EXPORT',name,offset,flush=True)
def surface(o,matrix):
    m=o.data
    slots=np.array([mat.get('slot',6) for mat in m.materials],dtype=np.int32)
    p=np.empty((len(m.vertices),3),'f')
    m.vertices.foreach_get('co',p.ravel())
    mesh=np.empty((len(m.loop_triangles),3),'i')
    m.loop_triangles.foreach_get('vertices',mesh.ravel())
    ids=np.empty(len(mesh),'i')
    m.loop_triangles.foreach_get('material_index',ids)
    A=np.array(matrix,dtype='d')
    assert np.linalg.det(A[:3,:3])>.999
    pts=p@A[:3,:3].T+A[:3,3]
    return pts[mesh].astype('f'),slots[ids]
# launch_skin strips the twenty-four original fixed starboard leaves and the
# six port roots, keeping the flight registry and its unique stencil.
import ShipSkin
ShipSkin.datum8=datum8
fixed=launch_skin(root,bpy)[:1];templates={}
counts={'movable':0,'permanent':0,'panels':0,'devices':0}
for o in s.objects:
    if o.type!='MESH' or o.hide_render:continue
    if 'Wing side' in o:
        i,j=o['Lane'],o['Bay']
        counts['panels']+=1
        if o['Wing side']<0 and j>i:
            key='SiteLeafRoot' if j==1 else 'SiteLeafCap' if j==7 else 'SiteLeafStripe' if j==4 else 'SiteLeaf'
            a=Matrix.Rotation(LEAF_PITCH[i],4,'X')@Matrix.Translation(tuple(-x for x in leaf_station(i,j)))@o.matrix_world
            pts,slots=surface(o,a)
            if key in templates:
                old,paint=templates[key]
                assert np.max(abs(pts-old))<.0001,(o.name,np.max(abs(pts-old)))
                # Minor service stripes differ by station in the close-up.
                assert set(np.unique(paint))==set(np.unique(slots)) or j in (2,3,4,5,6)
            else:templates[key]=pts,slots
            counts['movable']+=1
            continue
    if 'Sweep' in o and o['Sweep']!='CP' or 'Housing' in o or 'Relay exterior' in o:
        fixed.append(surface(o,o.matrix_world))
        counts['permanent']+=1
        counts['devices']+=int(o.get('Relay exterior',0))
assert len(templates)==4 and counts['movable']==18 and counts['panels']==48 and counts['devices']>=32,counts
for name,unit in templates.items():export(name,[unit])
export('SiteRelay',fixed)
print('RELAY_ORBIT_OK',counts)
