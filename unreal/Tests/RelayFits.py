"""Replay the two close-up assemblies in factory Blender on the packed master.

Every integer exposure is evaluated. Static triangles and rigid tools are
queried in world metres, with render bevels enabled for the meshes being
moved. Contact inside a welded subassembly is not a collision. Each radiator
is checked against all five others, the fittings and the flight skin.
Run with -- <output.json> [--quick]. Geometry is never written to the scene.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
from mathutils.bvhtree import BVHTree
import bpy, json, numpy as np, sys, time, collections
cmd=sys.argv[sys.argv.index('--')+1:]
quick='--quick' in cmd
s=bpy.context.scene
s.frame_set(2160)
assert s.frame_end==2160 and s.render.fps==60
moving=[o for o in s.objects if o.type=='MESH' and 'Sweep' in o]
swivels=[o for o in s.objects if 'Survey' in o and o.name.startswith('Swivel / ')]
assert len(swivels)==6
units={p['Survey']:p for p in swivels}
assert set(units)==set(q+str(j) for q in 'PS' for j in range(1,4))
assert len(moving)==62
sleeve=s.objects['CP171 / transfer stem'];bayonet=s.objects['CP171 / keyed dogs']
data={};tree={};bounds={};report=[]
def getshape(o):
    if o in data:return data[o]
    src=o.evaluated_get(bpy.context.evaluated_depsgraph_get())
    m=src.data
    p=np.empty((len(m.vertices),3),'f')
    m.vertices.foreach_get('co',p.ravel())
    a=np.empty((len(m.loop_triangles),3),'i')
    m.loop_triangles.foreach_get('vertices',a.ravel())
    data[o]=p,a.tolist()
    return data[o]
def world(o,p):
    a=np.array(o.matrix_world,'f')
    return p@a[:3,:3].T+a[:3,3]
def box(o):
    p=world(o,np.array(o.bound_box,'f'))
    return p.min(axis=0)-.001,p.max(axis=0)+.001
def touches(A,B):
    return A[1][0]>=B[0][0] and B[1][0]>=A[0][0] and A[1][1]>=B[0][1] and B[1][1]>=A[0][1] and A[1][2]>=B[0][2] and B[1][2]>=A[0][2]
def sample(o):
    now=bytes(np.asarray(o.matrix_world,'f'))
    if o not in tree or tree[o][0]!=now:
        p,f=getshape(o)
        tree[o]=now,BVHTree.FromPolygons(world(o,p).tolist(),f,all_triangles=True)
    return tree[o][1]
def test(label,a,b,parts,zone):
    global data,tree
    data={};tree={}
    s.frame_set(a)
    allparts=[o for o in s.objects if o.type=='MESH' and len(o.data.vertices) and not o.hide_render]
    fixed=[o for o in allparts if o not in moving and touches(box(o),zone)]
    fixtures=[o for o in fixed if o.animation_data or (o.parent and o.parent.animation_data)]
    fixedboxes={q:box(q) for q in fixed}
    assert all(q in allparts for q in parts)
    if label=='hinge':
        assert sum('Housing' in q for q in fixed)==6
        assert sum(q.name.startswith('Flight skin') for q in fixed)>=4
        assert sum(q.name.startswith(('HOT','COLD')) and 'RAD' in q.name for q in fixed)==12
    else:assert s.objects['CP171 / pressure-seat and sensor'] in fixed
    # Tests only consider collisions between independently moving parts.
    pairs=[(m,f) for m in parts for f in fixed]
    pairs.extend((m,n) for j,m in enumerate(parts) for n in parts[j+1:]
                 if m['Sweep']!=n['Sweep'] or label=='coupling')
    start=time.perf_counter()
    poses=[];hits=[];checked=0
    ticks=list(range(a,b+1))
    if quick:ticks=sorted(set(ticks[::24]+[a,b]))
    for f in ticks:
        s.frame_set(f)
        assert not any(q.hide_render for q in parts)
        if label=='coupling':
            assert abs(bayonet.location.x-sleeve.location.x)<1.e-5
            assert abs(bayonet.rotation_euler.x)<1.e-5 or abs(sleeve.location.x)<1.e-5
            poses.append((sleeve.location.x,bayonet.rotation_euler.x))
        else:
            assert all((q.matrix_world.translation-q.location).length<.0002 for q in swivels)
            poses.append(tuple(abs(units[u].rotation_euler.x) for u in sorted(units)))
        boxes={**fixedboxes,**{q:box(q) for q in parts+fixtures}}
        for m,n in pairs:
            if not touches(boxes[m],boxes[n]):continue
            hit=sample(m).overlap(sample(n))
            checked+=1
            if hit:
                hits.append((f,m.name,n.name,len(hit)))
                if len(hits)<6:print('INTERSECTION',hits[-1],flush=True)
        if (f-a)%24==0:print(label,'frame',f,'tests',checked,'contacts',len(hits),round(time.perf_counter()-start,2),flush=True)
    poses=np.array(poses)
    if label=='coupling':
        assert poses[0,0]<-1.5 and abs(poses[-1,0])<1.e-5
        assert abs(poses[-1,1]-.702)<1.e-5 and np.min(np.diff(poses,axis=0))>=-1.e-5
    else:
        assert np.min(poses[0]-poses[-1])>.36 and np.max(np.diff(poses,axis=0))<.0001
    report.append(dict(test=label,first=a,last=b,frames=len(ticks),moving=len(parts),obstacles=len(fixed),
        pairs=len(pairs),meshComparisons=checked,hits=hits,firstPose=poses[0].tolist(),lastPose=poses[-1].tolist()))
test('coupling',1117,1296,[sleeve,bayonet],((-99,-31,-17),(-85,-25,-11)))
test('hinge',1873,2016,[o for o in moving if o['Sweep']!='CP'],((-230,-172,9),(-89,172,153)))
Path(cmd[0]).write_text(json.dumps(report,indent=2),'utf8')
assert not any(k['hits'] for k in report),'Inspect the intersection report'
print('RELAY_FIT_OK',sum(k['frames'] for k in report),'frames',sum(k['meshComparisons'] for k in report),'overlap queries')
