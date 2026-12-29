"""Offline continuity checks for Kepler Yard. No UE, plates, GPU or user save needed."""
# SPDX-License-Identifier: MIT
from pathlib import Path
import numpy as np
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'Art/Prologue'))
from Descent import AT_REST, GROUND_CUT, STOP_TIME, attitude, audit_motion, rotation8
from Edit import length
from PassagePlan import audit_passage, passage, cart, HALT, START, GO, CLEAR, PARK
from PrismReel import segments, times, flatten, length as presentation_length
from Watchdog import RESUME, CONTACTS, observe, latch, Reading

def mesh(name):
    f = root / 'Content/Geometry' / ('Site' + name + '.meshbin')
    assert f.stat().st_size % 40 == 0, name
    data = np.fromfile(f, dtype=[('slot','<u4'),('p','<f4',(3,3))])
    assert len(data) and np.max(data['slot']) < 12 and np.isfinite(data['p']).all(), name
    return data

def test_rig():
    intact, breach, shore = map(mesh, ['PumpFace','PumpBreach','GroundBreach'])
    assert not np.array_equal(intact, breach)
    assert np.count_nonzero(intact['slot']==7)>0
    assert np.count_nonzero(breach['slot']==7)==0
    # All seven spall marks and the pump core retain their exact pose.
    assert np.array_equal(breach['slot'], shore['slot'])
    pose = rotation8(attitude(STOP_TIME))
    delta = np.abs((breach['p'] @ pose.T + AT_REST*100) - shore['p'])
    assert delta.max() < .015, delta.max()
    # The new flight outdrives use the existing wreck transform. Check the
    # underside against the same terrain chart before keeping the contact cache.
    from ContactTrace import ground
    from Descent import origin8
    import json
    survey=root/'Saved/Reel/KeplerContact.json'
    if survey.exists():
        height=json.loads(survey.read_text('utf8'))['height']
        jets=np.unique(mesh('RCS')['p'].reshape(-1,3),axis=0)*.01
        low=10000.
        for sec in np.linspace(-1.,0.,61):
            loc=jets@rotation8(attitude(sec)).T+origin8(sec,height)
            low=min(low,float(np.min(loc[:,2]-ground(loc[:,0],loc[:,1]))))
        assert low>0.,low
        rest=jets@pose.T+AT_REST
        fraction=float(np.mean(rest[:,2]>ground(rest[:,0],rest[:,1])))
        assert .35<fraction<.7,fraction
        print('RCS landing',round(low,3),'m clearance at hull contact',round(fraction,4),'exposed at rest')
    terrain = mesh('Icefall')
    assert 40000<len(terrain)<50000 and {0,2,5,6,11}.issubset(set(terrain['slot'].tolist()))
    assert -1200 < terrain['p'][:,:,2].min() < 0 < terrain['p'][:,:,2].max() < 1400
    # Verify the tags seen during playback and in the text-only reader.
    # The bay art is numbered independently of the passenger manifest.
    cues = [(' '.join(tag.split()),zh,en) for i,a,b,tag,zh,en in flatten() if i==1 and tag.startswith('BAY')]
    assert [tag for tag,zh,en in cues]==['BAY / 065 · 069','BAY / 073']
    assert cues[0][1]=='沈牧。叶乔。' and cues[0][2]=='Mu Shen. Qiao Ye.'
    assert '贺岚' in cues[1][1] and 'Lan He' in cues[1][2]
    bins = [mesh('Bay%03d'%n) for n in (65,69,73)]
    assert len({m.tobytes() for m in bins})==3
    for name,low,high in [('Cradle',310,330),('Cleaner',80,91)]:
        kit = mesh(name)
        assert 0 <= kit['p'][:,:,2].min() < 2 and low < kit['p'][:,:,2].max() < high
        assert set([1,2,6,7]).issubset(set(kit['slot'].tolist()))
    assert 5.15 < mesh('Needle')['p'][:,:,0].max() < 6.35
    print('HARDWARE', len(intact), len(breach), len(terrain), 'pose error %.6f cm'%delta.max())

def test_foreground():
    from Descent import graze_eye
    from Flyby import passing_stone
    # Outboard crossing from the wide-shot seed. The flight vector stays
    # fixed in world space. Solve the foreground silhouette in the actual
    # 2.39 gate with the moving optical axis and camera roll.
    start=(-736.50787456,0.,4.53610186)
    v=np.array([-93.86965054,56.74329384,-10.43648])
    at=15.34400057
    p,r,hero=passing_stone(start,v,at,8.51484272,graze_eye,12.)
    assert hero and 1.<r<1.5
    distant=(5300.,0.,60.)
    assert passing_stone(distant,v,at,8.,graze_eye,12.)==(distant,8.,False)
    traced=[]
    xyz=[]
    for frame in range(720):
        t=frame/60.
        eye,aim,mm,roll=graze_eye(t)
        center=np.array(p)+(t-at)*v
        xyz.append(center)
        axis=np.array(aim)-eye
        axis/=np.linalg.norm(axis)
        right=np.cross(axis,[0,0,1])
        right/=np.linalg.norm(right)
        up=np.cross(right,axis)
        a=np.radians(roll)
        right,up=right*np.cos(a)+up*np.sin(a), up*np.cos(a)-right*np.sin(a)
        d=center-eye
        depth=d@axis
        if depth<=0:continue
        pixels=3840*mm/(36*depth)
        x,y=1920+(d@right)*pixels,804-(d@up)*pixels
        extent=r*1.9*pixels
        if -extent<=x<=3840+extent and -extent<=y<=1608+extent:
            traced.append((frame+1,x,y,extent))
    assert np.max(np.abs(np.diff(xyz,axis=0)*60.-v)) < 1.e-7
    assert 45<len(traced)<76
    assert all(a[1]>b[1] for a,b in zip(traced,traced[1:]))
    assert max(2*q[3] for q in traced)<432
    assert all(q[2]+q[3]<550 for q in traced)
    print('FOREGROUND',traced[0][0],traced[-1][0],round(r,4),'nominal radius m')


