"""Prove the rechaptered bridge, wake signal and entry use a coherent clock."""
# SPDX-License-Identifier: MIT
import sys
from pathlib import Path
import numpy as np
script=Path(__file__).resolve().parents[1]/'Art/Prologue'
sys.path.insert(0,str(script))
from PrismReel import segments,length,camera_source,flatten
from FrameCut import span9
from WakeClock import ACQUIRE, STRIKE, BUS, SUNRISE
from Watchdog import ONLINE, RESUME, CONTACTS, observe, AUTHORITY
from Descent import transfer_eye,flight_eye,drift_seconds,coast_bank,attitude,ENTRY

def verify():
    negative={}
    heads={}
    t=0
    for _,reel in segments:
        for key in reel:
            camera,start=camera_source(key)
            heads[key]=t
            n=length[key]*60
            negative.setdefault(camera,[]).extend(range(start,start+n))
            t+=n
    assert len(negative)==25 and len(heads)==26 and t==17160
    for key,frames in negative.items():
        assert list(range(60*span9.get(key,length[key])))==frames,key
    assert heads['answer']==heads['sentience']+480==heads['interrupt']+960
    clock=lambda name,seconds:heads[name]/60+seconds
    load=clock('interrupt',CONTACTS[2])
    alive=clock('answer',ONLINE-8)
    latch=clock('interrupt',RESUME)
    hit,accept,light=[clock('sentience',x) for x in (STRIKE,ACQUIRE,SUNRISE)]
    gates=[clock('sentience',x) for x in BUS]
    assert load+.7<=latch<hit<accept<gates[0]<gates[-1]<light<alive
    assert clock('genesis',length['genesis'])<load
    assert clock('coast',14)==clock('bowshock',0)
    for u,v in zip(transfer_eye(14),flight_eye(0)):
        assert np.allclose(u,v,atol=1e-8,rtol=0.)
    h=1./60
    a=(np.asarray(transfer_eye(14)[0])-transfer_eye(14-h)[0])/h
    b=(np.asarray(flight_eye(h)[0])-flight_eye(0)[0])/h
    assert np.linalg.norm(b-a)<.057
    x=(np.array(coast_bank(drift_seconds(14)))-coast_bank(drift_seconds(14-h)))/h
    y=(np.array(attitude(-ENTRY+h))-attitude(-ENTRY))/h
    assert np.linalg.norm(x-y)<.0005
    cues=list(flatten())
    assert len(cues)==42
    for group,start,end,tag,zh,en in cues:
        # Neither the captioned projection nor the log should flash a sentence
        # before there is time to read it. Ignore spacing in Chinese telemetry.
        assert end-start>=1.65 and len(zh.replace(' ',''))<=8*(end-start) and len(en)<=20*(end-start),tag
    by_tag={tag.split('/')[-1].strip():a-(heads['interrupt']/60-heads['limb']/60)
            for i,a,b,tag,zh,en in cues if i==2}
    recharge=observe(by_tag['RECHARGE'])
    assert (recharge.window,recharge.recharge)==(1.2,2.8)
    assert (observe(by_tag['LIMIT']).turn,AUTHORITY)==(1.8,.6)
    assert RESUME<=by_tag['HANDOVER']<8 and 8+ACQUIRE<=by_tag['WAKE PULSE']<8+BUS[0]
    assert by_tag['HANDOFF']>=8+ONLINE
    report=dict(trip=load,wake=latch,hit=hit,pulse=accept,lit=light,authorized=alive)
    print('RELAY_CUTS_OK 17160 frames, 25 negatives, 26 sections, all exposures exactly once')
    print('BRIDGE_CLOCK', {k:round(v,4) for k,v in report.items()})
    print('ENTRY_JOIN',round(float(np.linalg.norm(a-b)),5),'m/s delta,',
          round(float(np.linalg.norm(x-y)),7),'rad/s angular delta')

if __name__=='__main__':verify()
