"""Sample assembly clearances in the packed production scene with Blender.

Run in background with the packed .blend open, auto-exec disabled. This checks
the base meshes of the moving groups against the earlier build, not skinning,
bolt depth, welding tools, bevel modifiers or every possible triangle pair.
A positive result marks a group for review and includes the two part names.
The test never writes the scene.
"""
# SPDX-License-Identifier: MIT
import bpy
import numpy as np
import itertools, collections, math, sys, json
from pathlib import Path
from mathutils.bvhtree import BVHTree

scene=bpy.context.scene
scene.frame_set(2160)
axes={ob.name:ob for ob in scene.objects if 'Travel (m)' in ob}
groups=collections.defaultdict(list)
parts={}
data={}
counts=collections.Counter()
report=[]

def parent(ob):
    while ob:
        if ob.name in axes:return ob.name
        ob=ob.parent

def curves(ob):
    if not any(ob['Travel (m)']):return [None]*3
    key=ob.animation_data.action.layers[0].strips[0].channelbags[0]
    return [next(f for f in key.fcurves if f.data_path=='location' and f.array_index==axis) for axis in range(3)]

for key,ob in axes.items():
    data[key]=curves(ob)
for ob in scene.objects:
    if ob.type!='MESH' or ob.hide_render or not len(ob.data.polygons):continue
    key=parent(ob)
    if not key:continue
    v=np.empty((len(ob.data.vertices),3),'f')
    ob.data.vertices.foreach_get("co",v.ravel())
    mat=np.array(ob.matrix_world,dtype='f')
    v=v@mat[:3,:3].T+mat[:3,3]
    tri=np.empty((len(ob.data.loop_triangles),3),np.int32)
    ob.data.loop_triangles.foreach_get("vertices",tri.ravel())
    parts[ob.name]=(v,tri,v.min(axis=0),v.max(axis=0))
    groups[key].append(ob.name)

def travel(key,frames):
    points=np.zeros((len(frames),3),'f')
    while key in axes:
        for i,fc in enumerate(data[key]):
            if fc is not None:points[:,i]+=[fc.evaluate(float(t)) for t in frames]
        q=axes[key].parent
        if not q:break
        key=q.name
    return points

def cloud(keys):
    return [part for key in keys for part in groups[key]]
def bounds(seq):
    return np.min([parts[k][2] for k in seq],axis=0),np.max([parts[k][3] for k in seq],axis=0)
def window(seq,lo,hi):
    verts=[];faces=[];offset=0;labels=[];ends=[];n=0
    for name in seq:
        v,f,a,b=parts[name]
        if (b<lo).any() or (a>hi).any():continue
        mask=(v[f].min(axis=1)<=hi).all(axis=1)&(v[f].max(axis=1)>=lo).all(axis=1)
        if not mask.any():continue
        idx,inverse=np.unique(f[mask].reshape(-1),return_inverse=True)
        verts.append(v[idx]);faces.append(inverse.reshape(-1,3).astype(np.int32)+offset)
        offset+=len(idx);n+=int(mask.sum());ends.append(n);labels.append(name)
    if not verts:return
    return np.vstack(verts),np.vstack(faces).tolist(),lambda row:labels[np.searchsorted(ends,row,side='right')]

def probe(tag,left,right,frames,relative=None,override=None):
    group=left[0]
    a=cloud(left) if override is None else left
    assert a and right,(tag,group)
    moves=travel(group,frames) if override is None else override
    if override is None:
        for k in left[1:]:assert np.max(np.abs(moves-travel(k,frames)))<.001,(group,k)
    if relative:moves-=travel(relative,frames)
    lo=moves.min(axis=0)-.001
    hi=moves.max(axis=0)+.001
    amin,amax=bounds(a)
    b=window(right,amin+lo,amax+hi)
    hits=[];failure=collections.Counter()
    if b:
        bv,bf,bkey=b
        region=window(a,bv.min(axis=0)-hi,bv.max(axis=0)-lo)
        if region:
            av,af,akey=region
            context=BVHTree.FromPolygons(bv.tolist(),bf,all_triangles=True)
            for frame,disp in zip(frames,moves):
                test=BVHTree.FromPolygons((av+disp).tolist(),af,all_triangles=True)
                overlap=test.overlap(context)
                if overlap:
                    hits.append([int(frame),len(overlap)])
                    for u,v in overlap[:1000]:failure[(akey(u),bkey(v))]+=1
    report.append(dict(part=group,stage=tag,frames=list(map(int,frames)),hits=hits,contacts=failure.most_common(4)))
    counts[tag]+=1
    print('CHECK' if hits else 'CLEAR',tag,group,len(frames),hits[:3],failure.most_common(2),flush=True)

