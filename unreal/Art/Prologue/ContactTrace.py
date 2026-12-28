"""Sample the actual ship against the surveyed terrain before shooting.
Run this after Ark.py. Rebuilds only the local, deterministic collision cache.
"""
from pathlib import Path
import numpy as np
from Descent import AT_REST, RANGE, GROUND_CUT, STOP_TIME, attitude, rotation8, origin8, audit_motion
import hashlib,json,sys
here=Path(__file__).resolve().parent
root=here.parents[1]
shot='strikeice'
source=root/'Content/Geometry/ArkFlight.meshbin'
exec((here/'SiteDatum.py').read_text('utf8'))

def read_surface():
    # Collapse export duplicates; use a 60 cm support grid for the swept
    # underside. Keep the full-resolution set for the moment of first contact.
    data=np.fromfile(source,dtype=[('slot','<u4'),('p','<f4',(3,3))])
    p=data['p'].reshape((-1,3))*.01
    p=np.unique(p.round(4),axis=0).astype('f8')
    q=p@rotation8(attitude(0)).T+AT_REST-np.array((RANGE,0,0))
    floor=ground(q[:,0],q[:,1])
    at=np.argmax(floor-q[:,2])
    height=float(floor[at]-q[at,2])
    strike=[float(q[at,0]),float(q[at,1]),float(floor[at])]
    order=np.argsort(q[:,2])
    keys=np.floor(q[order,:2]*1.67).astype(int)
    _,indices=np.unique(keys[:,0]+keys[:,1]*2000,return_index=True)
    support=p[order[indices]]
    return height,strike,support

def trace(height,place,support):
    # Contact on the port edge is the best source for visible lofted snow.
    # Keep a second sample at maximum compression for the dense central cloud.
    result=[[GROUND_CUT,*place,*place,0.]]
    for s in np.arange(-1.,STOP_TIME,.045):
        pts=support@rotation8(attitude(s)).T+origin8(s,height)
        bed=ground(pts[:,0],pts[:,1])
        strain=bed-pts[:,2]
        if s<0.:
            assert strain.max()<.02,(s,strain.max())
            continue
        inside=strain>=-.091
        if not inside.any():continue
        heel=np.argmax(strain)
        left=pts[:,1]-.066*pts[:,0]
        try_port=inside & (left<=np.min(left[inside])+3.72)
        p=np.array((np.median(pts[try_port,0]),np.median(pts[try_port,1])))
        result.append([s+GROUND_CUT,*p,float(ground(*p)),*pts[heel,:2],bed[heel],float(strain[heel])])
    return np.array(result).round(5).tolist()
def digest():
    h=hashlib.sha256()
    for file in (source,root/'Content/Geometry/Vigil.topo',here/'Descent.py',here/'SiteDatum.py'):
        h.update(file.read_bytes())
    return h.hexdigest()
def main():
    height,first,support=read_surface()
    data=trace(height,first,support)
    assert len(data)>85 and 36.<height<91.
    print('PENETRATION AT FINAL REST m',data[-1][-1],'first contact',first,'height',height,'samples',len(data))
    for row in data[::12]:print(' '.join('%7.2f'%i for i in row))
    values={'hash':digest(),'height':height,'camera_mps':audit_motion(),'surface':data}
    out=root/'Saved/Reel/KeplerContact.json'
    if '--check' in sys.argv:
        a=json.loads(out.read_text('utf8'))
        assert a['hash']==values['hash'] and np.allclose(a['surface'],data,atol=.0002)
    else:
        out.parent.mkdir(exist_ok=True,parents=True)
        out.write_text(json.dumps(values,indent=2)+'\n',encoding='utf8')
if __name__=='__main__':main()
