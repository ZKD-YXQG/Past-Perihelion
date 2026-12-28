"""Extract the sectional instrument from the packed total assembly.
Run offline Blender on Asteria-Assembly.blend with --disable-autoexec.
No GPU dependencies. Each compressed tray can be streamed independently.
"""
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys,struct,json,zlib,bpy,math
from collections import defaultdict,Counter
from mathutils import Vector as V
import numpy as np
arts=Path(__file__).resolve().parent
sys.path.insert(0,str(arts))
from ServicePlan import Yard,rounded_route
from Propulsion import data as loadout
root=arts.parents[1]
s=bpy.context.scene
assert s.frame_end==2160
s.frame_set(s.frame_end)
plan=Yard().build()
assert json.loads(bpy.data.texts['Services.json'].as_string())['routes']==json.loads(json.dumps(plan.lines))
assert json.loads(bpy.data.texts['Propulsion.json'].as_string())==json.loads(json.dumps(loadout()))
# Stream IDs are stable and mirrored in PrismWorks.cpp.
sections='Frame Cells Engines Pods Power Feed Trim Cooling Air Wings'.split()
streams=sections+['Loom','Mainline','Attitude','Transfer','Circulation']+['D%02d'%d for d in range(5,11)]+['Reactor','Feed pump']
channel={'FUEL':1,'MASS':1,'PRESS':1,'ELEC':0,'DATA':0,'RCS':2,'HOT':3,'COLD':3,'WATER':4,'AIR':4,'EXHAUST':4}
fixed={'KEEL':0,'FRAME':0,'JACKET':1,'HAB':1,'MAIN':2,'POD':3,'FIN':9}
dest=defaultdict(list)
table=np.dtype([('slot','<u4'),('p','<f4',(3,3))])
def slot(m):
    if not m:return 0
    if 'slot' in m:return int(m['slot'])
    # Match the special room finishes to the smaller runtime coating library.
    name=m.name.lower()
    for code,ink in ((3,'amber oxide'),(10,'amber'),(10,'light'),(7,'cyan'),(7,'strip light'),(7,'infirmary'),
        (2,'micaceous'),(2,'seed '),(1,'pale '),(1,'seal'),(8,'steel'),(3,'oxide'),(6,'graphite'),
        (11,'glass'),(1,'linen'),(3,'thermal'),(3,'brass'),(7,'indicator'),(7,'checks')):
        if ink in name:return code
    r,g,b,_=m.diffuse_color
    if r>g*1.6:return 3
    if g>r*1.65:return 2
    if min(r,g,b)>.5:return 1
    return 8 if max(r,g,b)>.3 else 0
def emit(ix,p,ids):
    if len(p)==0:return
    data=np.empty(len(p),table)
    data['slot']=ids
    data['p']=p[:,::-1,:]*100.
    dest[ix].append(data)
def part(o):
    sysname=o.get('System')
    if 'From' in o or sysname in (None,'SKIN'):return
    if o.name.startswith(('LOCK-P /','BAY-P /')):return 1
    device=o.get('Supports') or o.name.split(' / ')[0]
    if device in ('RX-P','RX-S','GEN-P','GEN-S'):return 21
    if device in ('TURBO-P','TURBO-S'):return 22
    if 'Load' in o:sysname=o['Load']
    if sysname in fixed:return fixed[sysname]
    if sysname in channel:return 4+channel[sysname]
    if sysname in ('INTERIOR','HATCH'):
        node=o.parent
        while node:
            if 'Station' in node:return 15+int(node['Stage'][1:])-5
            node=node.parent
        return
    raise ValueError((o.name,sysname))