def select(*stages):
    return [k for k,q in axes.items() if q['Stage'] in stages]

def sample(keys,number=15):
    base=axes[keys[0]]
    first=math.floor(base['Move in']*60)+1
    last=math.ceil(base['Seated']*60)+1
    # The last few millimetres are especially sensitive at bearing faces.
    return np.unique(np.r_[np.rint(np.linspace(first,last,number)).astype(int),last-2,last-1,last])

def system(name):
    return scene.objects[name].get('System','')
plates=select('Skin')
tail=[k for k in plates if k.endswith('/ shell 01')]
spine=select('Cell')
spine.sort(key=lambda k:axes[k]['Centreline'])
drives=select('Drive')
machines=select('Plant','Storage','Ecology')
keel=[p for p in cloud(select('Keel')) if system(p) in ('KEEL','FRAME') and 'REG' not in p]
# Late buses are installed after the jackets enter their pockets.
late=[p for p in cloud(select('Rest')) if system(p) not in ('HOT','COLD','POD','RCS','ELEC') and 'Radiator / pivot' not in p]
assert len(drives)==6 and len(spine)==9 and len(machines)==14 and len(plates)==22 and len(tail)==2
for k in drives:
    probe('drive-cradle',[k],keel+cloud(tail),sample([k],22))
for u,v in itertools.combinations(drives,2):
    probe('drive-pair',[u],groups[v],np.arange(217,538,9),v)
for k in spine:
    probe('pressure-keel',[k],keel+cloud(drives+tail),sample([k],22))
for u,v in zip(spine,spine[1:]):
    # Stop before clamping, when contact at opposing load faces is expected.
    frames=np.arange(577,944,3)
    gap=travel(v,frames)[:,0]-travel(u,frames)[:,0]
    probe('pressure-gap',[v],groups[u],frames[gap>.035],u)
for side in ('P','S'):
    families=[[k for k in machines if k.endswith('-'+side+' / supply') and k.split('-')[0] in types]
              for types in [('RX','HX','T1','aux'),('T2',),('ENV',),('GROW',)]]
    assert list(map(len,families))==[4,1,1,1]
    for family in families:
        probe('plant-cradle',family,cloud(spine+drives)+keel,sample(family,16))
    for left,right in itertools.combinations(families,2):
        probe('adjacent-skids',left,cloud(right),np.arange(937,1111,5),right[0])
for k in plates:
    if k not in tail:probe('jacket',[k],cloud(spine+drives+machines)+keel+late,sample([k],16))
# Sample each real exposure of the two telescoping leaves. Geometry was
# collected with the leaves open, so subtract the final pose before motion.
doors=[p for p in parts if p.startswith('07-08-X / pressure leaf')]
assert len(doors)==2
frames=np.arange(1352,1437)
static=[p for p in cloud(spine+machines+select('Keel','Rest')) if p not in doors and bpy.data.objects[p].parent.name not in doors]
assemblies=[]
for key in doors:
    leaf=scene.objects[key]
    fc=next(f for f in leaf.animation_data.action.layers[0].strips[0].channelbags[0].fcurves if f.data_path=='location' and f.array_index==1)
    offset=np.array([[0,fc.evaluate(float(t))-leaf.location.y,0] for t in frames],'f')
    names=[key]+[p for p in parts if scene.objects[p].parent==leaf]
    assert len(names)==2
    probe('door-pocket',names,static,frames,override=offset)
    assemblies.append((names,offset))
probe('door-pair',assemblies[0][0],assemblies[1][0],frames,override=assemblies[0][1]-assemblies[1][1])
issues=[row for row in report if row['hits']]
print('ECHO_FITS',len(report),'pairs or group tests',sum(len(r['frames']) for r in report),'sampled positions',len(issues),'flagged',dict(counts),flush=True)
if '--' in sys.argv:
    out=Path(sys.argv[sys.argv.index('--')+1])
    if out.suffix!='.json':raise ValueError('expected new JSON receipt')
    with out.open('x',encoding='utf8') as f:json.dump(report,f,ensure_ascii=False,indent=1)
if issues:raise ValueError('Review the marked staging interfaces')
