"""Re-open the packed master in factory Blender. Evaluate the deposited keys, not the authoring functions."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import bpy,sys,json,math
import numpy as np
from collections import defaultdict,Counter
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FramesPlan import manifest,verify
from ServicePlan import Yard,BLOCKS,block
from Propulsion import data as loadout
from FrameCut import span9
s=bpy.context.scene
def read(name):
    return json.loads(bpy.data.texts[name+'.json'].as_string())
def canonical(d):return json.loads(json.dumps(d))
sheet=read('Decks');yard=read('Services');engines=read('Propulsion')
live=Yard().build()
assert sheet==canonical(manifest()) and engines==canonical(loadout())
assert yard['nodes']==canonical(live.nodes) and yard['routes']==canonical(live.lines)
assert yard['doors']==canonical(live.doors) and yard['propulsion']==engines
assert yard['counts']==live.check()
print('CONNECTED',verify(sheet),len(live.nodes),len(live.lines))
assert s.frame_end==span9['assembly']*60==2160 and s.render.fps==60
assert len(s.view_layers)==4 and sum(l.use for l in s.view_layers)==1
print('IMAGES',[(im.name,bool(im.packed_file),im.filepath[:12]) for im in bpy.data.images if im.source=='FILE'])
assert not [im.name for im in bpy.data.images if im.source=='FILE' and (not im.packed_file or not im.filepath.replace(chr(92),'/').startswith('//Textures/'))]
rooms={o.get('ID'):o for o in s.objects if o.get('ID')}
assert set(rooms)==set(sheet['rooms'])
nodes=[o for o in s.objects if 'Travel (m)' in o]
cells=[o for o in nodes if o['Stage']=='Cell']
assert len(nodes)==73 and len(cells)==len(BLOCKS)
s.frame_set(2160)
for key,obj in rooms.items():
    r=sheet['rooms'][key]
    assert obj['Restore']==r['restore'] and obj.parent['Stage']=='D%02d'%r['deck']
    assert obj.parent.parent.name.split(' ')[0]==block(r['frame']-1),key
    assert any(c.type=='MESH' for c in obj.children)
    a,b=r['x']
    for c in obj.children:
        if c.type!='MESH':continue
        for x,y,z in c.bound_box:
            if not (a-.01<=x<=b+.01 and abs(y)<=15.62 and r['z']-.073<=z<=r['z']+(8.56 if r['system']=='J' else 4.214)):
                raise AssertionError(('BOUND',key,c.name,x,y,z))
embedded=defaultdict(list)
for part in s.objects:
    if part.type=='MESH' and part.get('Address'):embedded[part['Address']].append(part)
for key in live.lines:
    parts=embedded[key['id']]
    assert parts and all(not o.hide_render and o['System']==key['net'] and o['From']==key['src']
        and o['To']==key['dst'] and abs(o['OD m']-2*key['r'])<.00001 for o in parts),key['id']
    # Measure a ring in the actual mesh plane at both ports. This also
    # checks the transforms of the splitting sleeves and the movable CP171.
    clouds=[]
    for p in parts:
        tmp=np.empty((len(p.data.vertices),3),np.float32)
        p.data.vertices.foreach_get("co",tmp.ravel())
        mat=np.array(p.matrix_world)
        clouds.append(tmp@mat[:3,:3].T+mat[:3,3])
    cloud=np.vstack(clouds)
    for end in (key['src'],key['dst']):
        delta=cloud-np.asarray(live.nodes[end]['pos'])
        ring=delta[np.abs(np.linalg.norm(delta,axis=1)-key['r'])<.0006]
        assert len(ring)>=6 and np.linalg.norm(ring.mean(0))<.002,(key['id'],end,len(ring))
print('COUPLING FACES',len(live.lines)*2)
for kind,key,co,parent in live.doors:
    parts=embedded[key]
    assert len(parts)==1 and parts[0].get('System')=='HATCH',key
    assert parts[0].parent.parent.name.split(' ')[0]==parent,(key,parts[0].parent.name,parent)
print('PRESSURE ACCESS',Counter(k[0] for k in live.doors))
ports={o['Socket']:o for o in s.objects if 'Socket' in o}
assert len(ports)==18
for q in engines['main']+engines['thrusters']:
    i=q['id'];p=ports[i];node=yard['nodes'][i]
    datum=q.get('exit',q['at'])
    assert math.dist(p['Outlet'],datum)<.0001 and math.dist(node['outlet'],datum)<.0001
    assert abs(p['Capacity MN']-q['force']*1.e-6)<.0001
    if 'Exhaust' in p:
        assert math.dist(p['Feed'],node['pos'])<.0001 and math.dist(p['Exhaust'],q['axis'])<.0001
    assert p.matrix_world.translation.length<.0001
struts=Counter(o['Hardpoint'] for o in s.objects if 'Hardpoint' in o)
assert struts==Counter({q['id']:2 for q in engines['thrusters']})
joins=defaultdict(list)
for obj in s.objects:
    if 'Join' in obj:joins[obj['Join']].append(obj)
assert len(joins)==len(BLOCKS)-1
for seam,pair in joins.items():
    assert Counter(int(o['Face']) for o in pair)=={-1:3,1:3}
    assert len({o['Datum'] for o in pair})==1
    assert len({o.parent for o in pair})==2
    for p in pair:
        # Each module owns only its half of the sleeve during descent.
        vs=np.empty((len(p.data.vertices),3),np.float32)
        p.data.vertices.foreach_get('co',vs.ravel())
        reach=(vs[:,0]-p['Datum'])*p['Face']
        assert reach.min()>-.001 and reach.max()<3.8,(seam,p.name,reach.min(),reach.max())
print('INTERLOCKED',len(joins),'NOZZLES',len(ports),'struts',len(struts))
def curve(o,k=2,ch='location'):
    bag=o.animation_data.action.layers[0].strips[0].channelbags[0]
    return next(fc for fc in bag.fcurves if fc.data_path==ch and fc.array_index==k)
for obj in nodes:
    if not any(obj['Travel (m)']):
        assert obj.location.length<.0001
        continue
    for k,distance in enumerate(obj['Travel (m)']):
        fc=curve(obj,k)
        values=[p.co.y for p in fc.keyframe_points]
        assert abs(values[0]-distance)<.0001 and abs(values[-1])<.0001
        assert all(abs(p)>=abs(q)-.0001 for p,q in zip(values,values[1:]))
        if obj in cells:assert not (k==1 and distance!=0)
# Axial reservation is monotonic during the lift. Verify all nine shoes
# clear before the opposing flanges cross the 0.6 m separation threshold.
cells.sort(key=lambda c:c['Centreline'])
for frame in range(562,938):
    for p,q in zip(cells,cells[1:]):
        dx=curve(q,0).evaluate(frame)-curve(p,0).evaluate(frame)
        assert dx>=-.0001,(p.name,q.name,frame,dx)
        if dx<.6:assert max(curve(c).evaluate(frame) for c in [p,q])<.001
print('LIFT LANES',len(cells),'pressure modules clear to pull in')
leaves=[o for o in s.objects if o.name.startswith('07-08-X / pressure leaf')]
assert len(leaves)==2
for frame in (1,1129,1206,1268,1352,1436,1513,2160):
    s.frame_set(frame)
    count=sum(o.location.length<.001 for o in nodes)
    if frame==2160:assert count==len(nodes)
    if frame==1513:assert all(o.location.length<.001 for o in cells)
    if frame==1352:assert all(o.location.length<.001 for o in leaves)
    if frame==1436:assert sorted(round(o.location.y,2) for o in leaves)==[-1.54,1.54]
    slide=s.objects['CP171 / transfer stem']
    lock=s.objects['CP171 / keyed dogs']
    if frame==1129:assert slide.location.x<-1.4
    if frame>=1206:assert abs(slide.location.x)<.001
    if frame>=1268:assert abs(lock.rotation_euler.x-.702)<.001
# At every pair of consecutive exposures in a given shot the camera must
# advance at fixed speed. Cuts do not count as a velocity.
camera=np.array([[p.co.y for p in curve(s.camera,j).keyframe_points] for j in range(3)]).T
assert camera.shape==(2160,3)
cuts=sorted(k.frame-1 for k in s.timeline_markers if k.name[0].isnumeric())+[2160]
assert len(cuts)==13
for a,b in zip(cuts,cuts[1:]):
    speed=np.linalg.norm(np.diff(camera[a:b],axis=0),axis=1)
    assert speed.min()>0 and speed.max()-speed.min()<.00034,(a,speed.min(),speed.max())
print('CAMERA',len(cuts)-1,'constant speed moves, 2160 samples')
print('WORKS_OK',len(rooms),len(s.objects),sum(len(o.data.polygons) for o in s.objects if o.type=='MESH'))