def test_interlock():
    audit_passage()
    # Consecutive camera samples in the two independent scene files.
    t0 = float(length['crossing'])
    assert t0==13. and t0+length['vault']==27.
    p0 = np.array(passage(t0-1./60)[0])
    p1 = np.array(passage(t0)[0])
    p2 = np.array(passage(t0+1./60)[0])
    assert np.linalg.norm(60*(p1-p0)-60*(p2-p1))<.003
    assert np.linalg.norm(p1-p0)<.022 and abs((p1-p0)[0]*60-1.276)<1.e-7
    assert HALT < START < GO < CLEAR < t0 < PARK
    assert cart(HALT)[:2]==cart(GO-.01)[:2]
    assert cart(PARK+.2)[:2]==cart(PARK+6)[:2]
    print('INTERLOCK', round(START,3), 'camera splice step', round(np.linalg.norm(p1-p0),6),'m')

def test_commissioning():
    # Recover the production cues without executing a Blender scene or
    # regenerating the console movies. The ledger indexes by system while
    # the prism indexes by the order of the incoming signals.
    import ast
    def fields(path,*names):
        doc=ast.parse((root/path).read_text('utf8'))
        values={target.id:ast.literal_eval(row.value) for row in doc.body
                if isinstance(row,ast.Assign) for target in row.targets
                if isinstance(target,ast.Name) and target.id in names}
        return tuple(values[n] for n in names)
    (stages,received)=fields('Art/Prologue/BootDisplay.py','STAGES','ARRIVE')
    (arrivals,order,clock)=fields('Art/Prologue/FirstLight.py','ARRIVALS','order','LOCK')
    (holds,replies)=fields('Audio/KeplerMix.py','YARD_CONTACTS','YARD_RETURNS')
    from DockPlan import HOLD8
    assert holds[:2]==HOLD8
    assert stages[-1][0]<length['bootstrap']+length['genesis']+length['post']
    assert len(stages)==47 and [int(e[1]) for e in stages]==list(range(47))
    assert all(a[0]<b[0] for a,b in zip(stages,stages[1:]))
    assert sorted(order)==list(range(6))
    assert len(arrivals)==len(received)==len(replies)==6
    origin=length['foundry']+length['join']
    shift=length['bootstrap']
    for i,k in enumerate(order):
        assert abs(arrivals[i]+shift-received[k])<1.e-6
        assert abs(stages[32+i][0]-received[k])<1.e-6
        assert abs(origin+received[k]-replies[i])<1.e-6
    assert abs(clock+shift-stages[38][0])<1.e-6
    assert [j for j,*_ in flatten()].count(0)==6
    assert abs(origin+clock+shift-27.5)<1.e-6
    print('COMMISSIONING',len(stages),'states, six paths, six score returns, lock',clock+origin+shift)


def test_handover():
    assert len(segments)==6 and times==[58,56,64,28,25,55] and sum(times)==286
    assert len([shot for _,shots in segments for shot in shots])==26
    assert len(list(flatten()))==42
    assert all(abs(RESUME-hit)>.1 for hit in CONTACTS)
    assert latch(lambda t: Reading(2.8,1.2,.6,1.14)) is None
    assert latch(lambda t: Reading(1.2,1.2,1.8,1.14)) is None
    assert latch(lambda t: Reading(2.8,1.2,1.8,1.)) is None
    assert latch(lambda t: Reading(2.8,1.2,1.8 if 5<t<5.6 else .1,1.14)) is None
    assert latch(lambda t: Reading(2.8,1.2,1.8 if t<.5 or t>=1 else .1,1.14))==1.7
    assert latch(lambda t: Reading(2.8,1.2,1.8,1.14 if t<.5 or t>=1 else .8))==1.7
    assert observe(RESUME)==Reading(2.8,1.2,1.8,1.14)
    assert not observe(CONTACTS[2]-1/60).shock and observe(CONTACTS[2]).shock
    assert .7-1.e-7 <= RESUME-CONTACTS[2] <= .7+1/60
    start = sum(times[:2]) + sum(presentation_length[k] for k in segments[2][1][:3])
    assert 161.08<start+RESUME<161.09
    assert abs(presentation_length['coast']+length['bowshock']+GROUND_CUT-28.32)<.00001
    print('HANDOVER', round(start+RESUME,4),'s    first ice contact',GROUND_CUT,'s in strikeice')

if __name__=='__main__':
    test_rig()
    test_foreground()
    test_interlock()
    test_commissioning()
    test_handover()
    print('DOLLIES', audit_motion())
    print('KEPLER_CONTINUITY_OK')