def collect(o):
    ix=part(o)
    if ix is None or o.hide_render:return
    m=o.data
    if not m.polygons:return
    xyz=np.empty((len(m.vertices),3),'f')
    m.vertices.foreach_get('co',xyz.ravel())
    a=np.array(o.matrix_world,'f')
    xyz=xyz@a[:3,:3].T+a[:3,3]
    indices=np.empty((len(m.loop_triangles),3),'i')
    mids=np.empty(len(indices),'i')
    m.loop_triangles.foreach_get('vertices',indices.ravel())
    m.loop_triangles.foreach_get('material_index',mids)
    tags=np.asarray([slot(mat) for mat in m.materials],dtype='uint32')[mids]
    if np.linalg.det(a[:3,:3])<0:indices=indices[:,::-1]
    # A small spatial weld discards subpixel fillets. Use the mean of each
    # bucket, never round a whole engine or exaggerate an individual radius.
    pitch=(.063 if 15<=ix<=20 else .308 if ix==2 else .178 if ix!=9 else .078)
    if len(xyz)>40:
        _,hashes=np.unique(np.round(xyz/pitch).astype('i'),axis=0,return_inverse=True)
        hashes=hashes.reshape(-1)
        count=np.bincount(hashes)
        xyz=np.stack([np.bincount(hashes,x)/count for x in xyz.T],axis=1).astype('f')
        indices=hashes[indices]
    verts=xyz[indices]
    norm=np.cross(verts[:,1]-verts[:,0],verts[:,2]-verts[:,0])
    mask=np.einsum('ij,ij->i',norm,norm)>1.e-9
    emit(ix,verts[mask],tags[mask])
    # The open D08 gallery looks down at the D09 slip. Display the dock
    # furniture and its floor under the opening, without a duplicate roof.
    if ix==19:
        if o.name.startswith('09-13-P /'):emit(18,verts[mask],tags[mask])
        if o.name.startswith('09-13 / Tunnels'):
            centres=verts.mean(axis=1)
            lo=(centres[:,1]<-.57)&(centres[:,2]<-4.46)
            emit(18,verts[mask&lo],tags[mask&lo])
for obj in s.objects:
    if obj.type=='MESH':collect(obj)
# Re-sweep the deposited centreline, without the bolts and optical seam beads.
# Selecting a service circuit recolours only the pipe shell, never the machine.
def pipe(edge):
    pts=list(map(V,rounded_route(edge['path'],edge['r'])))
    net=edge['net'];rad=edge['r']
    sides=6 if rad<.22 else 9
    frames=[]
    for j,p in enumerate(pts):
        t=((p-pts[j-1]).normalized() if j else V())+((pts[j+1]-p).normalized() if j+1<len(pts) else V())
        t.normalize()
        if not j:u=t.orthogonal().normalized()
        else:u=(prev.rotation_difference(t)@u).normalized()
        v=t.cross(u);prev=t
        frames.append([p+(u*math.cos(i*math.tau/sides)+v*math.sin(i*math.tau/sides))*rad for i in range(sides)])
    tris=[]
    for one,two in zip(frames,frames[1:]):
        for j in range(sides):
            k=(j+1)%sides
            tris.extend(((one[j],one[k],two[k]),(one[j],two[k],two[j])))
    for j in range(1,sides-1):
        tris.extend(((frames[0][0],frames[0][j+1],frames[0][j]),(frames[-1][0],frames[-1][j],frames[-1][j+1])))
    code={'ELEC':10,'DATA':7,'MASS':10,'FUEL':4,'PRESS':7,'RCS':10,'HOT':4,'COLD':7,'WATER':7,'AIR':10,'EXHAUST':4}[net]
    emit(10+channel[net],np.array(tris,'f'),code)
for edge in plan.lines:pipe(edge)
packed=bytearray(b'PPSYS010'+struct.pack('<2I',len(streams),len(plan.lines)))
summary={}
for i,name in enumerate(streams):
    surface=np.concatenate(dest[i])
    assert len(surface)>32 and surface.nbytes<=16000000
    assert surface['slot'].max()<=11 and np.isfinite(surface['p']).all()
    assert np.abs(surface['p']).max()<30000,(name,surface['p'].max(),surface['p'].min())
    compressed=zlib.compress(surface.tobytes(),6)
    packed.extend(struct.pack('<3I',i,surface.nbytes,len(compressed)))
    packed.extend(compressed)
    print('TRAY',i,name,len(surface),len(compressed),flush=True)
    summary[name]=len(surface)
out=root/'Content/Geometry/SiteWorks.pmesh'
tmp=out.with_suffix('.part')
tmp.write_bytes(packed)
tmp.replace(out)
print('WORKS_LIBRARY',len(streams),len(packed),sum(summary.values()))
